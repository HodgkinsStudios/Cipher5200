// Cipher5200 native X11 frontend. Requires only libX11 development headers.
// PulseAudio simple is resolved dynamically; no PulseAudio development SDK needed.
#include "CoreClient.hpp"
#include "Cipher5200/Input.hpp"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <linux/joystick.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <dlfcn.h>
#include <fcntl.h>
#include <filesystem>
#include <functional>
#include <set>
#include <cctype>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>
#include <sys/select.h>

namespace fs=std::filesystem;
using cipher5200::Action;
using cipher5200::InputConfig;
using Clock=std::chrono::steady_clock;
using namespace std::chrono_literals;

class PulseAudio {
    using NewFn=void* (*)(const char*,const char*,int,const char*,const char*,const void*,const void*,const void*,int*);
    using WriteFn=int (*)(void*,const void*,size_t,int*);
    using FreeFn=void (*)(void*);
    void* lib_=nullptr;
    void* stream_=nullptr;
    WriteFn write_=nullptr;
    FreeFn free_=nullptr;
    struct SampleSpec {int format;uint32_t rate;uint8_t channels;};
    std::thread worker_;
    std::mutex mutex_;
    std::deque<int16_t> queue_;
    std::atomic<bool> stopping_{false};
    bool ready_=false;
public:
    PulseAudio() {
        lib_=dlopen("libpulse-simple.so.0",RTLD_NOW|RTLD_LOCAL);
        if (!lib_) return;
        auto create=reinterpret_cast<NewFn>(dlsym(lib_,"pa_simple_new"));
        write_=reinterpret_cast<WriteFn>(dlsym(lib_,"pa_simple_write"));
        free_=reinterpret_cast<FreeFn>(dlsym(lib_,"pa_simple_free"));
        if (!create || !write_ || !free_) return;
        // PA_STREAM_PLAYBACK=1; PA_SAMPLE_S16LE=3. Runtime backend is optional.
        SampleSpec spec{3,44100,1};
        int error=0;
        stream_=create(nullptr,"Cipher5200",1,nullptr,"5200 audio",&spec,nullptr,nullptr,&error);
        if (!stream_) return;
        ready_=true;
        worker_=std::thread([this] {
            std::array<int16_t,1024> data{};
            while (!stopping_.load()) {
                size_t count=0;
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    count=std::min(data.size(),queue_.size());
                    for (size_t i=0;i<count;++i) {data[i]=queue_.front();queue_.pop_front();}
                }
                if (count) {int err=0;if (write_(stream_,data.data(),count*sizeof(int16_t),&err)<0) break;}
                else std::this_thread::sleep_for(5ms);
            }
        });
    }
    ~PulseAudio() {
        stopping_.store(true);
        if (worker_.joinable()) worker_.join();
        if (stream_ && free_) free_(stream_);
        if (lib_) dlclose(lib_);
    }
    bool ready() const {return ready_;}
    void clear() {std::lock_guard<std::mutex> lock(mutex_);queue_.clear();}
    void push(const int16_t* data,size_t n) {
        if (!ready_) return;
        std::lock_guard<std::mutex> lock(mutex_);
        // Drop old samples if the UI is behind; never accumulate >150ms latency.
        if (queue_.size()+n>6615) queue_.clear();
        for(size_t i=0;i<n;++i) queue_.push_back(data[i]);
    }
};

struct Joystick {
    int fd=-1;
    std::array<bool,64> buttons{};
    std::array<int16_t,16> axes{};
    Clock::time_point nextProbe{};
    ~Joystick(){closeDevice();}
    void closeDevice(){if(fd>=0) ::close(fd);fd=-1;buttons.fill(false);axes.fill(0);}
    void poll(const std::function<void(int,int,int)>& onEvent) {
        if (fd<0 && Clock::now()>=nextProbe) {
            nextProbe=Clock::now()+1s;
            for (int n=0;n<8;++n) {
                const std::string name="/dev/input/js"+std::to_string(n);
                fd=::open(name.c_str(),O_RDONLY|O_NONBLOCK|O_CLOEXEC);
                if(fd>=0) break;
            }
        }
        if(fd<0) return;
        js_event e{};
        while (true) {
            const ssize_t got=::read(fd,&e,sizeof(e));
            if(got!=sizeof(e)) {
                if(got==0 || (got<0 && errno!=EAGAIN && errno!=EWOULDBLOCK)) closeDevice();
                break;
            }
            const int type=e.type & ~JS_EVENT_INIT;
            if(type==JS_EVENT_BUTTON && e.number<buttons.size()) {
                buttons[e.number]=e.value!=0;
                if(e.value) onEvent(1,e.number,e.value);
            }
            if(type==JS_EVENT_AXIS && e.number<axes.size()) {
                axes[e.number]=e.value;
                if(e.value>24000 || e.value< -24000) onEvent(2,e.number,e.value);
            }
        }
    }
    int magnitude(const cipher5200::GamepadBinding& b) const {
        if (fd<0 || b.axis<0 || static_cast<size_t>(b.axis)>=axes.size()) return 0;
        const int value=int(axes[b.axis])*b.direction;
        constexpr int deadzone=2500;
        return value<=deadzone?0:std::min(32767,(value-deadzone)*32767/(32767-deadzone));
    }
    bool pressed(const cipher5200::GamepadBinding& b) const {
        if(fd<0) return false;
        if(b.button>=0 && static_cast<size_t>(b.button)<buttons.size()) return buttons[b.button];
        if(b.axis>=0 && static_cast<size_t>(b.axis)<axes.size())
            return b.direction<0 ? axes[b.axis]< -12000 : b.direction>0 && axes[b.axis]>12000;
        return false;
    }
};

class Frontend {
    cipher5200::CoreClient system_;
    InputConfig bindings_=InputConfig::defaults();
    fs::path configPath_=cipher5200::CoreClient::defaultDataDirectory()/"input.cfg";
    Display* dpy_=nullptr;
    int screen_=0;
    Window main_=0, panel_=0;
    Atom deleteAtom_=0;
    GC gc_=0;
    XFontStruct* font_=nullptr;
    unsigned long bg_,surface_,accent_,fg_,muted_,warning_;
    int width_=960,height_=720;
    std::array<uint32_t,320*240> video_{};
    Joystick joystick_;
    PulseAudio audio_;
    std::set<unsigned int> pressedKeys_;
    std::array<bool,cipher5200::actionCount> previous_{};
    enum class Menu {Closed,File,Config}; Menu menu_=Menu::Closed;
    enum class Dialog {Closed,Input,File}; Dialog dialog_=Dialog::Closed;
    bool oldPaused_=false;
    int selectedAction_=0,scroll_=0,pending_=-1;
    bool pendingPad_=false;
    std::string status_="File > Load ROM to begin",filePath_,filePurpose_;
    std::vector<fs::directory_entry> entries_;
    int fileSelected_=0,fileScroll_=0;
    bool done_=false;
    bool uiSmoke_=false;
    Clock::time_point nextFrame_=Clock::now();
    Clock::time_point smokeEnd_{};
public:
    ~Frontend() {
        if(dpy_) {
            if(font_) XFreeFont(dpy_,font_);
            if(gc_) XFreeGC(dpy_,gc_);
            if(panel_) XDestroyWindow(dpy_,panel_);
            if(main_) XDestroyWindow(dpy_,main_);
            XCloseDisplay(dpy_);
        }
    }
    bool start(bool smoke,const std::string& bios,const std::string& rom) {
        dpy_=XOpenDisplay(nullptr);
        if(!dpy_) {std::cerr<<"Unable to open X11 display. Set DISPLAY, or run within a desktop session.\n";return false;}
        screen_=DefaultScreen(dpy_);
        bg_=color("#0e1420");surface_=color("#1e293b");accent_=color("#64b8ff");
        fg_=color("#f0f5ff");muted_=color("#a5b7cc");warning_=color("#f5cc78");
        main_=XCreateSimpleWindow(dpy_,RootWindow(dpy_,screen_),80,80,width_,height_,0,bg_,bg_);
        XStoreName(dpy_,main_,"Cipher5200 v0.2 - X11");
        XSelectInput(dpy_,main_,ExposureMask|StructureNotifyMask|KeyPressMask|KeyReleaseMask|ButtonPressMask|FocusChangeMask);
        deleteAtom_=XInternAtom(dpy_,"WM_DELETE_WINDOW",False);
        XSetWMProtocols(dpy_,main_,&deleteAtom_,1);
        gc_=XCreateGC(dpy_,main_,0,nullptr);
        // Scalable X11 core fonts keep the frontend buildable without Xft/Pango.
        // Prefer a legible 18 px font; fall back to 16/14 px for minimal servers.
        font_=XLoadQueryFont(dpy_,"-adobe-helvetica-medium-r-normal--18-*-*-*-*-*-iso8859-1");
        if(!font_) font_=XLoadQueryFont(dpy_,"-adobe-helvetica-medium-r-normal--16-*-*-*-*-*-iso8859-1");
        if(!font_) font_=XLoadQueryFont(dpy_,"-misc-fixed-medium-r-normal--14-*-*-*-*-*-iso8859-1");
        if(!font_) font_=XLoadQueryFont(dpy_,"fixed");
        if(font_) XSetFont(dpy_,gc_,font_->fid);
        bindings_.load(configPath_);
        video_.fill(0xff000000);
        uiSmoke_=smoke;
        smokeEnd_=Clock::now()+1200ms;
        if(!bios.empty()) {auto r=system_.importBios(bios);status_=r.message;}
        if(!rom.empty()) {auto r=system_.loadCartridge(rom);status_=r.message;}
        XMapWindow(dpy_,main_);
        return true;
    }
    int run() {
        paint();
        while(!done_) {
            while(XPending(dpy_)) {XEvent e;XNextEvent(dpy_,&e);event(e);}
            joystick_.poll([this](int type,int index,int v) {
                if(dialog_==Dialog::Input && pending_>=0 && pendingPad_) {
                    auto& b=bindings_.at(static_cast<Action>(pending_)).pad;
                    if(type==1) b={index,-1,0};
                    else b={-1,index,v<0?-1:1};
                    pending_=-1;status_="Gamepad binding captured";drawDialog();
                }
            });
            if(uiSmoke_ && Clock::now()>=smokeEnd_) break;
            if(Clock::now()>=nextFrame_) {
                nextFrame_=Clock::now()+16667us;
                update();paint();
            }
            std::this_thread::sleep_for(2ms);
        }
        return 0;
    }
private:
    unsigned long color(const char* hex) {
        XColor c{},exact{};
        if(XAllocNamedColor(dpy_,DefaultColormap(dpy_,screen_),hex,&c,&exact)) return c.pixel;
        return WhitePixel(dpy_,screen_);
    }
    void fill(Window w,int x,int y,int ww,int hh,unsigned long c) {
        XSetForeground(dpy_,gc_,c);XFillRectangle(dpy_,w,gc_,x,y,std::max(0,ww),std::max(0,hh));
    }
    void label(Window w,int x,int y,const std::string& s,unsigned long c) {
        XSetForeground(dpy_,gc_,c);
        XDrawString(dpy_,w,gc_,x,y,s.c_str(),static_cast<int>(s.size()));
    }
    std::string ellipsize(std::string value,int maxPixels) const {
        if(!font_) return value;
        if(maxPixels<=0) return "";
        if(XTextWidth(font_,value.data(),static_cast<int>(value.size()))<=maxPixels) return value;
        constexpr const char* dots="...";
        const int available=maxPixels-XTextWidth(font_,dots,3);
        while(!value.empty() && XTextWidth(font_,value.data(),static_cast<int>(value.size()))>available)
            value.pop_back();
        return value+dots;
    }
    void button(Window w,int x,int y,int wdt,const std::string& text,bool active=false) {
        fill(w,x,y,wdt,34,active?accent_:surface_);
        label(w,x+10,y+22,text,active?bg_:fg_);
    }
    void paint() {
        if(!dpy_ || !main_) return;
        // Double-buffer the entire X11 window to avoid flicker when resized.
        Pixmap back=XCreatePixmap(dpy_,main_,width_,height_,DefaultDepth(dpy_,screen_));
        if(!back) return;
        fill(back,0,0,width_,height_,bg_);
        fill(back,0,0,width_,46,surface_);
        label(back,18,28,"Cipher5200",fg_);
        label(back,170,28,"File",menu_==Menu::File?accent_:fg_);
        label(back,230,28,"Config",menu_==Menu::Config?accent_:fg_);
        label(back,width_-172,28,"v0.2  |  X11",muted_);
        fill(back,0,height_-38,width_,38,surface_);
        const std::string sound=audio_.ready()?"Audio: Pulse":"Audio: off";
        const std::string pad=joystick_.fd>=0?"Gamepad: connected":"Keyboard / no gamepad";
        label(back,12,height_-14,ellipsize(status_,std::max(100,width_-310)),fg_);
        label(back,width_-280,height_-14,ellipsize(pad+"  "+sound,270),muted_);
        const int areaW=width_-24,areaH=height_-108;
        int scale=std::min(areaW/320,areaH/240);
        if(scale<1) scale=1;
        const int vW=320*scale,vH=240*scale;
        if(vW<=areaW && vH<=areaH) {
            const int vx=(width_-vW)/2,vy=52+(areaH-vH)/2;
            // XImage owns a temporary pixel buffer. 32-bit ZPixmap with visual's
            // RGB masks (common 24/32-bit TrueColor desktops, including Xvfb).
            const size_t n=static_cast<size_t>(vW)*vH;
            auto* pixels=static_cast<uint32_t*>(std::malloc(n*sizeof(uint32_t)));
            if(pixels) {
                for(int y=0;y<vH;++y) {
                    const uint32_t* src=&video_[(y/scale)*320];
                    uint32_t* dst=&pixels[static_cast<size_t>(y)*vW];
                    for(int x=0;x<vW;++x) dst[x]=src[x/scale];
                }
                XImage* image=XCreateImage(dpy_,DefaultVisual(dpy_,screen_),DefaultDepth(dpy_,screen_),ZPixmap,0,
                    reinterpret_cast<char*>(pixels),vW,vH,32,0);
                if(image) {XPutImage(dpy_,back,gc_,image,0,0,vx,vy,vW,vH);XDestroyImage(image);}
                else std::free(pixels);
            }
        } else label(back,20,90,"Enlarge window to display video",warning_);
        if(menu_!=Menu::Closed) {
            const int x=menu_==Menu::File?154:218;
            const int rows=menu_==Menu::File?4:1;
            fill(back,x,46,232,rows*39+8,surface_);
            const char* items[]={"Load Atari 5200 ROM / ZIP","Load 5200 BIOS","Reset","Exit","Input configuration"};
            for(int i=0;i<rows;++i) label(back,x+12,74+i*39,items[menu_==Menu::File?i:4],fg_);
        }
        XCopyArea(dpy_,back,main_,gc_,0,0,width_,height_,0,0);
        XFreePixmap(dpy_,back);
        XFlush(dpy_);
    }
    void update() {
        const bool inputActive=dialog_==Dialog::Closed;
        for (unsigned axis=0;axis<2;++axis) {
            const auto negative=axis==0?Action::Left:Action::Up;
            const auto positive=axis==0?Action::Right:Action::Down;
            const int value=joystick_.magnitude(bindings_.at(positive).pad)-joystick_.magnitude(bindings_.at(negative).pad);
            system_.setAnalog(axis,inputActive?static_cast<int16_t>(value):0);
        }
        for (size_t i=0;i<cipher5200::actionCount;++i) {
            const auto& b=bindings_.at(static_cast<Action>(i));
            // Preserve keyboard as an input even when a gamepad is attached.
            // X11 KeySym ASCII/Return/Shift values are kept in the v1 config.
            bool held=pressedKeys_.count(b.key)!=0 || ((i>=4 || b.pad.axis<0) && joystick_.pressed(b.pad));
            if(dialog_==Dialog::Input || dialog_==Dialog::File) held=false;
            system_.setButton(i,held); previous_[i]=held;
        }
        if(dialog_!=Dialog::Closed || system_.paused() || !system_.hasBios() || !system_.hasCartridge()) return;
        if(system_.runFrame()) {
            system_.copyVideo(video_);
            std::array<int16_t,2048> samples{};
            while (true) {
                const size_t n=system_.drainAudio(samples.data(),samples.size());
                if(!n) break;
                audio_.push(samples.data(),n);
            }
        }
    }
    void event(XEvent& e) {
        if(e.type==ClientMessage && static_cast<Atom>(e.xclient.data.l[0])==deleteAtom_) {
            if(e.xclient.window==panel_) closePanel();else done_=true;
            return;
        }
        if(e.type==ConfigureNotify && e.xconfigure.window==main_) {
            width_=std::max(320,e.xconfigure.width);height_=std::max(260,e.xconfigure.height);return;
        }
        if(e.type==FocusOut) {
            pressedKeys_.clear();
            if(dialog_!=Dialog::Closed) return;
            for(size_t i=0;i<previous_.size();++i) {previous_[i]=false;system_.setButton(i,false);}
        }
        if(e.type==KeyPress) {
            const KeySym sym=XLookupKeysym(&e.xkey,0);
            if(e.xkey.window==panel_) {panelKey(sym);return;}
            pressedKeys_.insert(static_cast<unsigned int>(sym));
            if(menu_!=Menu::Closed && sym==XK_Escape) menu_=Menu::Closed;
            if(e.xkey.window==main_ && sym==XK_Escape && menu_!=Menu::Closed) menu_=Menu::Closed;
        }
        if(e.type==KeyRelease && e.xkey.window==main_) {
            // Avoid clearing a held key on auto-repeat pairs.
            if(XEventsQueued(dpy_,QueuedAfterReading)) {
                XEvent next{};
                XPeekEvent(dpy_,&next);
                if(next.type==KeyPress && next.xkey.keycode==e.xkey.keycode && next.xkey.time==e.xkey.time) return;
            }
            const KeySym sym=XLookupKeysym(&e.xkey,0);
            pressedKeys_.erase(static_cast<unsigned int>(sym));
        }
        if(e.type==Expose && e.xexpose.window==panel_) drawDialog();
        if(e.type==ButtonPress) {
            if(e.xbutton.window==panel_) {panelClick(e.xbutton);return;}
            const int x=e.xbutton.x,y=e.xbutton.y;
            if(e.xbutton.button!=Button1) return;
            if(y<46 && x>=145 && x<214) {menu_=menu_==Menu::File?Menu::Closed:Menu::File;return;}
            if(y<46 && x>=214 && x<310) {menu_=menu_==Menu::Config?Menu::Closed:Menu::Config;return;}
            if(menu_!=Menu::Closed) {
                const int menuX=menu_==Menu::File?154:218;
                if(x>=menuX && x<menuX+232 && y>=46) {
                    const int idx=(y-46)/39;
                    if(menu_==Menu::File && idx>=0 && idx<4) menuFile(idx);
                    if(menu_==Menu::Config && idx==0) openInput();
                }
                menu_=Menu::Closed;
            }
        }
    }
    void menuFile(int idx) {
        if(idx==0 || idx==1) openFiles(idx==0?"ROM":"BIOS");
        if(idx==2) {auto result=system_.reset();status_=result.message;audio_.clear();}
        if(idx==3) done_=true;
    }
    void openPanel(int w,int h,const char* title,Dialog dialog) {
        if(panel_) closePanel();
        oldPaused_=system_.paused();system_.pause(true);audio_.clear();
        dialog_=dialog;
        panel_=XCreateSimpleWindow(dpy_,main_,std::max(10,(width_-w)/2),std::max(5,(height_-h)/2),w,h,1,accent_,bg_);
        XStoreName(dpy_,panel_,title);
        XSelectInput(dpy_,panel_,ExposureMask|KeyPressMask|ButtonPressMask|StructureNotifyMask);
        XSetWMProtocols(dpy_,panel_,&deleteAtom_,1);
        XMapRaised(dpy_,panel_);
        XSetInputFocus(dpy_,panel_,RevertToParent,CurrentTime);
    }
    void closePanel() {
        if(panel_) {XDestroyWindow(dpy_,panel_);panel_=0;}
        dialog_=Dialog::Closed;pending_=-1;
        system_.pause(oldPaused_);
        pressedKeys_.clear();
    }
    void openInput() {selectedAction_=scroll_=0;pending_=-1;openPanel(750,600,"Cipher5200 - Input configuration",Dialog::Input);}
    void openFiles(const std::string& purpose) {
        filePurpose_=purpose;
        fs::path initial=fs::current_path();
        if(const char* home=std::getenv("HOME");home && *home) initial=home;
        filePath_=initial.string();
        fileSelected_=fileScroll_=0;
        openPanel(750,590,"Cipher5200 - Load file",Dialog::File);
        refreshEntries();
    }
    void refreshEntries() {
        entries_.clear();
        std::error_code ec;
        if(!fs::is_directory(filePath_,ec)) return;
        for(const auto& entry:fs::directory_iterator(filePath_,fs::directory_options::skip_permission_denied,ec)) {
            if(ec) break;
            if(entry.is_directory(ec) || entry.is_regular_file(ec)) entries_.push_back(entry);
            if(entries_.size()>10000) break;
        }
        std::sort(entries_.begin(),entries_.end(),[](const auto& a,const auto& b) {
            std::error_code ea,eb;
            const bool ad=a.is_directory(ea),bd=b.is_directory(eb);
            if(ad!=bd) return ad>bd;
            return a.path().filename().string()<b.path().filename().string();
        });
        fileSelected_=fileScroll_=0;
        drawDialog();
    }
    void chooseFile() {
        fs::path p(filePath_);
        if(fileSelected_>=0 && fileSelected_<static_cast<int>(entries_.size())) p=entries_[fileSelected_].path();
        std::error_code ec;
        if(fs::is_directory(p,ec)) {filePath_=p.string();refreshEntries();return;}
        if(!fs::is_regular_file(p,ec)) {status_="File not found: "+p.string();return;}
        const auto r=filePurpose_=="ROM"?system_.loadCartridge(p.string()):system_.importBios(p.string());
        status_=r.message;
        if(r) closePanel();
    }
    void panelKey(KeySym sym) {
        if(sym==XK_Escape) {closePanel();return;}
        if(dialog_==Dialog::Input) {
            if(pending_>=0 && !pendingPad_) {
                bindings_.at(static_cast<Action>(pending_)).key=static_cast<unsigned int>(sym);
                pending_=-1;status_="Keyboard binding captured";drawDialog();return;
            }
            if(sym==XK_Up) selectedAction_=std::max(0,selectedAction_-1);
            if(sym==XK_Down) selectedAction_=std::min(static_cast<int>(cipher5200::actionCount)-1,selectedAction_+1);
            if(sym==XK_Return) {pending_=selectedAction_;pendingPad_=false;}
            if(sym==XK_Page_Down) selectedAction_=std::min(21,selectedAction_+10);
            if(sym==XK_Page_Up) selectedAction_=std::max(0,selectedAction_-10);
            scroll_=std::clamp(selectedAction_-8,0,static_cast<int>(cipher5200::actionCount)-14);
        } else if(dialog_==Dialog::File) {
            if(sym==XK_Up) fileSelected_=std::max(0,fileSelected_-1);
            else if(sym==XK_Down) fileSelected_=std::min(static_cast<int>(entries_.size())-1,fileSelected_+1);
            else if(sym==XK_Return) chooseFile();
            else if(sym==XK_BackSpace) {
                fs::path p(filePath_);
                if(!p.has_parent_path()) p="/"; else p=p.parent_path();
                filePath_=p.string();refreshEntries();
            } else if(sym>=32 && sym<=126) {
                // Fast filename selection: jump to first entry matching typed character.
                const char c=static_cast<char>(sym);
                for(size_t i=0;i<entries_.size();++i)
                    if(!entries_[i].path().filename().string().empty() &&
                       std::tolower(static_cast<unsigned char>(entries_[i].path().filename().string()[0]))==std::tolower(static_cast<unsigned char>(c)))
                       {fileSelected_=static_cast<int>(i);break;}
            }
            fileScroll_=std::clamp(fileSelected_-9,0,std::max(0,static_cast<int>(entries_.size())-16));
        }
        drawDialog();
    }
    void panelClick(const XButtonEvent& e) {
        if(dialog_==Dialog::Input) {
            if(e.button==Button4) {scroll_=std::max(0,scroll_-2);drawDialog();return;}
            if(e.button==Button5) {scroll_=std::min(8,scroll_+2);drawDialog();return;}
            if(e.button!=Button1) return;
            if(e.y>=105 && e.y<553) {
                const int index=scroll_+(e.y-105)/29;
                if(index>=0&&index<static_cast<int>(cipher5200::actionCount)) {
                    selectedAction_=index;
                    pending_=(e.x>=350)?index:index;
                    pendingPad_=e.x>=350;
                }
            }
            if(e.y>=560) {
                if(e.x<170) {bindings_=InputConfig::defaults();pending_=-1;status_="Bindings restored to defaults";}
                else if(e.x<350) {status_=bindings_.save(configPath_)?"Bindings saved":"Could not save input.cfg";}
                else {closePanel();return;}
            }
        } else if(dialog_==Dialog::File) {
            if(e.button==Button4) {fileScroll_=std::max(0,fileScroll_-3);drawDialog();return;}
            if(e.button==Button5) {fileScroll_=std::min(std::max(0,static_cast<int>(entries_.size())-16),fileScroll_+3);drawDialog();return;}
            if(e.button!=Button1) return;
            if(e.y>=84&&e.y<548) {
                const int n=fileScroll_+(e.y-84)/28;
                if(n>=0&&n<static_cast<int>(entries_.size())) {
                    if(fileSelected_==n) chooseFile(); else fileSelected_=n;
                }
            }
            if(e.y>=552) {
                if(e.x<220) {
                    fs::path p(filePath_);filePath_=p.parent_path().string();refreshEntries();
                } else if(e.x<460) chooseFile();
                else {closePanel();return;}
            }
        }
        drawDialog();
    }
    static std::string keyName(unsigned sym) {
        if(!sym) return "-";
        if(sym==XK_Return) return "Return";
        if(sym==XK_Shift_L) return "Left Shift";
        const char* n=XKeysymToString(sym);
        return n?n:std::to_string(sym);
    }
    void drawDialog() {
        if(!panel_ || !dpy_) return;
        fill(panel_,0,0,750,600,bg_);
        if(dialog_==Dialog::Input) {
            label(panel_,18,27,"Input bindings: click a column, then press a new control",fg_);
            label(panel_,18,53,"Linux joystick: auto-detected, including hotplug",muted_);
            label(panel_,22,88,"ATARI 5200",accent_);
            label(panel_,200,88,"KEYBOARD",accent_);
            label(panel_,400,88,"GAMEPAD",accent_);
            for(int row=0;row<15;++row) {
                const int id=scroll_+row; if(id>=static_cast<int>(cipher5200::actionCount)) break;
                const int y=105+row*29;
                if(id==selectedAction_) fill(panel_,8,y-4,720,28,surface_);
                const auto& b=bindings_.at(static_cast<Action>(id));
                label(panel_,18,y+15,ellipsize(InputConfig::name(static_cast<Action>(id)),176),fg_);
                label(panel_,200,y+15,ellipsize(keyName(b.key),170),id==pending_&&!pendingPad_?warning_:muted_);
                const auto& p=b.pad;
                std::string pad=p.button>=0?"Button "+std::to_string(p.button):
                    p.axis>=0?"Axis "+std::to_string(p.axis)+(p.direction>0?" +":" -"):"Unmapped";
                label(panel_,400,y+15,ellipsize(pad,270),id==pending_&&pendingPad_?warning_:muted_);
            }
            button(panel_,20,556,142,"Reset defaults");
            button(panel_,182,556,144,"Save bindings",true);
            button(panel_,370,556,144,"Return");
        } else if(dialog_==Dialog::File) {
            label(panel_,18,29,"Select "+filePurpose_+" file",fg_);
            label(panel_,18,56,ellipsize("Folder: "+filePath_,700),muted_);
            for(int row=0;row<16;++row) {
                const int i=fileScroll_+row;
                if(i>=static_cast<int>(entries_.size())) break;
                const int y=84+row*28;
                if(i==fileSelected_) fill(panel_,8,y-3,725,26,surface_);
                std::error_code ec;
                std::string s=(entries_[i].is_directory(ec)?"[DIR] ":"      ")+entries_[i].path().filename().string();
                s=ellipsize(s,698);
                label(panel_,18,y+16,s,i==fileSelected_?accent_:fg_);
            }
            button(panel_,20,551,176,"Parent folder");
            button(panel_,226,551,176,"Open selected",true);
            button(panel_,466,551,176,"Cancel");
        }
        XFlush(dpy_);
    }
};

int main(int argc,char** argv) {
    bool smoke=false;
    std::string bios,rom;
    for(int i=1;i<argc;++i) {
        const std::string arg=argv[i];
        if(arg=="--smoke-test") smoke=true;
        else if(arg=="--bios" && i+1<argc) bios=argv[++i];
        else if(arg=="--rom" && i+1<argc) rom=argv[++i];
        else if(arg=="--help") {
            std::cout<<"Cipher5200 X11 frontend\n  --smoke-test   Open and exit after 1.2 seconds\n  --bios PATH    Import a BIOS (2 KiB)\n  --rom PATH     Load a ROM or single-ROM ZIP\n";
            return 0;
        }
    }
    Frontend frontend;
    if(!frontend.start(smoke,bios,rom)) return 2;
    return frontend.run();
}

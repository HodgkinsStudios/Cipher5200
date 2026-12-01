#include "Cipher5200/Core.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace cipher5200 {
namespace {
constexpr uint16_t LineClocks=114, LinesPerFrame=262;
constexpr uint16_t VisibleFirst=8, VisibleLast=247;

// Approximate NTSC hues/luminances for diagnostic video. This is NOT a
// calibrated Atari 5200 palette or artifacting model.
uint32_t argb(uint8_t atari) noexcept {
    static const std::array<uint32_t,256> lut=[] {
        std::array<uint32_t,256> out{};
        constexpr double pi=3.14159265358979323846;
        for (unsigned i=0;i<256;++i) {
            const int l=int(i&15);
            const int hue=int(i>>4);
            if (!hue) {
                const uint8_t gray=static_cast<uint8_t>(l*17);
                out[i]=0xff000000u | (uint32_t(gray)<<16)|(uint32_t(gray)<<8)|gray;
                continue;
            }
            const double angle=(hue-1)*2.0*pi/15.0;
            const double lum=0.07+0.88*l/15.0;
            auto channel=[&](double phase) {
                return static_cast<uint32_t>(std::clamp(int((lum+0.21*std::cos(angle+phase))*255.0),0,255));
            };
            out[i]=0xff000000u|(channel(0.)<<16)|(channel(-2.*pi/3.)<<8)|channel(2.*pi/3.);
        }
        return out;
    }();
    return lut[atari];
}
uint8_t modeHeight(uint8_t m) noexcept {
    constexpr uint8_t heights[]={0,0,8,10,8,16,8,16,8,4,4,2,1,2,1,1};
    return heights[m&15];
}
uint8_t bytesPerLine(uint8_t m) noexcept {
    constexpr uint8_t bytes[]={0,0,40,40,40,40,20,20,10,10,20,20,20,40,40,40};
    return bytes[m&15];
}
uint16_t advanceScreen(uint16_t addr,uint8_t count) noexcept {
    // ANTIC display memory DMA wraps within the same 4K region.
    return static_cast<uint16_t>((addr&0xf000)|((addr+count)&0x0fff));
}
uint8_t readGlyph(const Bus& bus,uint8_t mode,uint8_t row,uint8_t ch) noexcept {
    const bool halfWidth=mode==6||mode==7;
    const uint8_t alignMask=halfWidth?0xfe:0xfc;
    const auto charBase=static_cast<uint16_t>(uint16_t(bus.antic.registers[9]&alignMask)<<8);
    const auto glyphBase=static_cast<uint16_t>(charBase+(uint16_t(ch&(halfWidth?0x3fu:0x7fu))<<3));
    const uint8_t fontRow=static_cast<uint8_t>((mode==5||mode==7)?row/2:row);
    uint8_t glyphRow=(mode==2||mode==3)?fontRow:static_cast<uint8_t>(fontRow&7);
    if (mode==3 && (ch&0x60u)==0x60u) {
        if ((fontRow&14)==0) glyphRow=0xff;
        else glyphRow=static_cast<uint8_t>(fontRow&7);
    } else if ((mode==2||mode==3) && fontRow>=10) glyphRow=static_cast<uint8_t>(fontRow&7);
    if (glyphRow<8 && (bus.antic.registers[1]&4)) glyphRow^=7;
    return glyphRow<8?bus.read(static_cast<uint16_t>(glyphBase+glyphRow)):0;
}

}
// Horizontal sample locations are a diagnostic 320px linear representation;
// true ANTIC color-clock placement, HSCROL, DMACTL widths and artifacting
// require a later cycle-level video engine.
void Video::drawScanline(uint16_t line,uint8_t mode,uint16_t addr,uint8_t row,const Bus& bus,uint8_t dmaWidth,int horizontalScroll,unsigned first,unsigned last,const std::array<uint8_t,32>* raster) noexcept {
    if (line<VisibleFirst || line>VisibleLast) return;
    const uint32_t offset=(line-VisibleFirst)*Width;
    const auto& col=raster?*raster:bus.gtia.registers;
    const bool hiresMode=(mode==2||mode==3||mode==15)&&dmaWidth!=0;
    const uint8_t gtiaMode=hiresMode?uint8_t(col[0x1b]>>6):0;
    const uint8_t border=gtiaMode==2?col[0x12]:gtiaMode==3?uint8_t(col[0x1a]&0xf0):col[0x1a];
    const uint32_t background=argb(border);
    if (first>=last) return;
    std::fill_n(pixels.data()+offset+first,last-first,background);
    std::fill(playfieldMask.begin()+first,playfieldMask.begin()+last,0);
    std::fill(hiresMask.begin()+first,hiresMask.begin()+last,0);
    std::fill(specialCode.begin()+first,specialCode.begin()+last,gtiaMode?0:0xff);
    if (mode<2 || dmaWidth==0) return;
    // Normal=320 samples, narrow=256 (+32 border), wide=384 (-32 crop).
    // Color-clock and DMA fetch phase are still scanline-level approximations.
    const unsigned fetchWidth=(bus.antic.activeHScroll && dmaWidth==1)?2u:
                              (bus.antic.activeHScroll && dmaWidth==2)?3u:dmaWidth;
    const int baseShift=fetchWidth==1 ? 32 : fetchWidth==3 ? -32 : 0;
    // HSCROL delays data to the right; the wider fetch is cropped to the
    // unchanged display window. GTIA's nibble grouping is tied to HBLANK,
    // not ANTIC's shift, so an odd color-clock delay combines adjacent pairs.
    const bool oddSpecialScroll=gtiaMode && (horizontalScroll&2);
    const int offsetShift=baseShift+horizontalScroll+(gtiaMode==2?2:0)-(oddSpecialScroll?2:0);
    const int windowFirst=std::max<int>(first,dmaWidth==1?32:0);
    const int windowLast=std::min<int>(last,dmaWidth==1?288:Width);
    // High-resolution ANTIC 2/3/F is different from the other ANTIC modes:
    // clear pixels are COLPF2, set pixels use its hue and COLPF1 luminance.
    // COLBK is only the border, and set pixels collide as PF2.
    const uint8_t hiresBackground=col[0x18];
    const uint8_t hiresForeground=static_cast<uint8_t>((col[0x18]&0xf0u)|(col[0x17]&0x0fu));
    const auto pixel=[&](int x,int w,uint8_t color,uint8_t pf,uint8_t hires=0,uint8_t code=0xff) {
        x+=offsetShift;
        if (x>=windowLast || x+w<=windowFirst || w<=0) return;
        for (int z=std::max(windowFirst,x);z<std::min(windowLast,x+w);++z) {
            const auto pos=static_cast<unsigned>(z);
            pixels[offset+pos]=argb(color);
            playfieldMask[pos]=pf;hiresMask[pos]=hires;specialCode[pos]=code;
        }
    };
    const auto specialByte=[&](int i,uint8_t data,uint8_t previous) {
        for (int j=0;j<2;++j) {
            const auto nib=uint8_t(oddSpecialScroll ? (j==0?((previous&3)<<2)|(data>>6):((data>>2)&15)) : (j==0?data>>4:data&15));
            uint8_t color=col[0x1a],field=0;
            if (gtiaMode==1) color=uint8_t(col[0x1a]|nib);
            else if (gtiaMode==3) color=uint8_t((col[0x1a] | (nib<<4)) & (nib?0xff:0xf0));
            else {
                constexpr uint8_t sources[]={0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,
                                             0x1a,0x1a,0x1a,0x1a,0x16,0x17,0x18,0x19};
                color=col[sources[nib]];
                if ((nib&4)!=0) field=uint8_t(1u<<(nib&3));
            }
            pixel(i*8+j*4,4,color,field,0,nib);
        }
    };
    if (mode>=8) {
        const bool twoBit=(mode==8 || mode==10 || mode==13 || mode==14);
        const int normalLines=bytesPerLine(mode);
        // HSCROL requires the next wider DMA fetch width; wide stays wide.
        const int lines=normalLines * (fetchWidth==1 ? 4 : fetchWidth==3 ? 6 : 5)/5;
        const int pixelWidth=twoBit ? (mode==8?8:mode==10?4:2) :
                             (mode==9?4:mode==11||mode==12?2:1);
        const uint8_t colors[]={col[0x1a],col[0x16],col[0x17],col[0x18]};
        constexpr uint8_t fields[]={0,1,2,4};
        // Only decode bytes that intersect the current rendered span.
        const int bytePixels=twoBit?4*pixelWidth:8*pixelWidth;
        const int begin=std::max(0,(int(first)-offsetShift)/bytePixels);
        const int end=std::min(lines,(int(last)-offsetShift+bytePixels-1)/bytePixels);
        const auto dataAt=[&](int i)->uint8_t {
            if(i<0||i>=lines) return 0;
            return (bus.antic.charCacheValid && bus.antic.activeMode==mode && bus.antic.screenAddress==addr && i<bus.antic.lineBytes) ? bus.antic.charCache[static_cast<unsigned>(i)] : bus.read(advanceScreen(addr,static_cast<uint8_t>(i)));
        };
        for (int i=begin;i<end;++i) {
            const uint8_t data=dataAt(i);
            if (twoBit) {
                for (int j=0;j<4;++j) {
                    const auto index=(data>>(6-2*j))&3;
                    pixel((i*4+j)*pixelWidth,pixelWidth,colors[index],fields[index]);
                }
            } else if (mode==15 && gtiaMode) {
                specialByte(i,data,oddSpecialScroll?dataAt(i-1):0);
            } else {
                const uint8_t foreground=mode==15?hiresForeground:col[0x16];
                for (int j=0;j<8;++j) {
                    const bool set=(data&(0x80u>>j))!=0;
                    if (mode==15) pixel((i*8+j)*pixelWidth,pixelWidth,
                                        set?hiresForeground:hiresBackground,set?4:0,set?2:1);
                    else if (set) pixel((i*8+j)*pixelWidth,pixelWidth,foreground,1);
                }
            }
        }
        return;
    }
    const bool halfWidth=(mode==6 || mode==7);
    const int normalCharCount=halfWidth?20:40;
    const int charCount=normalCharCount*(fetchWidth==1 ? 4 : fetchWidth==3 ? 6 : 5)/5;
    const int pxScale=halfWidth?2:1;
    const int bytePixels=8*pxScale;
    const int begin=std::max(0,(int(first)-offsetShift)/bytePixels);
    const int end=std::min(charCount,(int(last)-offsetShift+bytePixels-1)/bytePixels);
    const auto charAt=[&](int i)->uint8_t {
        if(i<0||i>=charCount)return 0;
        return(bus.antic.charCacheValid && bus.antic.activeMode==mode &&
                          bus.antic.screenAddress==addr && i<48)
                         ? bus.antic.charCache[static_cast<unsigned>(i)]
                         : bus.read(advanceScreen(addr,static_cast<uint8_t>(i)));
    };
    const auto glyphAt=[&](int i,uint8_t ch)->uint8_t {
        if(i<0||i>=charCount)return 0;
        const bool scheduled=bus.antic.scanlinePrepared && bus.antic.scanline==line &&
                             bus.antic.activeMode==mode && bus.antic.screenAddress==addr &&
                             bus.antic.glyphFetched[static_cast<unsigned>(i)];
        uint8_t bits=scheduled?bus.antic.glyphCache[static_cast<unsigned>(i)]:readGlyph(bus,mode,row,ch);
        if (mode==2 || mode==3) {
            if ((ch&0x80) && (bus.antic.registers[1]&2)) bits=static_cast<uint8_t>(~bits);
            if ((ch&0x80) && (bus.antic.registers[1]&1)) bits=0;
        }
        return bits;
    };
    for (int i=begin;i<end;++i) {
        const auto ch=charAt(i);
        const auto bits=glyphAt(i,ch);
        if (mode==4 || mode==5) {
            // ANTIC 4/5: four two-bit cells; set bit 7 in screen byte to
            // choose PF3 instead of PF2 for cells with value 3.
            constexpr uint8_t pf[]={0,1,2,4};
            for (int n=0;n<4;++n) {
                const auto id=static_cast<uint8_t>((bits>>(6-2*n))&3);
                if (!id) continue;
                const auto reg=static_cast<uint8_t>(id==3 && (ch&0x80)?0x19:0x15+id);
                const auto pm=static_cast<uint8_t>(id==3 && (ch&0x80)?8:pf[id]);
                pixel((i*8+n*2),2,col[reg],pm);
            }
        } else {
            // CHACTL inverse/blank affects 128-character modes only;
            // bits 6-7 of modes 6-7 are color selectors, never inverse.
            if (gtiaMode) {specialByte(i,bits,oddSpecialScroll?glyphAt(i-1,charAt(i-1)):0);continue;}
            const uint8_t group=static_cast<uint8_t>(halfWidth ? ((ch>>6)&3) : 0);
            const bool hires=!halfWidth; // ANTIC 2 and 3
            const uint8_t color=hires ? hiresForeground : col[0x16+group];
            const uint8_t pf=hires ? 4 : static_cast<uint8_t>(1u<<group);
            for (int x=0;x<8;++x) {
                const bool set=(bits&(0x80u>>x))!=0;
                if (set) pixel((i*8+x)*pxScale,pxScale,color,pf,hires?2:0);
                else if (hires) pixel((i*8+x)*pxScale,pxScale,hiresBackground,0,1);
            }
        }
    }
}

void Antic::fetchDisplayList(Bus& bus,unsigned slot) noexcept {
    { // Each JMP consumes a scanline, even if it jumps to itself.
        const auto fetch=[&]() -> uint8_t {
            const uint8_t value=bus.read(listPC);
            listPC=static_cast<uint16_t>((listPC&0xfc00)|((listPC+1)&0x03ff));
            return value;
        };
        // The instruction is fetched at slot 1; the optional address at
        // slots 6 and 7. Do not sample RAM or the live DLIST pointer early.
        if (slot==6) { dlAddressLow=fetch(); return; }
        if (slot==7) {
            const auto high=fetch();
            const uint16_t address=static_cast<uint16_t>(dlAddressLow|(uint16_t(high)<<8));
            if ((dlInstruction&15)==1) {listPC=address; waitingVblank=(dlInstruction&0x40)!=0;}
            else screenAddress=address;
            return;
        }
        const uint8_t instruction=dlInstruction=fetch();
        displayListFetches=((instruction&15)==1 || ((instruction&15)>=2 && (instruction&0x40)))?3:1;
        decodeDisplayInstruction(instruction);
    }
}
void Antic::decodeDisplayInstruction(uint8_t instruction) noexcept {
        dli=(instruction&0x80)!=0;
        const uint8_t mode=instruction&15;
        const bool previousVScroll=activeVScroll;
        activeVScroll=mode>=2 && (instruction&0x20);
        rowStart=0;
        const uint8_t scroll=registers[5]&15;
        if (mode==0) {
            activeMode=0;
            charCacheValid=false;
            lineHeight=previousVScroll?static_cast<uint8_t>(scroll+1):static_cast<uint8_t>(((instruction>>4)&7)+1);
            activeRow=0;
            lineBytes=0;
            return;
        }
        if (mode==1) {
            activeMode=0;activeRow=0;lineHeight=1;lineBytes=0;charCacheValid=false;
            return;
        }
        activeMode=mode;
        activeHScroll=(instruction&0x10)!=0;
        activeRow=0;
        lineHeight=modeHeight(mode);
        // Entering a scroll region starts at VSCROL, leaving one ends at VSCROL.
        // The four-bit ANTIC row counter wraps for out-of-range offsets.
        if (activeVScroll && !previousVScroll) {
            rowStart=scroll;
            lineHeight=static_cast<uint8_t>(((lineHeight-1-rowStart)&15)+1);
        } else if (!activeVScroll && previousVScroll) lineHeight=static_cast<uint8_t>(scroll+1);
        // ANTIC playfield width controls the number of display bytes fetched
        // and therefore the source-address increment after a mode line.
        const uint8_t width=static_cast<uint8_t>(registers[0]&3);
        const unsigned normal=bytesPerLine(mode);
        // Fine horizontal scrolling fetches extra bytes on narrow/normal
        // lines. These bytes are consumed by ANTIC and must advance the
        // 4K-wrapping screen memory pointer even if clipped from the view.
        const uint8_t fetchWidth=static_cast<uint8_t>(activeHScroll && width==1 ? 2 :
                                     activeHScroll && width==2 ? 3 : width);
        lineBytes=static_cast<uint8_t>(normal*(fetchWidth==1?4:fetchWidth==3?6:fetchWidth==2?5:0)/5);
        charCacheValid=lineBytes!=0;
        // The persistent buffer is filled at scheduled playfield DMA slots.
        // Virtual fetches and irregular mid-line DMACTL changes remain approximate.
        return;
}

void Antic::prepareScanline(Bus& bus) noexcept {
    (void)bus;
    if (scanlinePrepared) return;
    scanlinePrepared=true;
    displayListFetches=0;
    drawEnabled=false;
    glyphFetched.fill(false);
    rasterX=0; rasterInitialized=false; rasterEventCount=0;
    lineNmi=scanline==248 ? 0x40 : 0;
    if (scanline==VisibleFirst) {
        listStarted=true;
        waitingVblank=false;
        activeMode=0;lineHeight=0;activeRow=0;
        dlInstruction &= ~0x40u; // LMS/JVB bit clears during vertical blank.
    }
    if (scanline>=VisibleFirst && scanline<=VisibleLast) {
        if (listStarted && !waitingVblank) {
            if (lineHeight==0) {
                if (registers[0]&0x20) displayListFetches=1; // reserve instruction slot only
                else decodeDisplayInstruction(dlInstruction); // repeat latched IR, no address fetch
            }
            drawEnabled=true;
            if (dli && lineHeight && activeRow+1==lineHeight) lineNmi=0x80;
        }
    }
    buildDmaMask();
}
// The existing 320-sample crop starts at color clock 48 (CPU cycle 24).
// Render only the completed portion when a register is changed/read, and
// flush the remainder at the right edge. No already rendered pixel is edited.
void Antic::renderSpan(Bus& bus,unsigned end) noexcept {
    if (end<=rasterX) return;
    if (drawEnabled) {
        const int scroll=activeHScroll ? int(registers[4]&15)*2 : 0;
        const uint8_t row=static_cast<uint8_t>((rowStart+activeRow)&15);
        bus.video.drawScanline(scanline,activeMode,screenAddress,row,bus,
                              static_cast<uint8_t>(registers[0]&3),scroll,rasterX,end,&rasterRegisters);
    } else bus.video.drawScanline(scanline,0,0,0,bus,2,0,rasterX,end,&rasterRegisters);
    bus.gtia.compositeScanline(scanline,bus,rasterX,end,&rasterRegisters);
    rasterX=end;
}
void Antic::renderTo(Bus& bus,unsigned end) noexcept {
    if (scanline<VisibleFirst || scanline>VisibleLast || !scanlinePrepared) return;
    end=std::min(end,unsigned(Video::Width));
    if (!rasterInitialized) {rasterRegisters=bus.gtia.registers;rasterInitialized=true;}
    while (rasterEventCount && rasterEvents[0].x<=end) {
        const auto event=rasterEvents[0];
        renderSpan(bus,event.x);
        auto& reg=rasterRegisters[event.reg];
        reg=static_cast<uint8_t>((reg&~event.mask)|(event.value&event.mask));
        --rasterEventCount;
        for (unsigned i=0;i<rasterEventCount;++i) rasterEvents[i]=rasterEvents[i+1];
    }
    renderSpan(bus,end);
}
void Antic::syncRaster(Bus& bus) noexcept {
    if (remainder<22 || remainder>=104) return;
    renderTo(bus,remainder<24?0u:(remainder-24u)*4u);
}
void Antic::queueRasterEvent(int x,uint8_t reg,uint8_t value,uint8_t mask) noexcept {
    if (x<0) x=0;
    if (x>=int(Video::Width)) return; // fresh registers sampled next line
    // Merge repeated writes to the same bits at one effective position.
    for (unsigned i=0;i<rasterEventCount;++i) {
        auto& e=rasterEvents[i];
        if (e.x==unsigned(x) && e.reg==reg && e.mask==mask) {e.value=value;return;}
    }
    // A CPU can issue only one register write per clock; at most three
    // distinct write times fit in the ten-sample propagation window.
    if (rasterEventCount==rasterEvents.size()) return;
    unsigned i=rasterEventCount++;
    while (i && rasterEvents[i-1].x>unsigned(x)) {rasterEvents[i]=rasterEvents[i-1];--i;}
    rasterEvents[i]={unsigned(x),reg,value,mask};
}
void Antic::rasterWrite(Bus& bus,uint8_t reg,uint8_t value) noexcept {
    if (reg>0x1b || remainder<22 || remainder>=104 || scanline<VisibleFirst || scanline>VisibleLast || !scanlinePrepared) return;
    syncRaster(bus);
    const int x=(int(remainder)-24)*4;
    if (reg>=0x12 && reg<=0x1a) queueRasterEvent(x+2,reg,value,0xff);
    else if (reg==0x1b) {
        // PRIOR low bits and MULTI/P5: nominal two color clocks. Special
        // mode transitions: nominal four, edge artifacts not yet modeled.
        queueRasterEvent(x+4,reg,value,0x3f);
        queueRasterEvent(x+8,reg,value,0xc0);
    } else queueRasterEvent(x+(reg<=0x0c?10:6),reg,value,0xff);
}
void Antic::renderScanline(Bus& bus) noexcept { renderTo(bus,Video::Width); }
void Antic::finishScanline(Bus& bus) noexcept {
    (void)bus;
    if (drawEnabled && lineHeight>0 && ++activeRow>=lineHeight) {
        if (lineBytes) screenAddress=advanceScreen(screenAddress,lineBytes);
        lineHeight=0;
        activeRow=0;
    }
    scanline=static_cast<uint16_t>((scanline+1)%LinesPerFrame);
    scanlinePrepared=false;
    if (scanline==0) {
        listStarted=false;
        waitingVblank=false;
    }
}
void Antic::buildDmaMask() noexcept {
    // Normal stable-width timing, Altirra Hardware Reference section 4.14.
    // The mask models bus ownership, not actual per-slot fetch data yet.
    dmaMask.fill(0);
    dmaIndex.fill(0);
    if (scanline>=VisibleFirst && scanline<=VisibleLast) {
        const uint8_t ctl=registers[0];
        if (ctl&0x0c) dmaMask[0]=PlayerMissile;
        if (ctl&8) for (unsigned i=2;i<=5;++i) dmaMask[i]=PlayerMissile;
        if (displayListFetches) dmaMask[1]=DisplayList;
        if (displayListFetches==3) dmaMask[6]=dmaMask[7]=DisplayList;
        if (drawEnabled && activeMode>=2 && (ctl&3)) {
            const unsigned width=ctl&3;
            const unsigned fetchWidth=activeHScroll?std::min(3u,width+1):width;
            const unsigned delay=activeHScroll?(registers[4]&15)/2:0;
            const bool text=activeMode<=7;
            const unsigned rate=activeMode<=5||activeMode>=13?2:activeMode<=7||activeMode>=10?4:8;
            const unsigned start= (text?28u:26u)-8u*(fetchWidth-1)+delay;
            const unsigned count=bytesPerLine(activeMode)*(fetchWidth+3)/5;
            for (unsigned i=0;i<count;++i) {
                const unsigned x=start+i*rate;
                if (activeRow==0 && x<=105) {dmaMask[x]=Playfield;dmaIndex[x]=static_cast<uint8_t>(i);}
                if (text && x+3<=105) {dmaMask[x+3]=Glyph;dmaIndex[x+3]=static_cast<uint8_t>(i);}
            }
        }
    }
    // One refresh can remain pending, with additional requests dropped.
    bool pending=false;
    for (unsigned x=25;x<LineClocks;++x) {
        if (x<=57 && (x-25)%4==0) pending=true;
        if (pending && !dmaMask[x]) {dmaMask[x]=Refresh;pending=false;}
    }
    lineDmaSlots=static_cast<uint8_t>(std::count_if(dmaMask.begin(),dmaMask.end(),[](uint8_t v){return v!=0;}));
}
void Antic::performDmaSlot(unsigned slot,Bus& bus) noexcept {
    const unsigned i=dmaIndex[slot];
    switch (dmaMask[slot]) {
    case DisplayList:
        fetchDisplayList(bus,slot);
        if (slot==1) {
            if (dli && lineHeight && activeRow+1==lineHeight) lineNmi=0x80;
            // Instruction determines whether the address and playfield slots exist.
            buildDmaMask();
        }
        break;
    case PlayerMissile: bus.gtia.fetchPlayerMissileSlot(scanline,slot,bus); break;
    case Playfield: charCache[i]=bus.read(advanceScreen(screenAddress,static_cast<uint8_t>(i))); break;
    case Glyph:
        glyphCache[i]=readGlyph(bus,activeMode,static_cast<uint8_t>((rowStart+activeRow)&15),charCache[i]);
        glyphFetched[i]=true;
        break;
    default: break;
    }
}
uint32_t Antic::advanceCpu(uint32_t cpuCycles, Bus& bus) noexcept {
    const uint32_t executed=cpuCycles;
    uint32_t elapsed=0;
    while (cpuCycles) {
        prepareScanline(bus);
        unsigned end=remainder;
        // Consume until the requested number of free bus slots or EOL.
        // The display-list instruction can change the DMA mask at slot 1.
        const unsigned limit=(remainder<2 && displayListFetches)?2:LineClocks;
        while (end<limit && cpuCycles) {
            if (!dmaMask[end]) --cpuCycles;
            ++end;
        }
        const unsigned wall=end-remainder;
        advance(wall,bus);
        elapsed+=wall;
    }
    dmaStolenTotal+=elapsed-executed;
    return elapsed;
}
void Antic::advance(uint32_t wallCycles,Bus& bus) noexcept {
    // ANTIC documents NMIST at cycle 7 and NMI at cycle 8. The visible
    // scanline is sampled before the nominal WSYNC release at cycle 105.
    // These landmarks are synchronized to shared wall time.
    while (wallCycles) {
        prepareScanline(bus);
        const uint16_t event=remainder<7?7:remainder<8?8:remainder<104?104:LineClocks;
        const uint16_t distance=event-remainder;
        const uint16_t delta=static_cast<uint16_t>(std::min<uint32_t>(wallCycles,distance));
        for (unsigned x=remainder;x<unsigned(remainder)+delta;++x) {
            if (dmaMask[x]&(DisplayList|PlayerMissile|Playfield|Glyph)) performDmaSlot(x,bus);
        }
        remainder=static_cast<uint16_t>(remainder+delta);
        wallCycles-=delta;
        if (remainder!=event) continue;
        if (event==7 && lineNmi) nmiStatus=static_cast<uint8_t>((nmiStatus&~0xc0u)|lineNmi);
        if (event==8 && lineNmi && (registers[0x0e]&lineNmi)) bus.cpu.requestNmi();
        if (event==104) renderScanline(bus);
        if (event==LineClocks) { remainder=0;finishScanline(bus); }
    }
}
} // namespace cipher5200

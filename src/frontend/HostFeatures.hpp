#pragma once
#include "Cipher5200/cipher5200.h"
#include <array>
#include <cstring>
#include <zlib.h>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <deque>
#include <unistd.h>
namespace a52ui {
namespace fs=std::filesystem;
using Bytes=std::vector<uint8_t>;
inline Bytes read(const fs::path& p,size_t limit=64*1024*1024){
    std::error_code ec; auto n=fs::file_size(p,ec); if(ec||!n||n>limit)return {};
    Bytes b(static_cast<size_t>(n));std::ifstream f(p,std::ios::binary);if(!f.read(reinterpret_cast<char*>(b.data()),b.size()))return {};return b;
}
inline bool atomicWrite(const fs::path& p,const Bytes& b){
    std::error_code ec;fs::create_directories(p.parent_path(),ec);if(ec)return false;
    std::string tmp=p.string()+".tmp-XXXXXX";int fd=mkstemp(tmp.data());if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");bool ok=false;if(f){bool written=fwrite(b.data(),1,b.size(),f)==b.size();bool flushed=fflush(f)==0;bool closed=fclose(f)==0;ok=written&&flushed&&closed;}else close(fd);
    if(ok){fs::rename(tmp,p,ec);ok=!ec;}if(!ok)fs::remove(tmp,ec);return ok;
}
inline bool atomicText(const fs::path& p,const std::string& t){return atomicWrite(p,Bytes(t.begin(),t.end()));}
inline fs::path dataRoot(){const char* h=getenv("HOME");return h&&*h?fs::path(h)/".local/share/HodgkinsStudios/Cipher5200":fs::current_path()/"Cipher5200_user_data";}
inline std::string hex(unsigned x,int width){std::ostringstream o;o<<std::hex<<std::uppercase<<std::setw(width)<<std::setfill('0')<<x;return o.str();}
inline std::string safe(std::string s){for(char& c:s)if(!std::isalnum(static_cast<unsigned char>(c))&&c!='-'&&c!='_')c='_';if(s.size()>96)s.resize(96);return s.empty()?"5200":s;}
inline std::string identity(const fs::path& p){auto b=read(p);if(b.empty())return {};return safe(p.stem().string())+"-"+hex(::crc32(0,b.data(),b.size()),8);}
inline void put32(Bytes& b,uint32_t v){for(int i=0;i<4;++i)b.push_back(v>>(8*i));}
inline uint32_t get32(const uint8_t* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
// Frame journal is bounded, versioned and checksummed; no native pointers or unchecked machine state.
struct RamPatch {uint16_t address=0;uint8_t value=0;};
struct InputFrame {std::array<uint32_t,4> buttons{};std::array<int16_t,8> axes{};uint8_t ports=1, audioMask=15;std::vector<RamPatch> patches;};
inline Bytes encodeReplay(const std::vector<InputFrame>& frames,uint32_t rom,uint32_t bios){
    Bytes b{'C','5','2','R','P','L','2',0};put32(b,rom);put32(b,bios);put32(b,frames.size());
    for(auto& f:frames){b.push_back(f.ports);for(auto v:f.buttons)put32(b,v);for(auto v:f.axes){auto n=uint16_t(v);b.push_back(n);b.push_back(n>>8);}b.push_back(f.audioMask);b.push_back(f.patches.size());for(auto p:f.patches){b.push_back(p.address);b.push_back(p.address>>8);b.push_back(p.value);}}
    put32(b,::crc32(0,b.data(),b.size()));return b;
}
inline bool decodeReplay(const Bytes& b,std::vector<InputFrame>& out,uint32_t rom,uint32_t bios){
    if(b.size()<24||std::memcmp(b.data(),"C52RPL2\0",8)||get32(b.data()+8)!=rom||get32(b.data()+12)!=bios)return false;
    uint32_t n=get32(b.data()+16);if(n>600000||uint64_t(n)*35+24>b.size()||get32(b.data()+b.size()-4)!=::crc32(0,b.data(),b.size()-4))return false;
    std::vector<InputFrame> v;v.reserve(n);size_t p=20,end=b.size()-4;for(uint32_t i=0;i<n;++i){if(end-p<35)return false;InputFrame f;f.ports=b[p++];if(f.ports>15)return false;for(auto& x:f.buttons){x=get32(b.data()+p);p+=4;if(x>>21)return false;}for(auto& x:f.axes){x=int16_t(uint16_t(b[p])|(uint16_t(b[p+1])<<8));p+=2;}f.audioMask=b[p++];auto count=b[p++];if(f.audioMask>15||count>16||end-p<size_t(count)*3)return false;for(unsigned j=0;j<count;++j){uint16_t a=uint16_t(b[p])|(uint16_t(b[p+1])<<8);if(a>=0x4000)return false;f.patches.push_back({a,b[p+2]});p+=3;}v.push_back(std::move(f));}
    if(p!=end)return false;out=std::move(v);return true;
}
inline bool parsePatch(const std::string& text,RamPatch& patch){if(text.size()!=7||text[4]!=':')return false;unsigned a=0,v=0;for(size_t i=0;i<text.size();++i){if(i==4)continue;unsigned char c=std::toupper(static_cast<unsigned char>(text[i]));unsigned d=c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:16;if(d>15)return false;if(i<4)a=a*16+d;else v=v*16+d;}if(a>=0x4000)return false;patch={uint16_t(a),uint8_t(v)};return true;}
}

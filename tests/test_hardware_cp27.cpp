#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
static unsigned count(const Antic& a,uint8_t kind) {unsigned n=0;for(auto x:a.dmaMask) n+=x==kind;return n;}
static void setup(Bus& b,uint8_t ctl,uint8_t instruction,uint8_t scroll=0) {
    b.reset();b.write(0xd400,ctl);b.write(0xd402,0);b.write(0xd403,2);b.write(0xd404,scroll);
    b.write(0x200,instruction);b.write(0x201,0);b.write(0x202,0x10);
    b.antic.advance(8*114+8,b);
}
int main(){
    Bus b;b.reset();b.antic.prepareScanline(b);
    assert(count(b.antic,Antic::Refresh)==9);
    for(unsigned x=0;x<114;++x)assert(bool(b.antic.dmaMask[x])==(x>=25&&x<=57&&(x-25)%4==0));
    b.antic.advance(25,b);assert(b.antic.advanceCpu(1,b)==2&&b.antic.remainder==27);
    b.reset();b.antic.advance(25,b);b.pokey.advance(25);b.beginCpuTiming();b.cpuWrite(0x10,7);
    assert(b.finishCpuTiming(1)==1&&b.antic.remainder==26&&b.read(0x10)==7);
    // Normal bitmap mode 8, LMS and all player/missile requests.
    setup(b,0x2a,0x48);auto& a=b.antic;
    assert(a.dmaMask[0]==Antic::PlayerMissile&&a.dmaMask[1]==Antic::DisplayList);
    for(unsigned x=2;x<=5;++x)assert(a.dmaMask[x]==Antic::PlayerMissile);
    assert(a.dmaMask[6]==Antic::DisplayList&&a.dmaMask[7]==Antic::DisplayList);
    assert(count(a,Antic::Playfield)==10&&count(a,Antic::Glyph)==0);
    for(unsigned i=0;i<10;++i)assert(a.dmaMask[18+i*8]==Antic::Playfield);
    a.advance(114,b);a.prepareScanline(b);assert(count(a,Antic::Playfield)==0&&count(a,Antic::DisplayList)==0);
    // Normal dense character first raster: names at 20+2i and glyphs +3.
    setup(b,0x22,0x42);assert(count(a,Antic::Playfield)==40&&count(a,Antic::Glyph)==40);
    assert(count(a,Antic::Refresh)==1&&a.dmaMask[25]==Antic::Glyph&&a.dmaMask[100]==Antic::Refresh);
    a.advance(114,b);a.prepareScanline(b);assert(count(a,Antic::Playfield)==0&&count(a,Antic::Glyph)==40);
    // Wide text at maximal scroll: physical slots stop at 105.
    setup(b,0x23,0x52,15);assert(a.dmaMask[19]==Antic::Playfield);
    assert(count(a,Antic::Playfield)==44&&count(a,Antic::Glyph)==42);
    for(unsigned x=106;x<114;++x)assert(a.dmaMask[x]!=Antic::Playfield&&a.dmaMask[x]!=Antic::Glyph);
    // DL DMA is independent of width. JMP occupies one whole raster.
    setup(b,0x20,0x01);assert(a.activeMode==0&&a.listPC==0x1000&&a.lineHeight==1);
    assert(count(a,Antic::DisplayList)==3);b.write(0x1000,0x70);
    a.advance(114,b);a.prepareScanline(b);assert(a.listPC==0x1001&&a.lineHeight==8&&count(a,Antic::DisplayList)==1);
    // Self-jump remains a blank, advancing raster time rather than hanging.
    b.reset();b.write(0xd400,0x20);b.write(0xd403,2);b.write(0x200,1);b.write(0x201,0);b.write(0x202,2);
    a.advance(9*114+8,b);assert(a.scanline==9&&a.listPC==0x200&&count(a,Antic::DisplayList)==3);
    std::cout<<"PASS: CP27 fixed DMA positions, refresh contention, scroll clipping, JMP and width-independent DL DMA\n";
}

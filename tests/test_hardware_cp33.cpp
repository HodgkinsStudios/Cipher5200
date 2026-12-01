#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
static uint32_t color(uint8_t c){Bus b;b.reset();b.gtia.registers[0x1a]=c;b.video.drawScanline(8,0,0,0,b);return b.video.pixels[0];}
static uint32_t layer(uint8_t prior,uint8_t pf,unsigned p){
    Bus b;b.reset();b.write(0xc01b,prior);b.write(0xc000+p,48);b.write(0xc00d+p,0x80);
    b.write(0xc012+p,0x40);b.write(0xc016+pf,0x0e);
    b.video.pixels[0]=color(0x0e);b.video.playfieldMask[0]=uint8_t(1<<pf);
    b.gtia.compositeScanline(8,b);assert(b.read(0xc004+p)==(1<<pf));return b.video.pixels[0];
}
int main(){
    // Cross-inhibit gates are independent; priority zero mixes and
    // conflicting mode 5 suppresses both PF0 and P0.
    assert(layer(0,0,0)==color(0x4e));assert(layer(0,2,2)==color(0x4e));
    assert(layer(5,0,0)==color(0));assert(layer(3,2,2)==color(0));
    assert(layer(5,2,0)==color(0x0e));
    Bus b;b.reset();b.write(0xc012,0x46);b.write(0xc017,0x0e);b.write(0xc018,0x62);
    b.write(0xc000,48);b.write(0xc00d,0x80);b.write(0x1000,0x80);
    b.write(0xc01b,1);b.video.drawScanline(8,15,0x1000,0,b);b.gtia.compositeScanline(8,b);
    assert(b.video.pixels[0]==color(0x4e)&&b.video.pixels[1]==color(0x46));
    b.write(0xc01b,4);b.video.drawScanline(8,15,0x1000,0,b);b.gtia.compositeScanline(8,b);
    assert(b.video.pixels[0]==color(0x6e)&&b.video.pixels[1]==color(0x62));
    assert(b.read(0xc004)==4);
    b.reset();b.write(0xc01a,0x26);b.write(0xc01b,0x40);b.write(0x1000,0x01);
    b.video.drawScanline(8,15,0x1000,0,b);assert(b.video.pixels[0]==color(0x26)&&b.video.pixels[4]==color(0x27));
    b.write(0xc01b,0xc0);b.video.drawScanline(8,15,0x1000,0,b);
    assert(b.video.pixels[0]==color(0x20)&&b.video.pixels[4]==color(0x36));
    // GTIA 10 pseudo-player 0 wins over real P3 but never collides.
    b.reset();b.write(0xc012,0x26);b.write(0xc015,0x46);b.write(0xc003,49);b.write(0xc010,0x80);
    b.write(0xc01b,0x81);b.write(0x1000,0x04);b.video.drawScanline(8,15,0x1000,0,b);
    assert(b.video.pixels[0]==color(0x26)&&b.video.specialCode[2]==0&&b.video.specialCode[6]==4);
    b.gtia.compositeScanline(8,b);assert(b.video.pixels[2]==color(0x26)&&b.read(0xc00f)==0);
    // GTIA special modes also interpret high-resolution character glyphs.
    b.reset();b.write(0xc01b,0x40);b.write(0xc01a,0x20);b.write(0xd409,0x20);b.write(0x2000,0x19);
    b.video.drawScanline(8,2,0x1000,0,b);assert(b.video.pixels[0]==color(0x21)&&b.video.pixels[4]==color(0x29));
    // Fifth player mixes its color register with mode 9 pixel luminance.
    b.reset();b.write(0xc01b,0x51);b.write(0xc01a,0x20);b.write(0xc019,0x46);b.write(0xc004,48);b.write(0xc011,2);
    b.write(0x1000,0x90);b.video.drawScanline(8,15,0x1000,0,b);b.gtia.compositeScanline(8,b);
    assert(b.video.pixels[0]==color(0x4f)&&b.read(0xc000)==0);
    std::cout<<"PASS: priority gates, conflicting modes, hires luminance, GTIA 9/10/11 and pseudo-player/fifth-player behavior\n";
}

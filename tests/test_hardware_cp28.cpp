#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
static void setup(Bus& b,uint8_t instruction,uint8_t ctl=0x22) {
    b.reset();b.write(0xd400,ctl);b.write(0xd402,0);b.write(0xd403,2);
    b.write(0x200,instruction);b.write(0x201,0);b.write(0x202,0x10);
    b.write(0xd409,0x20);b.write(0xc016,0x0e);b.write(0xc017,0x0e);
    b.antic.advance(8*114,b);b.antic.prepareScanline(b);
}
int main() {
    Bus b;auto& a=b.antic;
    // First mode-8 DMA at slot 18, second at 26. Changes after each
    // slot cannot retroactively modify the persistent bitmap buffer.
    setup(b,0x48);b.write(0x1000,0x40);a.advance(18,b);assert(a.charCache[0]==0);
    b.write(0x1000,0x80);a.advance(1,b);assert(a.charCache[0]==0x80);
    b.write(0x1000,0x00);b.write(0x1001,0x40);a.advance(8,b);assert(a.charCache[1]==0x40);
    b.write(0x1001,0x00);a.advance(77,b);assert(b.video.playfieldMask[0]==2&&b.video.playfieldMask[32]==1);
    a.advance(114,b);assert(b.video.playfieldMask[0]==2&&b.video.playfieldMask[32]==1);
    // Character name at 20, glyph at 23. Updating CHBASE-backed RAM
    // after its slot does not change the already fetched glyph.
    setup(b,0x42);b.write(0x1000,1);b.write(0x2008,0x00);a.advance(20,b);
    b.write(0x1000,2);a.advance(1,b);assert(a.charCache[0]==2);
    b.write(0x1000,1);b.write(0x2010,0x80);a.advance(3,b);
    assert(a.glyphFetched[0]&&a.glyphCache[0]==0x80);b.write(0x2010,0);
    a.advance(80,b);assert(b.video.playfieldMask[0]==4);
    // Glyph data is fetched afresh each row, the name is not.
    b.write(0x2011,0x40);a.advance(114,b);assert(a.charCache[0]==2&&a.glyphCache[0]==0x40);
    assert(b.video.playfieldMask[0]==0&&b.video.playfieldMask[1]==4);
    // P/M DMA fetches at slot 0 and 2..5, not at scanline preparation.
    b.reset();b.write(0xd400,0x18);b.write(0xd407,0x20);b.write(0xc01d,3);
    a.advance(8*114,b);a.prepareScanline(b);
    b.write(0x2308,0x03);b.write(0x2408,0x80);assert(b.gtia.registers[0x11]==0&&b.gtia.registers[0x0d]==0);
    a.advance(1,b);assert(b.gtia.registers[0x11]==3);b.write(0x2308,0);
    a.advance(1,b);b.write(0x2408,0x40);a.advance(1,b);assert(b.gtia.registers[0x0d]==0x40);
    b.write(0x2408,0);a.advance(1,b);assert(b.gtia.registers[0x0d]==0x40);
    std::cout<<"PASS: CP28 slot-timed bitmap, character name, glyph and player/missile DMA latches\n";
}

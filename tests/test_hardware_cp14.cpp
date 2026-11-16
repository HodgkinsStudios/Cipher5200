#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
int main() {
    {
        Bus b;b.reset();
        b.write(0xc01a,0x00);  // black outer border
        b.write(0xc018,0xa6);  // COLPF2 hue A, luminance 6
        b.write(0xc017,0x0e);  // COLPF1 luminance E
        b.write(0xd409,0x08);  // glyph base $0800
        b.write(0x0200,0);    // character 0
        b.write(0x0800,0x80); // first glyph pixel set
        b.video.drawScanline(8,2,0x0200,0,b);
        assert(b.video.pixels[0] != b.video.pixels[1]);
        assert(b.video.pixels[1] != 0xff000000u);
        assert(b.video.playfieldMask[0]==4); // high-res is PF2
        assert(b.video.playfieldMask[1]==0);
        // Narrow playfield keeps an actual COLBK border.
        b.video.drawScanline(9,2,0x0200,0,b,1);
        assert(b.video.pixels[320]==0xff000000u);
        assert(b.video.pixels[320+32]!=0xff000000u);
    }
    {
        Bus b;b.reset();
        b.write(0xc018,0x76);b.write(0xc017,0x0a);b.write(0xc01a,0);
        b.write(0x0400,0x80);
        b.video.drawScanline(8,15,0x0400,0,b);
        assert(b.video.pixels[0] != b.video.pixels[1]);
        assert(b.video.playfieldMask[0]==4);
        assert(b.video.playfieldMask[1]==0);
        b.write(0xc01d,2);b.write(0xc000,48);b.write(0xc00d,0x80);
        b.gtia.compositeScanline(8,b);
        assert((b.read(0xc004)&4)==4);
        b.write(0xc01e,0);assert(b.read(0xc004)==0);
        // GTIA 9 and GTIA 11 don't generate playfield collisions.
        b.write(0xc01b,0x40); // GTIA 9, actual PRIOR encoding
        b.video.drawScanline(8,15,0x0400,0,b);
        b.gtia.compositeScanline(8,b);
        assert(b.read(0xc004)==0);
        b.write(0xc01b,0xc0);
        b.video.drawScanline(8,15,0x0400,0,b);
        b.gtia.compositeScanline(8,b);
        assert(b.read(0xc004)==0);
    }
    {
        Bus b;b.reset();b.write(0xc01a,0x10);
        b.write(0x0400,0x1f);
        b.write(0xc01b,0x40); // GTIA 9: bits 7=0, bit 6=1
        b.video.drawScanline(8,15,0x0400,0,b);
        assert(b.video.pixels[0]!=b.video.pixels[4]);
        b.write(0xc012,0x1e);b.write(0xc013,0x5e);
        b.write(0x0400,0x01);
        b.write(0xc01b,0x80); // GTIA 10: bit 7=1, bit 6=0
        b.video.drawScanline(8,15,0x0400,0,b);
        assert(b.video.pixels[0]!=b.video.pixels[4]);
        assert(b.video.playfieldMask[0]==0); // PM colors are not PF
        b.write(0xc01b,0x00);
        b.video.drawScanline(8,15,0x0400,0,b);
        assert(b.video.playfieldMask[4]==0);
    }
    {
        Bus b;b.reset();
        assert(b.read(0xc014)==0x0f); // NTSC, not PAL=1
    }
    std::cout<<"PASS: CP14 high-res ANTIC 2/F foreground and PF2 collisions, GTIA 9/10/11 PRIOR decoding, NTSC detection\n";
}

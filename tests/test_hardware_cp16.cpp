#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
int main() {
    // Independent hardware mode selection from PRIOR[7:6], not screen OS
    // mode numbers. Using zero and nonzero nibbles exposes swapped 9/10.
    Bus b;b.reset();
    b.write(0xc01a,0xb7); // hue B, luminance 7
    b.write(0xc012,0x26); // P0
    b.write(0xc013,0x48); // P1
    b.write(0xc016,0x6a); // PF0
    b.write(0x0400,0x01);
    // A 0 nibble must be black for GTIA 9 and GTIA 11.
    b.write(0xc01b,0x40); // GTIA 9 = 01
    b.video.drawScanline(8,15,0x0400,0,b);
    const auto black=b.video.pixels[0];
    assert(black==0xff000000u);
    const auto mode9Color=b.video.pixels[4];
    assert(mode9Color!=black);
    // A 0 nibble in GTIA 10 selects player 0's colour, never black.
    b.write(0xc01b,0x80); // GTIA 10 = 10
    b.video.drawScanline(8,15,0x0400,0,b);
    const auto p0=b.video.pixels[0],p1=b.video.pixels[4];
    assert(p0!=black && p0!=p1 && p1!=mode9Color);
    assert(b.video.playfieldMask[0]==0 && b.video.playfieldMask[4]==0);
    // In GTIA 10, nibble codes 4 and C are both playfield 0;
    // code 8 is a background code and has no collision identity.
    b.write(0x0400,0x4c);
    b.video.drawScanline(8,15,0x0400,0,b);
    assert(b.video.playfieldMask[0]==1 && b.video.playfieldMask[4]==1);
    b.write(0x0400,0x89);
    b.video.drawScanline(8,15,0x0400,0,b);
    assert(b.video.playfieldMask[0]==0 && b.video.playfieldMask[4]==0);
    // GTIA 11 = 11, 16 hues with fixed COLBK luminance, zero is black.
    b.write(0xc01b,0xc0);
    b.write(0x0400,0x01);
    b.video.drawScanline(8,15,0x0400,0,b);
    assert(b.video.pixels[0]==black);
    assert(b.video.pixels[4]!=black && b.video.pixels[4]!=p1);
    assert(b.video.playfieldMask[0]==0 && b.video.playfieldMask[4]==0);
    std::cout<<"PASS: CP16 GTIA 9/10/11 PRIOR encoding, zero-code black, 9-color collision mapping\n";
}

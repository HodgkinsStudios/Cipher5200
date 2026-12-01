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
    // GTIA 9 ORs the pixel nibble with COLBK; zero preserves COLBK.
    b.video.drawScanline(8,0,0,0,b);
    const auto base=b.video.pixels[0];
    b.write(0xc01b,0x40); // GTIA 9 = 01
    b.video.drawScanline(8,15,0x0400,0,b);
    const auto mode9Zero=b.video.pixels[0];
    assert(mode9Zero==base);
    const auto mode9Color=b.video.pixels[4];
    assert(mode9Color!=mode9Zero);
    // A 0 nibble in GTIA 10 selects player 0's colour, never black.
    b.write(0xc01b,0x80); // GTIA 10 = 10
    b.video.drawScanline(8,15,0x0400,0,b);
    const auto p0=b.video.pixels[2],p1=b.video.pixels[6];
    assert(p0!=0xff000000u && p0!=p1 && p1!=mode9Color);
    assert(b.video.playfieldMask[0]==0 && b.video.playfieldMask[4]==0);
    // In GTIA 10, nibble codes 4 and C are both playfield 0;
    // code 8 is a background code and has no collision identity.
    b.write(0x0400,0x4c);
    b.video.drawScanline(8,15,0x0400,0,b);
    assert(b.video.playfieldMask[0]==0 && b.video.playfieldMask[2]==1 && b.video.playfieldMask[6]==1);
    b.write(0x0400,0x89);
    b.video.drawScanline(8,15,0x0400,0,b);
    assert(b.video.playfieldMask[0]==0 && b.video.playfieldMask[4]==0);
    // GTIA 11 = 11, 16 hues with fixed COLBK luminance, zero forces luminance zero.
    b.write(0xc01b,0xc0);
    b.write(0x0400,0x01);
    b.video.drawScanline(8,15,0x0400,0,b);
    assert(b.video.pixels[0]!=base); // zero nibble forces luminance zero, not hue zero
    assert(b.video.pixels[4]!=b.video.pixels[0] && b.video.pixels[4]!=p1);
    assert(b.video.playfieldMask[0]==0 && b.video.playfieldMask[4]==0);
    std::cout<<"PASS: CP16 GTIA 9/10/11 PRIOR encoding, color OR and zero-luminance behavior, 9-color collision mapping\n";
}

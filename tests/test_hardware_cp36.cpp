#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
int main(){
    Bus b;
    // For each width, scrolling data begins at the wider fetch left edge.
    // The displayed window stays narrow/normal/wide, and increasing HSCROL
    // moves the same memory pixel right by exactly two output samples.
    for(unsigned width=1;width<=3;++width){
        b.reset();b.antic.activeHScroll=true;
        b.write(0xc017,0x0e);b.write(0xc018,0x20);b.write(0xc01a,0x40);
        // Place a single marker inside the cropped window at every width.
        constexpr unsigned dataIndex=5;
        const int base=width==1?0:-32;
        const unsigned marker=base+int(dataIndex*8);
        b.write(0x1000+dataIndex,0x80);
        b.video.drawScanline(8,15,0x1000,0,b,width,0);
        assert(b.video.hiresMask[marker]==2);
        b.video.drawScanline(8,15,0x1000,0,b,width,2);
        assert(b.video.hiresMask[marker]==1 && b.video.hiresMask[marker+2]==2);
        if(width==1){for(unsigned x=0;x<32;++x)assert(!b.video.hiresMask[x]);for(unsigned x=288;x<320;++x)assert(!b.video.hiresMask[x]);}
    }
    // Every nibble of a test byte is distinct. Odd HSCROL combines the
    // previous nibble low two bits with the current high two bits.
    b.reset();b.antic.activeHScroll=true;b.write(0xc01b,0x40);
    b.write(0x1003,0x03);b.write(0x1004,0x9c);b.write(0x1005,0x60);
    b.video.drawScanline(8,15,0x1000,0,b,2,0);
    assert(b.video.specialCode[0]==9&&b.video.specialCode[4]==12);
    b.video.drawScanline(8,15,0x1000,0,b,2,2);
    assert(b.video.specialCode[0]==14&&b.video.specialCode[4]==7&&b.video.specialCode[8]==1);
    b.video.drawScanline(8,15,0x1000,0,b,2,4);
    assert(b.video.specialCode[0]==3&&b.video.specialCode[4]==9);
    // Same hardware nibble pairing when the ANTIC input is a text glyph.
    b.reset();b.antic.activeHScroll=true;b.write(0xc01b,0x40);b.write(0xd409,0x20);
    b.write(0x1003,1);b.write(0x1004,2);b.write(0x2008,3);b.write(0x2010,0x9c);
    b.video.drawScanline(8,2,0x1000,0,b,2,2);assert(b.video.specialCode[0]==14&&b.video.specialCode[4]==7);
    // Non-hires bitmap scroll uses the same clipping and shift.
    b.reset();b.antic.activeHScroll=true;b.write(0x1005,0xc0);b.write(0xc018,0x2e);
    b.video.drawScanline(8,14,0x1000,0,b,1,2);assert(b.video.playfieldMask[42]==4&&b.video.playfieldMask[41]==0);
    std::cout<<"PASS: CP36 fixed-width scroll clipping, rightward HSCROL and GTIA odd-scroll pairing\n";
}

#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
static void list(Bus& b) {
    b.reset(); b.write(0xd400,0x22);b.write(0xd402,0);b.write(0xd403,2);
    b.write(0xc016,0x0e);b.write(0xc017,0x0e);b.write(0xc018,0x20);
    b.write(0x200,0xcf);b.write(0x201,0);b.write(0x202,0x10);
    b.write(0x203,0x41);b.write(0x204,0);b.write(0x205,3);
    b.write(0x300,0x4f);b.write(0x301,0);b.write(0x302,0x11);
    b.write(0x303,0x41);b.write(0x304,0);b.write(0x305,3);
}
int main() {
    Bus b;
    list(b);b.write(0x1000,0x80);b.write(0x1100,0x40);b.write(0xd40e,0xc0);
    b.antic.advance(8*114+6,b);assert(!b.cpu.nmiPending&&b.antic.nmiStatus==0);
    b.antic.advance(1,b);assert(b.antic.nmiStatus==0x80&&!b.cpu.nmiPending);
    b.antic.advance(1,b);assert(b.cpu.nmiPending);b.cpu.nmiPending=false;
    b.antic.advance(96,b);assert(b.video.playfieldMask[0]==4);
    // Writes in the nominal HBLANK window cannot recolor an already rendered row.
    const auto first=b.video.pixels[0];b.write(0xc017,2);b.antic.advance(10,b);assert(b.video.pixels[0]==first);
    b.antic.advance(239*114,b);assert(b.antic.scanline==248 && b.antic.remainder==0);
    assert(b.antic.nmiStatus==0x80&&!b.cpu.nmiPending);
    b.antic.advance(7,b);assert(b.antic.nmiStatus==0x40&&!b.cpu.nmiPending);
    b.antic.advance(1,b);assert(b.cpu.nmiPending);
    // JVB target survives frame transition, distinct from original DLIST.
    b.antic.advance(22*114+96,b);assert(b.antic.scanline==8 && b.antic.remainder==104);
    assert(b.antic.listPC==0x303 && b.video.playfieldMask[0]==0 && b.video.playfieldMask[1]==4);
    // VCOUNT changes in late horizontal blank on odd scanlines.
    b.reset();b.antic.advance(114+99,b);assert(b.read(0xd40b)==0);b.antic.advance(1,b);assert(b.read(0xd40b)==1);
    // DMA slots: first bitmap raster includes DL+LMS+10 bytes, repeat does not.
    list(b);b.write(0x200,0x48);b.antic.advance(8*114+8,b);
    assert(b.antic.lineDmaSlots==22);b.antic.advance(114,b);b.antic.prepareScanline(b);assert(b.antic.lineDmaSlots==9);
    // Whole-instruction chunk size must not change wall time with fixed DMA.
    Bus c,d;c.reset();d.reset();auto elapsed=c.antic.advanceCpu(1050,c);uint32_t small=0;
    for(unsigned i=0;i<350;++i)small+=d.antic.advanceCpu(3,d);
    assert(elapsed==small&&c.antic.scanline==d.antic.scanline&&c.antic.remainder==d.antic.remainder);
    assert(c.antic.dmaStolenTotal==d.antic.dmaStolenTotal&&elapsed==1050+c.antic.dmaStolenTotal);
    // Refresh accounting across fixed visible/VBI boundaries: same result
    // with one large advance or single CPU clocks, including display-list DMA.
    list(c);list(d);elapsed=c.antic.advanceCpu(1300,c);small=0;
    for(unsigned i=0;i<1300;++i)small+=d.antic.advanceCpu(1,d);
    assert(elapsed==small&&c.antic.scanline==d.antic.scanline&&c.antic.remainder==d.antic.remainder);
    std::cout<<"PASS: CP25 DLI/VBI cycle landmarks, HBLANK sample, JVB pointer, VCOUNT, DMA budget and chunk invariance\n";
}

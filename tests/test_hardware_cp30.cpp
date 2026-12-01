#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
int main(){
    Bus b;b.reset();auto& a=b.antic;
    b.write(0xd400,0x22);b.write(0xd402,0xff);b.write(0xd403,3);
    b.write(0x3ff,0x70);b.write(0,0x11);b.write(1,0x12);
    a.advance(8*114,b);a.prepareScanline(b);
    assert(a.listPC==0x3ff&&a.displayListFetches==1&&a.activeMode==0);
    a.advance(1,b);b.write(0x3ff,0xcf); // LMS, DLI, one raster
    a.advance(1,b);assert(a.listPC==0&&a.activeMode==15&&a.displayListFetches==3);
    b.write(0x3ff,0x70); // instruction already latched
    a.advance(4,b);b.write(0,0x34);
    a.advance(1,b);assert(a.listPC==1&&a.dlAddressLow==0x34&&a.nmiStatus==0x80);
    b.write(0,0x56);b.write(1,0x23);
    a.advance(1,b);assert(a.screenAddress==0x2334&&a.listPC==2);
    b.write(1,0x99);assert(a.screenAddress==0x2334);
    // A CPU read must not bypass newly discovered LMS DMA slots.
    b.reset();b.write(0xd400,0x22);b.write(0xd403,2);b.write(0x200,0x48);
    a.advance(8*114,b);assert(a.advanceCpu(6,b)==9);assert(a.remainder==9&&a.listPC==0x203);
    std::cout<<"PASS: slot-timed display-list instruction and address, 1KiB wrap, DLI and dynamic bus ownership\n";
}

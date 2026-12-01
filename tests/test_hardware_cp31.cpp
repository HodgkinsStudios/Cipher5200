#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
int main(){
    Bus b;b.reset();auto& a=b.antic;
    // Blank line: color write at cycle 64 = sample 160, plus two samples.
    b.write(0xc01a,2);a.advance(8*114+64,b);
    b.write(0xc01a,0x0e);a.advance(40,b);
    assert(b.video.pixels[0]==0xff222222 && b.video.pixels[161]==0xff222222);
    assert(b.video.pixels[162]==0xffeeeeee && b.video.pixels[319]==0xffeeeeee);
    // Multiple colors in one line; next line inherits final register value.
    b.reset();b.write(0xc01a,2);a.advance(8*114+30,b);
    b.write(0xc01a,4);a.advance(10,b);b.write(0xc01a,6);a.advance(64,b);
    assert(b.video.pixels[25]==0xff222222&&b.video.pixels[26]==0xff444444);
    assert(b.video.pixels[65]==0xff444444&&b.video.pixels[66]==0xff666666);
    a.advance(114,b);assert(b.video.pixels[320]==0xff666666);
    // Overlap at x=20; CPU collision read must see it before line-end.
    b.reset();b.write(0xc000,58);b.write(0xc001,58);b.write(0xc00d,0xff);b.write(0xc00e,0xff);
    a.advance(8*114+30,b);b.beginCpuTiming();assert(b.cpuRead(0xc00c)==2);b.finishCpuTiming(1);
    a.advance(10,b);b.write(0xc01e,0);assert(b.read(0xc00c)==0);
    a.advance(63,b);assert(b.read(0xc00c)==0); // old collision cannot re-latch
    // Clearing during an overlap allows future clocks to re-latch it.
    b.reset();b.write(0xc000,58);b.write(0xc001,58);b.write(0xc00d,0xff);b.write(0xc00e,0xff);
    a.advance(8*114+30,b);b.write(0xc01e,0);assert(b.read(0xc00c)==0);a.advance(74,b);assert(b.read(0xc00c)==2);
    std::cout<<"PASS: incremental raster color delay, multiple spans, midline collision read/clear and relatch\n";
}

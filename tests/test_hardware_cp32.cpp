#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
int main(){
    Bus b;b.reset();auto& a=b.antic;
    b.write(0xc012,0x0e);b.write(0xc000,60);b.write(0xc00d,0xff);
    a.advance(8*114+32,b); // x=32: old sprite already shifting from x=24
    b.write(0xc00d,0);a.advance(72,b);
    for(unsigned x=24;x<40;++x)assert(b.video.pixels[x]==0xffeeeeee);
    assert(b.video.pixels[40]==0xff000000);
    // Position reload can create a second copy; changed GRAF is latched
    // only by the later trigger, not applied to the first copy.
    b.reset();b.write(0xc012,0x0e);b.write(0xc000,60);b.write(0xc00d,0xff);
    a.advance(8*114+32,b);b.write(0xc000,80);b.write(0xc00d,0x80);a.advance(72,b);
    for(unsigned x=24;x<40;++x)assert(b.video.pixels[x]==0xffeeeeee);
    assert(b.video.pixels[64]==0xffeeeeee&&b.video.pixels[65]==0xffeeeeee&&b.video.pixels[66]==0xff000000);
    // HPOS change reaches the comparator five color clocks later.
    b.reset();b.write(0xc012,0x0e);b.write(0xc000,61);b.write(0xc00d,0x80);
    a.advance(8*114+28,b);b.write(0xc000,80);a.advance(76,b);
    // x=26 coincides with the delayed change; old position must not trigger.
    assert(b.video.pixels[26]==0xff000000&&b.video.pixels[64]==0xffeeeeee);
    // GRAF propagation is three clocks: a trigger before that sees old data.
    b.reset();b.write(0xc012,0x0e);b.write(0xc000,58);b.write(0xc00d,0x80);
    a.advance(8*114+28,b);b.write(0xc00d,0);a.advance(76,b);
    assert(b.video.pixels[20]==0xffeeeeee);
    // Clipped left edge preserves the already-shifting image.
    b.reset();b.write(0xc012,0x0e);b.write(0xc000,46);b.write(0xc00d,0x30);
    a.advance(8*114+104,b);assert(b.video.pixels[0]==0xffeeeeee&&b.video.pixels[3]==0xffeeeeee&&b.video.pixels[4]==0xff000000);
    std::cout<<"PASS: sprite shift latches, retrigger, GRAF/HPOS propagation and left clipping\n";
}

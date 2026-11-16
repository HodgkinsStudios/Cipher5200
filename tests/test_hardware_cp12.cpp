#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
using namespace cipher5200;

static Bus missile(uint8_t bits) {
    Bus b;b.reset();
    b.write(0xc01a,0); // background color 0 (black)
    b.write(0xc012,0x0e); // player/missile color 0
    b.write(0xc01d,1); // enable missile graphics
    b.write(0xc004,48); // missile 0 begins at x=0
    b.write(0xc011,bits);
    b.antic.advance(9*114,b); // first visible scanline
    return b;
}
int main() {
    // GRAFM bit 1 is the LEFT pixel and bit 0 is the RIGHT pixel.
    // CP11 reversed these, causing collision/graphics off-by-two-pixels.
    {
        const auto left=missile(0x02);
        assert(left.video.pixels[0]!=left.video.pixels[4]);
        assert(left.video.pixels[0]==left.video.pixels[1]);
        assert(left.video.pixels[2]==left.video.pixels[4]);
        const auto right=missile(0x01);
        assert(right.video.pixels[0]==right.video.pixels[4]);
        assert(right.video.pixels[2]!=right.video.pixels[4]);
        assert(right.video.pixels[2]==right.video.pixels[3]);
    }
    // Hardware documentation: disabled timer sources do not latch IRQST.
    // An IRQEN=0 write clears pending statuses. Re-enabling must not
    // retroactively latch a masked timer event.
    {
        Pokey p;p.reset();p.write(0x0f,3);p.write(0,0);p.write(0x0e,0);
        p.write(9,0);p.advance(200);
        assert(p.timerEvents[0]!=0);
        assert((p.irqStatus&1u)!=0 && !p.irqActive());
        p.write(0x0e,1);
        assert((p.irqStatus&1u)!=0 && !p.irqActive());
        p.advance(28);
        assert((p.irqStatus&1u)==0 && p.irqActive());
        p.write(0x0e,0);
        assert((p.irqStatus&1u)!=0 && !p.irqActive());
    }
    std::cout<<"PASS: CP12 GTIA GRAFM MSB-first rendering and POKEY IRQ mask/ack semantics\n";
}

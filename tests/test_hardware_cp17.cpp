#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
using namespace cipher5200;

// Exercise GTIA directly with a synthetic pixel. Framebuffer pixels begin
// pre-painted as the playfield would by ANTIC; collisions must remain valid
// even if priority hides an overlapping sprite.
static bool spriteVisible(uint8_t prior,uint8_t pf,unsigned player) {
    Bus b;b.reset();
    b.write(0xc01d,2); // players enabled
    b.write(0xc01b,prior);
    b.write(0xc000+player,48);
    b.write(0xc00d+player,0x80);
    b.write(0xc012+player,0x5e);
    b.video.pixels[0]=0xff123456;
    b.video.playfieldMask[0]=pf;
    b.gtia.compositeScanline(8,b);
    assert((b.read(static_cast<uint16_t>(0xc004+player))&pf)==pf);
    assert((b.read(static_cast<uint16_t>(0xc004+player))&~pf)==0);
    return b.video.pixels[0]!=0xff123456u;
}
int main() {
    // Official PRIOR=1: all players ahead of all playfields.
    assert(spriteVisible(0x01,1,3));
    assert(spriteVisible(0x01,8,0));
    // PRIOR=2: P0/1 in front, PF0..3 then P2/3 behind.
    assert(spriteVisible(0x02,1,0));
    assert(!spriteVisible(0x02,1,2));
    assert(!spriteVisible(0x02,8,3));
    // PRIOR=4: every playfield in front of every player.
    assert(!spriteVisible(0x04,1,0));
    assert(!spriteVisible(0x04,8,3));
    assert(spriteVisible(0x04,0,0));
    // PRIOR=8: PF0/1 in front, then all players, then PF2/3.
    assert(!spriteVisible(0x08,1,0));
    assert(!spriteVisible(0x08,2,3));
    assert(spriteVisible(0x08,4,3));
    assert(spriteVisible(0x08,8,0));
    // A lower-numbered missile can outrank a higher-numbered player.
    {
        Bus b;b.reset();
        b.write(0xc01d,3);
        b.write(0xc01b,1);
        b.write(0xc007,48); b.write(0xc004,48); // M3 and M0 at x=0
        b.write(0xc003,48);b.write(0xc010,0x80); // player 3 at x=0
        b.write(0xc011,0x02);  // missile 0 MSB; order in GRAFM
        b.write(0xc012,0x4e);b.write(0xc015,0xbe);
        b.video.pixels[0]=0xff123456;
        b.gtia.compositeScanline(8,b);
        const uint32_t combined=b.video.pixels[0];
        b.write(0xc003,0); // remove P3
        b.gtia.compositeScanline(8,b);
        assert(combined==b.video.pixels[0]);
        // Missile-to-player collisions are kept even for hidden objects.
        assert((b.read(0xc008)&8)!=0);
        b.write(0xc01e,0);
        assert(b.read(0xc008)==0);
    }
    // Fifth-player emulation: missiles must take COLPF3, layer above
    // playfields, and retain their independent missile collision latches.
    const auto testFifth=[](uint8_t mode,uint8_t field,int player,bool missile) {
        Bus b;b.reset();
        b.write(0xc01d,3);
        b.write(0xc01b,static_cast<uint8_t>(mode|0x10));
        b.write(0xc019,0xa8); // fifth-player color
        b.write(0xc012,0x5e);b.write(0xc014,0x6e);
        if (player>=0) {
            b.write(static_cast<uint16_t>(0xc000+player),48);
            b.write(static_cast<uint16_t>(0xc00d+player),0x80);
        }
        if (missile) {
            b.write(0xc004,48);
            b.write(0xc011,0x02);
        }
        b.video.pixels[0]=0xff123456;
        b.video.playfieldMask[0]=field;
        b.gtia.compositeScanline(8,b);
        if (missile && player>=0) assert((b.read(0xc008)&(1u<<player))!=0);
        return b.video.pixels[0];
    };
    constexpr uint32_t pfPixel=0xff123456u;
    const uint32_t fifth=testFifth(1,0,-1,true);
    assert(fifth!=pfPixel);
    assert(testFifth(1,1,-1,true)==fifth);
    assert(testFifth(1,1,0,true)==testFifth(1,1,0,false)); // P0 beats P5
    assert(testFifth(2,1,0,true)==testFifth(2,1,0,false)); // P0 beats P5
    assert(testFifth(2,1,2,true)==fifth); // P5 beats P2 and PF
    assert(testFifth(4,1,0,true)==fifth); // P5 overrides PF0 and P0
    assert(testFifth(8,1,0,true)==fifth); // GTIA's documented PRIOR8 quirk
    assert(testFifth(8,4,0,true)==testFifth(8,4,0,false));
    // Multicolor also applies to pairs of missiles when not used as P5.
    const auto multiMissiles=[](uint8_t masks,uint8_t pri,uint8_t color0,uint8_t color1) {
        Bus b;b.reset();b.write(0xc01d,1);b.write(0xc01b,pri);
        b.write(0xc004,48);b.write(0xc005,48);
        b.write(0xc011,masks);b.write(0xc012,color0);b.write(0xc013,color1);
        b.gtia.compositeScanline(8,b);
        return b.video.pixels[0];
    };
    const uint32_t blended=multiMissiles(0x0a,0x21,0x0e,0x60);
    assert(blended==multiMissiles(0x02,0x01,0x6e,0));
    assert(blended!=multiMissiles(0x0a,0x01,0x0e,0x60));
    std::cout << "PASS: CP17 GTIA official PRIOR 1/2/4/8 orders, PF2/PF3 layering, collision latches, fifth-player layering, multicolor missiles\n";
}

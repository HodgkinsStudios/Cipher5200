#include "Cipher5200/Core.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace cipher5200 {
namespace {
// Diagnostic palette shared in purpose with Video.cpp (exact NTSC calibration
// is deferred). No dependent libraries are used by the portable core.
uint32_t colorArgb(uint8_t c) noexcept {
    // Cache palette generation: trigonometric NTSC approximation must never
    // run per sprite pixel on a low-power Ubuntu laptop.
    static const auto lookup=[]() noexcept {
        std::array<uint32_t,256> out{};
        constexpr double pi=3.14159265358979323846;
        for (unsigned c=0;c<256;++c) {
            const unsigned l=c&15, h=c>>4;
            if (!h) {
                const uint32_t g=l*17u;
                out[c]=0xff000000u|(g<<16)|(g<<8)|g;
                continue;
            }
            const double theta=(h-1)*2*pi/15., lum=.07+.88*l/15.;
            const auto channel=[&](double a)->uint32_t {
                return static_cast<uint32_t>(std::clamp(int((lum+.21*std::cos(theta+a))*255.),0,255));
            };
            out[c]=0xff000000u|(channel(0)<<16)|(channel(-2*pi/3)<<8)|channel(2*pi/3);
        }
        return out;
    }();
    return lookup[c];
}
unsigned scale(uint8_t value) noexcept { return ((value&3)==3)?4u:((value&3)==1)?2u:1u; }
}

void Gtia::observeTriggers(const std::array<bool,21>& buttons) noexcept {
    if (!(registers[0x1d]&4)) {
        triggerLatch.fill(1);
    } else if (buttons[4]) {
        triggerLatch[0]=0;
    }
}

void Gtia::fetchPlayerMissile(uint16_t line, const Bus& bus) noexcept {
    if (line>=240+8) return;
    const auto dmactl=bus.antic.registers[0];
    const bool single=(dmactl&0x10)!=0;
    const uint16_t base=static_cast<uint16_t>((bus.antic.registers[7] & (single?0xf8:0xfc))<<8);
    const unsigned index=single?line:(line>>1);
    // Data slots are independently enabled; only DMA modifies GRAFxx, not
    // direct CPU writes.  The GTIA GRACTL register controls visibility.
    // GRACTL enables automatic transfer into the graphics registers;
    // DMACTL independently enables the corresponding ANTIC fetch.
    if ((dmactl&0x0c) && (registers[0x1d]&0x01)) {
        const auto offset=single?0x300u:0x180u;
        const uint8_t fetched=bus.read(static_cast<uint16_t>(base+offset+index));
        for (unsigned m=0;m<4;++m) {
            if (!(registers[0x1c]&(1u<<m)) || (line&1u)) {
                const uint8_t pair=static_cast<uint8_t>(3u<<(2*m));
                registers[0x11]=static_cast<uint8_t>((registers[0x11]&~pair)|(fetched&pair));
            }
        }
    }
    if ((dmactl&0x08) && (registers[0x1d]&0x02)) {
        const auto offset=single?0x400u:0x200u;
        const auto stride=single?0x100u:0x80u;
        for (unsigned i=0;i<4;++i) {
            if (!(registers[0x1c]&(0x10u<<i)) || (line&1u))
                registers[0x0d+i]=bus.read(static_cast<uint16_t>(base+offset+i*stride+index));
        }
    }
}

void Gtia::compositeScanline(uint16_t line,Bus& bus) noexcept {
    if (line<8 || line>247) return;
    if (!(registers[0x1d]&3)) return;
    constexpr int leftColorClock=48;
    constexpr unsigned width=Video::Width;
    std::array<uint8_t,width> players{}, missiles{};
    const auto plot=[&](std::array<uint8_t,width>& mask,int pos,int count,uint8_t id) {
        for (int k=0;k<count;++k) {
            const int x=pos+k;
            if (x>=0 && x<int(width)) mask[static_cast<unsigned>(x)] |= id;
        }
    };
    if (registers[0x1d]&2) {
        for (unsigned p=0;p<4;++p) {
            const uint8_t bits=registers[0x0d+p];
            if (!bits) continue;
            const unsigned mul=scale(registers[8+p]);
            const int start=(int(registers[p])-leftColorClock)*2;
            for (unsigned b=0;b<8;++b)
                if (bits&(0x80u>>b)) plot(players,start+int(b*2*mul),int(2*mul),static_cast<uint8_t>(1u<<p));
        }
    }
    if (registers[0x1d]&1) {
        const uint8_t bits=registers[0x11];
        for (unsigned m=0;m<4;++m) {
            const uint8_t data=static_cast<uint8_t>((bits>>(2*m))&3);
            const unsigned mul=scale(static_cast<uint8_t>(registers[0x0c]>>(2*m)));
            const int start=(int(registers[4+m])-leftColorClock)*2;
            for (unsigned b=0;b<2;++b)
                if (data&(2u>>b)) plot(missiles,start+int(b*2*mul),int(2*mul),static_cast<uint8_t>(1u<<m));
        }
    }
    const uint32_t offset=uint32_t(line-8)*width;
    const uint8_t priority=registers[0x1b];
    for (unsigned x=0;x<width;++x) {
        const uint8_t pf=bus.video.playfieldMask[x];
        const uint8_t ps=players[x];
        const uint8_t ms=missiles[x];
        for (unsigned i=0;i<4;++i) {
            if (ps & (1u<<i)) {
                collisions[4+i]=static_cast<uint8_t>(collisions[4+i]|pf);
                collisions[12+i]=static_cast<uint8_t>(collisions[12+i]|(ps&~(1u<<i)));
            }
            if (ms & (1u<<i)) {
                collisions[i]=static_cast<uint8_t>(collisions[i]|pf);
                collisions[8+i]=static_cast<uint8_t>(collisions[8+i]|ps);
            }
        }
        if (!(ps|ms)) continue;
        // The four documented single-bit PRIOR modes are priority *orders*,
        // not a simple "any playfield" test.  In particular PRIOR=$08 puts
        // PF0/PF1 ahead of every player but PF2/PF3 *behind* every player;
        // PRIOR=$02 puts P0/P1 ahead of PF0..PF3 but P2/P3 behind them.
        // The order also applies between overlapping players and missiles:
        // an M0 can be in front of a P3. Collision latches above are updated
        // independently from whichever object wins the visible pixel.
        // With PRIOR bit 4 set, missiles become the fifth player, colored
        // COLPF3. Their priority is PF3-like but they always win over the
        // other playfields. Mode 8 has a documented special interaction:
        // PF0/1 plus fifth player wins even over regular players, while
        // without PF0/1 the players remain ahead of the fifth player.
        // This handles the four ordinary priority modes; unusual mixtures of
        // PRIOR low bits and GTIA modes still need gate-level emulation.
        const uint8_t mode=static_cast<uint8_t>(priority&15);
        if (ms && (priority&0x10)) {
            const bool fifthWins=(mode==4) || (mode==8 && (pf&3u)) ||
                (mode==2 && !(ps&3u)) ||
                (mode==1 && !ps) ||
                (mode==8 && !ps) ||
                (mode!=1 && mode!=2 && mode!=4 && mode!=8 && !ps);
            if (fifthWins) {
                bus.video.pixels[offset+x]=colorArgb(registers[0x19]);
                continue;
            }
        }
        // Encodings: 0..3 = PF0..3; 4..7 = P0..3 (and corresponding missiles).
        static constexpr std::array<uint8_t,8> order01{{4,5,6,7,0,1,2,3}};
        static constexpr std::array<uint8_t,8> order02{{4,5,0,1,2,3,6,7}};
        static constexpr std::array<uint8_t,8> order04{{0,1,2,3,4,5,6,7}};
        static constexpr std::array<uint8_t,8> order08{{0,1,4,5,6,7,2,3}};
        const std::array<uint8_t,8>* order=nullptr;
        switch (mode) {
            case 1: order=&order01; break;
            case 2: order=&order02; break;
            case 4: order=&order04; break;
            case 8: order=&order08; break;
            default: order=&order01; break; // multi-bit/zero modes still provisional
        }
        int object=-1;
        bool selectedMissile=false;
        bool pfWins=false;
        // Fifth-player missiles not selected above must not be mistaken for
        // regular P0-P3 graphics by the priority order.
        const uint8_t objectMask=static_cast<uint8_t>(ps|((priority&0x10)?0u:ms));
        for (unsigned rank=0;rank<order->size();++rank) {
            const unsigned candidate=(*order)[rank];
            if (candidate<4) {
                if (pf&(1u<<candidate)) { pfWins=true; break; }
            } else {
                const unsigned index=candidate-4;
                if (objectMask&(1u<<index)) {
                    object=static_cast<int>(index);
                    selectedMissile=!(ps&(1u<<index));
                    break;
                }
            }
        }
        if (pfWins || object<0) continue;
        uint8_t c=registers[0x12+unsigned(object)];
        if (priority&0x20) { // MULTI: only adjacent player/missile pairs blend
            const uint8_t pairMask=selectedMissile?ms:ps;
            if ((pairMask&3u)==3u && object<2)
                c=static_cast<uint8_t>(registers[0x12]|registers[0x13]);
            if ((pairMask&12u)==12u && object>=2)
                c=static_cast<uint8_t>(registers[0x14]|registers[0x15]);
        }
        bus.video.pixels[offset+x]=colorArgb(c);
    }
}
} // namespace cipher5200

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

void Gtia::observeTriggers(const std::array<bool,4>& triggers) noexcept {
    if (!(registers[0x1d]&4)) triggerLatch.fill(1);
    else for (unsigned i=0;i<4;++i) if (triggers[i]) triggerLatch[i]=0;
}

void Gtia::fetchPlayerMissile(uint16_t line, const Bus& bus) noexcept {
    fetchPlayerMissileSlot(line,0,bus);
    for (unsigned slot=2;slot<=5;++slot) fetchPlayerMissileSlot(line,slot,bus);
}
void Gtia::fetchPlayerMissileSlot(uint16_t line,unsigned slot,const Bus& bus) noexcept {
    if (line>=240+8) return;
    const auto dmactl=bus.antic.registers[0];
    const bool single=(dmactl&0x10)!=0;
    const uint16_t base=static_cast<uint16_t>((bus.antic.registers[7] & (single?0xf8:0xfc))<<8);
    const unsigned index=single?line:(line>>1);
    // Data slots are independently enabled; only DMA modifies GRAFxx, not
    // direct CPU writes. GRACTL gates DMA transfers, not visibility.
    // GRACTL enables automatic transfer into the graphics registers;
    // DMACTL independently enables the corresponding ANTIC fetch.
    if (slot==0 && (dmactl&0x0c) && (registers[0x1d]&0x01)) {
        const auto offset=single?0x300u:0x180u;
        const uint8_t fetched=bus.read(static_cast<uint16_t>(base+offset+index));
        for (unsigned m=0;m<4;++m) {
            if (!(registers[0x1c]&(1u<<m)) || (line&1u)) {
                const uint8_t pair=static_cast<uint8_t>(3u<<(2*m));
                registers[0x11]=static_cast<uint8_t>((registers[0x11]&~pair)|(fetched&pair));
            }
        }
    }
    if (slot>=2 && slot<=5 && (dmactl&0x08) && (registers[0x1d]&0x02)) {
        const auto offset=single?0x400u:0x200u;
        const auto stride=single?0x100u:0x80u;
        const unsigned i=slot-2;
        if (!(registers[0x1c]&(0x10u<<i)) || (line&1u))
            registers[0x0d+i]=bus.read(static_cast<uint16_t>(base+offset+i*stride+index));
    }
}

void Gtia::compositeScanline(uint16_t line,Bus& bus,unsigned first,unsigned last,const std::array<uint8_t,32>* raster) noexcept {
    if (line<8 || line>247) return;
    const auto& regs=raster?*raster:registers;
    constexpr int leftColorClock=48;
    constexpr unsigned width=Video::Width;
    std::array<uint8_t,width> players{}, missiles{};
    const auto plot=[&](std::array<uint8_t,width>& mask,int pos,int count,uint8_t id) {
        for (int k=0;k<count;++k) {
            const int x=pos+k;
            if (x>=int(first) && x<int(last)) mask[static_cast<unsigned>(x)] |= id;
        }
    };
    if (raster) {
        // Each object's graphics latch loads only when HPOS matches the
        // running color clock. CPU GRAF writes affect future reloads, not
        // the unshifted bits of a player already on the screen.
        for (unsigned object=0;object<8;++object) {
            const bool missile=object>=4;
            const unsigned p=object&3;
            auto& state=spriteShift[object];
            const unsigned hpos=regs[object];
            const unsigned mul=scale(missile?uint8_t(regs[0x0c]>>(2*p)):regs[8+p]);
            const uint8_t bits=missile?uint8_t(((regs[0x11]>>(2*p))&3)<<6):regs[0x0d+p];
            const unsigned count=missile?2u:8u;
            auto load=[&] {state={uint8_t(state.data|bits),static_cast<uint8_t>(count),0};};
            if (first==0) {
                state={};
                if (hpos<unsigned(leftColorClock)) {
                    const unsigned distance=leftColorClock-hpos;
                    const unsigned skip=distance/mul;
                    if (skip<count) {load();state.data=uint8_t(state.data<<skip);state.bitsLeft=uint8_t(count-skip);state.phase=uint8_t(distance%mul);}
                }
            }
            const unsigned endClock=leftColorClock+last/2;
            unsigned clock=leftColorClock+first/2;
            while (clock<endClock) {
                if (!state.bitsLeft && clock!=hpos) {
                    if (hpos<clock || hpos>=endClock) break;
                    clock=hpos;
                }
                if (clock==hpos) load();
                if (state.data&0x80) plot(missile?missiles:players,int((clock-leftColorClock)*2),2,uint8_t(1u<<p));
                if (++state.phase>=mul) {
                    state.phase=0;state.data=uint8_t(state.data<<1);--state.bitsLeft;
                }
                ++clock;
            }
        }
    } else {
    {
        for (unsigned p=0;p<4;++p) {
            const uint8_t bits=regs[0x0d+p];
            if (!bits) continue;
            const unsigned mul=scale(regs[8+p]);
            const int start=(int(regs[p])-leftColorClock)*2;
            for (unsigned b=0;b<8;++b)
                if (bits&(0x80u>>b)) plot(players,start+int(b*2*mul),int(2*mul),static_cast<uint8_t>(1u<<p));
        }
    }
    {
        const uint8_t bits=regs[0x11];
        for (unsigned m=0;m<4;++m) {
            const uint8_t data=static_cast<uint8_t>((bits>>(2*m))&3);
            const unsigned mul=scale(static_cast<uint8_t>(regs[0x0c]>>(2*m)));
            const int start=(int(regs[4+m])-leftColorClock)*2;
            for (unsigned b=0;b<2;++b)
                if (data&(2u>>b)) plot(missiles,start+int(b*2*mul),int(2*mul),static_cast<uint8_t>(1u<<m));
        }
    }
    }
    const uint32_t offset=uint32_t(line-8)*width;
    const uint8_t priority=regs[0x1b];
    for (unsigned x=first;x<last;++x) {
        const uint8_t ps=players[x],ms=missiles[x];
        if (!(ps|ms)) continue;
        const uint8_t hires=bus.video.hiresMask[x];
        const uint8_t pf=hires?uint8_t(bus.video.playfieldMask[x&~1u]|bus.video.playfieldMask[x|1u]):bus.video.playfieldMask[x];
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
        // Four independent priority-control bits select cross-inhibit gates,
        // rather than selecting one of four total orders. This also models
        // mode 0 color ORs and black output from conflicting priority bits.
        const uint8_t fields=hires?4:pf;
        const uint8_t code=bus.video.specialCode[x];
        const unsigned special=priority>>6;
        const bool fifth=(priority&0x10)&&ms;
        uint8_t objects=uint8_t(ps|((priority&0x10)?0u:ms));
        // GTIA 10 player-colored playfield inputs participate in priority,
        // but never in the real player collision latches above.
        if (special==2 && code<4) objects|=uint8_t(1u<<code);
        const bool p01=objects&3,p23=objects&12,pf01=fields&3,pf23=(fields&12)||fifth;
        const bool pri0=priority&1,pri1=priority&2,pri2=priority&4,pri3=priority&8;
        const bool multi=priority&0x20;
        const bool gate01=!(pf01&&(pri2||pri3))&&!(pri2&&pf23);
        const bool gate23=!p01&&!(pf23&&(pri1||pri2))&&!(pf01&&!pri0);
        uint8_t visibleObjects=0;
        if (gate01) {
            visibleObjects=objects&3;
            if (!multi && (visibleObjects&1)) visibleObjects=1;
        }
        if (gate23) {
            visibleObjects|=objects&12;
            if (!multi && (visibleObjects&4)) visibleObjects&=uint8_t(~8u);
        }
        const bool showPF01=!(p23&&pri0)&&!(p01&&(pri0||pri1));
        const bool showPF23=!(p23&&(pri0||pri3))&&!(p01&&!pri2);
        // P5 normally has PF3 priority, but replaces any winning PF0/1
        // signal as well. This produces the known PRIOR=8 overlap quirk.
        const bool showPF3=((fields&8)||fifth) && (showPF23||(fifth&&pf01&&showPF01));
        uint8_t visibleFields=showPF3?8:0;
        if (!showPF3) {
            if (showPF01) visibleFields|=fields&3;
            if (showPF23) visibleFields|=fields&4;
        }
        // A pre-painted playfield with no contributing sprite keeps its
        // existing color. All other outputs use the active color gates.
        if (!visibleObjects && visibleFields && !(fifth&&showPF3)) continue;
        uint8_t c=0;
        for (unsigned i=0;i<4;++i) {
            if (visibleObjects&(1u<<i)) c|=regs[0x12+i];
            if (visibleFields&(1u<<i)) c|=regs[0x16+i];
        }
        if (fifth&&showPF3 && code!=0xff) {
            if (special==1) c|=code;
            else if (special==3) c=uint8_t((c|(code<<4))&(code?0xff:0xf0));
        }
        // High-res data bypasses priority gates and substitutes luminance
        // from PF1 onto the chosen color (including players and missiles).
        if (hires==2) c=uint8_t((c&0xf0)|(regs[0x17]&15));
        bus.video.pixels[offset+x]=colorArgb(c);
    }
}
} // namespace cipher5200

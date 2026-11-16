#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>
using cipher5200::Pokey;

static std::vector<int16_t> render(Pokey& p, uint32_t clocks) {
    p.advance(clocks);
    std::vector<int16_t> output(8192);
    const size_t n=p.drainAudio(output.data(), output.size());
    output.resize(n);
    return output;
}
int main() {
    // 64kHz / 15kHz base divisions and high speed +4 channel divider.
    {
        Pokey p;p.reset();p.write(0xf,3);p.write(0x0e,0x07);p.write(0,0);p.write(9,0);
        p.advance(23);assert(p.timerEvents[0]==0 && p.irqStatus==0xff);
        p.advance(1);assert(p.timerEvents[0]==1 && !(p.irqStatus&1));
        p.advance(4);assert(p.timerEvents[0]==1);
        p.write(0x0e,0);assert(p.irqStatus&1);assert(!p.irqActive());
        p.write(0x0e,1);assert(p.irqStatus&1); // re-enabling doesn't recreate pending IRQ
        p.advance(28);assert(!(p.irqStatus&1) && p.irqActive());
        p.write(8,1);p.write(9,0);p.advance(26);assert(p.timerEvents[0]==2);
        p.advance(1);assert(p.timerEvents[0]==3); // first 15kHz pulse at SKCTL+83
        p.write(8,0x40);p.write(9,0);p.advance(7);assert(p.timerEvents[0]==3);
        p.advance(1);assert(p.timerEvents[0]==4); // fast clock +4
    }
    // Disabled sources cannot latch pending timer IRQs. Enabling later
    // does not recreate old expirations; the next tick asserts the line.
    {
        Pokey p;p.reset();p.write(0xf,3);p.write(0,0);p.write(9,0);
        p.advance(56);assert((p.irqStatus&1)==1 && !p.irqActive());
        p.write(0x0e,1);assert((p.irqStatus&1)==1 && !p.irqActive());
        p.advance(28);assert((p.irqStatus&1)==0 && p.irqActive());
        p.write(0x0e,0);assert((p.irqStatus&1)==1 && !p.irqActive());
    }
    // 16-bit timer 1+2, 3+4, distinct timer sources and IRQ mapping.
    {
        Pokey p;p.reset();p.write(0xf,3);p.write(8,0x78); // fast 1 and 3, both 16-bit joins
        p.write(0,0);p.write(2,0);p.write(4,1);p.write(6,0);
        p.write(0x0e,0x07);p.write(9,0);
        p.advance(8);
        assert(p.timerEvents[0]==1 && p.timerEvents[2]==0);
        assert((p.irqStatus&0x01)==0 && (p.irqStatus&0x06)==0x06);
        p.advance(3);assert(p.timerEvents[1]==1); // linked low/high +7
        assert((p.irqStatus&2)==0);
        p.advance(1);assert(p.timerEvents[3]==1); // joined 3/4 (1+7)
        assert((p.irqStatus&4)==0);
        p.write(0x0e,0x04);
        assert((p.irqStatus&3)==3 && (p.irqStatus&4)==0);
        p.write(0x0e,0);assert(!p.irqActive());
    }
    // Unrelated clock domains should never resynchronize based on how many
    // advance() calls were made: tests determinism through sample and timer edges.
    {
        Pokey a,b;a.reset();b.reset();a.write(0xf,3);b.write(0xf,3);
        for (auto* p:{&a,&b}) {
            p->write(0xf,3);
            p->write(8,0x80); // 9-bit noise source
            p->write(0,17);p->write(1,0x8f); // pure poly9/17 distortion
            p->write(2,10);p->write(3,0xaf); // pure tone
            p->write(4,3);p->write(5,0x4b); // poly5 gated poly4
            p->write(6,1);p->write(7,0x9c);
            p->write(9,0);
        }
        const auto whole=render(a,50000);
        uint32_t remaining=50000;
        while (remaining) {const uint32_t n=std::min<uint32_t>(remaining,1+(remaining%73));b.advance(n);remaining-=n;}
        std::vector<int16_t> split(8192);
        split.resize(b.drainAudio(split.data(),split.size()));
        assert(whole==split);
        assert(a.timerEvents==b.timerEvents && a.randByte()==b.randByte());
        assert(whole.size()>1000);
        assert(std::any_of(whole.begin(),whole.end(),[](int16_t x){return x!=0;}));
        assert(*std::min_element(whole.begin(),whole.end()) != *std::max_element(whole.begin(),whole.end()));
        assert(a.masterCycles==50000);
    }
    // Distortion and high-pass select audio output: same frequency, independent
    // waveforms, not the CP09 square-wave fallback.
    {
        Pokey pure,poly,filtered;
        for (auto* p:{&pure,&poly,&filtered}) {p->reset();p->write(0xf,3);p->write(0,8);p->write(1,0xaf);p->write(9,0);}
        poly.write(1,0x8f); // poly9/17 only
        filtered.write(4,2);filtered.write(5,0xaf);
        filtered.write(8,0x04); // filter channel1 using channel3
        auto a=render(pure,20000),b=render(poly,20000),c=render(filtered,20000);
        assert(a!=b && a!=c);
    }
    // Volume-only DAC still works without a timer strobe, and changing the
    // 4-bit volume changes output immediately on next PCM sample.
    {
        Pokey p;p.reset();p.write(0xf,3);p.write(1,0x13);
        const auto quiet=render(p,2000);
        p.write(1,0x1e);
        const auto loud=render(p,2000);
        assert(!quiet.empty() && !loud.empty());
        // CP11 time-integrated PCM bridges a volume change at sample boundary.
        assert(quiet[0]==1140 && loud[0]>1140 && loud[0]<=5320 && loud.back()==5320);
    }
    // RANDOM nine and seventeen bit modes use different shift registers,
    // rather than one high-bit slice of the same seeded LFSR.
    {
        Pokey p;p.reset();p.write(0xf,3);p.advance(100);
        const uint8_t r17=p.randByte();p.write(8,0x80);
        assert(p.randByte()!=r17);
        assert(p.poly4 && p.poly5 && p.poly9 && p.poly17);
        assert(p.poly4<16 && p.poly5<32 && p.poly9<512 && p.poly17<131072);
    }
    // SKCTL initialization freezes the polynomial clock until re-enabled.
    {
        Pokey p;p.reset();assert(p.randByte()==0xff);
        p.write(0,0);p.write(0x0e,1);p.write(9,0);
        p.advance(112);assert(p.timerEvents[0]==0 && p.randByte()==0xff);
        p.write(0xf,3);p.advance(32);
        assert(p.timerEvents[0]==1 && p.randByte()!=0xff);
        p.write(0xf,0);p.advance(100);
        assert(p.randByte()==0xff && p.timerRemaining[0]==0);
    }
    // Fast potentiometer scanning is selected by SKCTL bit 2.
    {
        Pokey p;p.reset();std::array<bool,21> buttons{};
        p.write(0xf,7);p.startPotScan(buttons,true);
        p.advance(111);assert(p.readPot(0)==111);
        p.advance(1);assert(p.readPot(0)==112 && !(p.allPot&1u));
        p.advance(116);assert(p.readPot(7)==228 && p.allPot==0);
    }
    std::cout<<"PASS: CP10 POKEY clocks, joined timers, 1/2/4 IRQ, chunk-stable PCM, distortion, filters, DAC, RNG\n";
}

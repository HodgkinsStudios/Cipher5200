#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
using cipher5200::Pokey;
static std::vector<int16_t> pcm(Pokey& p) {
    std::vector<int16_t> values(8192);
    values.resize(p.drainAudio(values.data(),values.size()));
    return values;
}
int main() {
    // Altirra hardware reference: effective 64kHz timer IRQ pulse at
    // SKCTL-init-exit +24 clocks, then every 28. Both channels see the
    // SAME divider, not separate 28-clocks-since-their-last-STIMER phases.
    {
        Pokey p;p.reset();p.write(0,0);p.write(2,0);p.write(14,3);p.write(15,3);
        assert(p.slow64UntilPulse==24);
        p.advance(23);assert(p.timerEvents[0]==0 && p.timerEvents[1]==0);
        p.advance(1);assert(p.timerEvents[0]==1 && p.timerEvents[1]==1);
        assert(p.slow64UntilPulse==28);
        p.advance(27);assert(p.timerEvents[0]==1);
        p.advance(1);assert(p.timerEvents[0]==2 && p.timerEvents[1]==2);
    }
    // The alternate 15.7kHz clock has a different oscillator phase. A
    // switch of AUDCTL does not restart it; the first IRQ is +83 clocks.
    {
        Pokey p;p.reset();p.write(8,1);p.write(14,1);p.write(15,3);
        p.advance(82);assert(p.timerEvents[0]==0);
        p.advance(1);assert(p.timerEvents[0]==1 && p.slow15UntilPulse==114);
        p.advance(113);assert(p.timerEvents[0]==1);
        p.advance(1);assert(p.timerEvents[0]==2);
    }
    // STIMER is delivered 4 clocks after the CPU write but NEVER restarts
    // either slow oscillator. The next event lands on the shared phase.
    {
        Pokey p;p.reset();p.write(14,1);p.write(15,3);
        p.advance(10);p.write(9,0);
        p.advance(13);assert(p.timerEvents[0]==0 && p.stimerDelay==0);
        p.advance(1);assert(p.timerEvents[0]==1);
        p.advance(7);p.write(9,0); // t31; reset at t35, next pulse at t52
        p.advance(20);assert(p.timerEvents[0]==1);
        p.advance(1);assert(p.timerEvents[0]==2);
    }
    // Both slow clocks advance even while the currently selected channel
    // runs from the 1.79MHz fast clock. AUDCTL switching must not rephase.
    {
        Pokey p;p.reset();p.write(8,0x40);p.write(0,0);p.write(14,1);p.write(15,3);
        p.advance(30); // +24 has passed, 15kHz +83 has not
        assert(p.slow64UntilPulse==22 && p.slow15UntilPulse==53);
        p.write(8,1);p.write(9,0);
        p.advance(52);assert(p.timerEvents[0]>=1);
        const auto before=p.timerEvents[0];
        p.advance(1);assert(p.timerEvents[0]==before+1);
    }
    // Bulk versus single clock stepping remains bit-exact including audio,
    // IRQ, shared phases, STIMER and linked 16-bit divider paths.
    {
        Pokey a,b;
        for (auto* p:{&a,&b}) {
            p->reset();p->write(15,3);p->write(8,0x18);
            p->write(0,3);p->write(1,0xaf);p->write(2,1);p->write(3,0x8f);
            p->write(4,2);p->write(5,0x4f);p->write(6,5);p->write(7,0xaf);
            p->write(14,7);p->write(9,0);
        }
        a.advance(137);
        for (unsigned i=0;i<137;++i)b.advance(1);
        a.write(8,0x19);b.write(8,0x19);a.write(9,0);b.write(9,0);
        a.advance(20000);
        for (unsigned i=0;i<20000;++i)b.advance(1);
        assert(a.timerRemaining==b.timerRemaining);
        assert(a.timerEvents==b.timerEvents);
        assert(a.irqStatus==b.irqStatus);
        assert(a.slow64UntilPulse==b.slow64UntilPulse);
        assert(a.slow15UntilPulse==b.slow15UntilPulse);
        assert(pcm(a)==pcm(b));
    }
    // Re-entering oscillator init freezes and resets both phases.
    {
        Pokey p;p.reset();p.write(15,3);p.advance(12);
        p.write(15,0);p.advance(200);
        assert(p.slow64UntilPulse==0 && p.slow15UntilPulse==0);
        p.write(15,3);assert(p.slow64UntilPulse==24 && p.slow15UntilPulse==83);
    }
    std::cout<<"PASS: CP19 shared 64/15 kHz POKEY phases, STIMER alignment, clock switching and PCM chunk invariance\n";
}

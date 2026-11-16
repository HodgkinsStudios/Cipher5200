#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
using cipher5200::Pokey;
static std::vector<int16_t> pcm(Pokey& p) {
    std::vector<int16_t> out(8192);
    out.resize(p.drainAudio(out.data(),out.size()));
    return out;
}
int main() {
    // Altirra Hardware Reference: STIMER does not reset counters on the
    // writing clock; it reaches them four master clocks later. The first
    // 1.79MHz AUDF1=0 underflow therefore occurs at write+8 clocks.
    {
        Pokey p;p.reset();p.write(15,3);p.write(8,0x40);p.write(0,0);
        p.write(14,1);p.write(9,0);
        assert(p.stimerDelay==4 && p.timerEvents[0]==0);
        p.advance(3);assert(p.stimerDelay==1 && p.timerEvents[0]==0);
        p.advance(1);assert(p.stimerDelay==0 && p.timerEvents[0]==0);
        assert(p.timerRemaining[0]==4 && (p.irqStatus&1u));
        p.advance(3);assert(p.timerEvents[0]==0);
        p.advance(1);assert(p.timerEvents[0]==1 && !(p.irqStatus&1u));
    }
    // A second STIMER restarts the four-cycle pipeline without prematurely
    // stopping a previous timer, then reloads on the new strobe edge.
    {
        Pokey p;p.reset();p.write(15,3);p.write(8,0x40);p.write(0,3);
        p.write(9,0);p.advance(2);p.write(9,0);
        p.advance(3);assert(p.stimerDelay==1);
        const auto before=p.timerEvents[0];
        p.advance(1);assert(p.timerEvents[0]==before && p.timerRemaining[0]==7);
        p.advance(7);assert(p.timerEvents[0]==before+1);
    }
    // STIMER strobe, 16-bit link and audio edges must be bit-exact under
    // different chunk sizes, even with a strobe during an active countdown.
    {
        Pokey a,b;
        for (auto* p : {&a,&b}) {
            p->reset();p->write(15,3);p->write(8,0x78);
            p->write(0,3);p->write(1,0xaf);p->write(2,2);p->write(3,0x8e);
            p->write(4,7);p->write(5,0x8f);p->write(6,0);p->write(7,0xaf);
            p->write(14,7);p->write(9,0);
        }
        a.advance(1223);
        for(unsigned i=0;i<1223;++i)b.advance(1);
        a.write(9,0);b.write(9,0);
        a.advance(40000);
        for(unsigned i=0;i<40000;++i)b.advance(1);
        assert(a.timerEvents==b.timerEvents);
        assert(a.timerRemaining==b.timerRemaining);
        assert(a.irqStatus==b.irqStatus);
        assert(a.polyPhases==b.polyPhases);
        assert(a.stimerDelay==b.stimerDelay);
        assert(pcm(a)==pcm(b));
    }
    // Oscillator reset cancels a pending STIMER pipeline; restarting does
    // not fire an interrupt before a new full timer period.
    {
        Pokey p;p.reset();p.write(15,3);p.write(8,0x40);p.write(0,0);
        p.write(9,0);p.advance(2);p.write(15,0);
        assert(p.stimerDelay==0 && !p.timersStarted);
        p.advance(100);assert(p.timerEvents[0]==0);
        p.write(15,3);p.advance(3);assert(p.timerEvents[0]==0);
        p.advance(1);assert(p.timerEvents[0]==1);
    }
    std::cout<<"PASS: CP18 delayed STIMER pipeline, repeated strobes, linked-timer/PCM chunk invariance, SKCTL reset\n";
}

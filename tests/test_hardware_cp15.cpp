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
    std::vector<int16_t> samples(8192);
    samples.resize(p.drainAudio(samples.data(),samples.size()));
    return samples;
}
int main() {
    // The four independent maximal-length polynomial generators repeat at
    // 15, 31, 511, 131071 clocks and remain nonzero throughout the cycle.
    {
        Pokey p; p.reset(); p.write(0x0f,3);
        p.advance(15);assert(p.poly4==0 && p.poly5!=0);
        p.advance(16);assert(p.poly5==0);
        p.advance(480);assert(p.poly9==511);
        p.advance(131071-511);
        assert(p.poly17==131071 && p.poly9!=0 && p.poly4!=0);
        assert(p.polyPhases[3]==0);
        p.write(0x0f,0);p.advance(100);
        assert(p.poly4==0 && p.poly5==0 && p.poly9==511 && p.poly17==131071);
    }
    // Efficient event batching must match one-clock stepping exactly for
    // audio, IRQs and all polynomial states, including 16-bit joins.
    {
        Pokey bulk,scalar;
        for (auto* p:{&bulk,&scalar}) {
            p->reset();p->write(0x0f,3);p->write(8,0xf9);
            p->write(0,5);p->write(1,0xaf);
            p->write(2,3);p->write(3,0x4c);
            p->write(4,7);p->write(5,0x8e);
            p->write(6,1);p->write(7,0x6f);
            p->write(0x0e,7);p->write(9,0);
        }
        bulk.advance(80000);
        for (unsigned i=0;i<80000;++i) scalar.advance(1);
        assert(bulk.timerEvents==scalar.timerEvents);
        assert(bulk.irqStatus==scalar.irqStatus);
        assert(bulk.masterCycles==scalar.masterCycles);
        assert(bulk.poly4==scalar.poly4 && bulk.poly5==scalar.poly5);
        assert(bulk.poly9==scalar.poly9 && bulk.poly17==scalar.poly17);
        assert(pcm(bulk)==pcm(scalar));
    }
    // SEROUT: holding->shift, ready IRQ, ten framed bits, completion IRQ;
    // a second byte may be buffered while the first is still transmitting.
    {
        Pokey p;p.reset();p.write(0x0f,0x23);p.write(6,0);
        p.write(0x0e,0x38);p.write(0x0d,0xa5);
        assert(p.serialHoldingFull && !p.serialTransmitting);
        p.advance(1);
        assert(!p.serialHoldingFull && p.serialTransmitting);
        assert(!p.serialOutLevel && p.serialFrameIndex==0);
        assert((p.irqStatus&0x10)==0 && (p.irqStatus&0x08)!=0);
        p.write(0x0d,0x3c);
        p.advance(279);
        assert(p.serialFramesCompleted==1 && !p.serialTransmitting);
        assert(p.serialOutLevel && (p.irqStatus&0x08)==0);
        assert(p.serialHoldingFull);
        p.write(0x0e,0x20); // old serial IRQ sources acknowledged/disabled
        assert((p.irqStatus&0x18)==0x10); // SEROC survives IRQEN mask
        p.advance(280);
        assert(p.serialFramesCompleted==2 && !p.serialHoldingFull);
        p.receiveSerialByte(0x56);
        assert(p.serialInput==0x56 && (p.irqStatus&0x20)==0);
        p.receiveSerialByte(0x78,false);
        assert(p.serialInput==0x78 && (p.skStatus&0xa0)==0);
        p.write(0x0a,0); // SKREST clears error latches
        assert((p.skStatus&0xe0)==0xe0);
    }
    // SEROC is sticky even with IRQEN disabled; IRQEN can expose it later.
    // SEROR, unlike SEROC, does not latch while masked.
    {
        Pokey p;p.reset();p.write(0x0f,0x23);p.write(6,0);
        p.write(0x0d,0x12);p.advance(300);
        assert(p.serialFramesCompleted==1 && (p.irqStatus&0x18)==0x10);
        assert(!p.irqActive());
        p.write(0x0e,0x08);
        assert(p.irqActive() && (p.irqStatus&0x08)==0);
        p.write(0x0e,0);
        assert(!p.irqActive() && (p.irqStatus&0x08)==0);
        p.write(0x0d,0x34);
        assert((p.irqStatus&0x08)==0x08); // new transmission clears SEROC
        p.write(0x0e,0x18);p.advance(300);
        assert(p.irqActive() && (p.irqStatus&0x18)==0);
    }
    // SKCTL OCLK=0 leaves the serial holding register unshifted; OCLK=3
    // selects channel 2 instead of the channel 4 serial bit clock.
    {
        Pokey p;p.reset();p.write(0x0f,3);p.write(2,0);
        p.write(0x0d,0x5a);p.advance(1000);
        assert(p.serialFramesCompleted==0 && p.serialHoldingFull);
        p.write(0x0f,0x63);p.advance(280);
        assert(p.serialFramesCompleted==1 && !p.serialHoldingFull);
    }
    // Fast timer IRQ1 must be the same after a single bulk advance as after
    // unaligned chunks; changing AUDF should affect the *next* reload only.
    {
        Pokey a,b;
        for(auto* p:{&a,&b}) {p->reset();p->write(0x0f,3);p->write(8,0x40);
            p->write(0,11);p->write(0x0e,1);p->write(9,0);}
        a.advance(11);b.advance(5);b.advance(6);
        for(auto* p:{&a,&b}) p->write(0,1);
        a.advance(1000);for(int i=0;i<1000;++i)b.advance(1);
        assert(a.timerEvents==b.timerEvents && a.timerRemaining==b.timerRemaining);
        assert(a.irqStatus==b.irqStatus && pcm(a)==pcm(b));
    }
    std::cout<<"PASS: CP15 POKEY LFSR cycles, event scheduler, PCM, timer IRQ, serial TX/RX/IRQ\n";
}

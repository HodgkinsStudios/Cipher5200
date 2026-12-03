#include "Cipher5200/Core.hpp"
#include <algorithm>
#include <limits>
#include <vector>
namespace cipher5200 {
void Pokey::reset() noexcept {
    registers.fill(0);
    irqStatus=0xff; irqEnable=0;
    keyCode=0xff; skStatus=0xff; keypadPins.fill(false);
    keyboardCounter=keyboardCompare=keyboardState=0; topTrigger=controlLatch=false;
    randomState=0x1ffff;
    poly4=0; poly5=0; poly9=0x1ff; poly17=0x1ffff;
    polyPhases.fill(0);
    serialHoldingFull=false;serialTransmitting=false;serialOutLevel=true;
    serialHolding=0;serialFrameIndex=0;serialFrame=0;serialCountdown=0;
    serialFramesCompleted=0;serialInput=0xff;
    timerRemaining.fill(0); timerEvents.fill(0); timersStarted=false; stimerDelay=0;
    slow64UntilPulse=0; slow15UntilPulse=0;
    soundOutput.fill(1); filterSample.fill(0);
    masterCycles=0; sampleClock=0; currentMix=0; sampleIntegral=0; integratedTicks=0; audioQueue.clear();
    potValues.fill(0); potTargets.fill(228); allPot=0xff;
    potScanlines=0; potCycles=0; potScanning=false;
}
void Pokey::startPotScan(const std::array<bool,21>& buttons, bool enabled) noexcept {
    potTargets.fill(228); // unconnected controller pots
    if (enabled) {
        // 5200 controller 0: POT0 = horizontal, POT1 = vertical.
        // Max reading means right/down, min means left/up.
        potTargets[0] = buttons[2] ? 1 : buttons[3] ? 228 : 112;
        potTargets[1] = buttons[0] ? 1 : buttons[1] ? 228 : 112;
    }
    startPotScanTargets(potTargets);
}
void Pokey::startPotScanTargets(const std::array<uint8_t,8>& targets) noexcept {
    potTargets=targets;
    potValues.fill(0);
    allPot=0xff;
    potScanlines=0;
    potCycles=0;
    potScanning=true;
}
void Pokey::observeKeypad(const std::array<bool,21>& buttons) noexcept {
    keypadPins=buttons;
}
void Pokey::keyboardScanTick() noexcept {
    constexpr int codes[21]={-1,-1,-1,-1,-1,-1,12,8,4,2,15,14,13,11,10,9,7,6,5,3,1};
    const auto counter=keyboardCounter;
    keyboardCounter=(counter+1)&63;
    const bool top=keypadPins[5];
    if (counter==0) controlLatch=top;
    if (counter==0x10) skStatus=static_cast<uint8_t>(top?skStatus&~8u:skStatus|8u);
    if (counter==0x30) {
        if (top && !topTrigger && (irqEnable&0x80)) irqStatus&=~0x80u;
        topTrigger=top;
    }
    bool down=false;
    for (unsigned i=6;i<keypadPins.size();++i)
        if (keypadPins[i] && ((counter>>1)&15)==codes[i]) { down=true; break; }
    // K0 and K5 are not connected on the 5200 keypad. Each key is
    // therefore visible as four codes, and the normal keyboard debounce
    // logic must be disabled to recognize the adjacent code pairs.
    const bool match=!(registers[15]&1u) || counter==keyboardCompare;
    switch (keyboardState) {
    case 0:
        if (down) { keyboardCompare=counter; keyboardState=1; }
        break;
    case 1:
        if (match) {
            if (down) {
                keyboardState=3; skStatus&=~4u;
                keyCode=static_cast<uint8_t>(counter | (controlLatch?0x80:0) | ((skStatus&8)?0:0x40));
                if (irqEnable&0x40) {
                    if (!(irqStatus&0x40)) skStatus&=~0x40u;
                    irqStatus&=~0x40u;
                }
            } else keyboardState=0;
        } else if (down) keyboardState=0;
        break;
    case 3:
        if (match && !down) keyboardState=2;
        break;
    case 2:
        if (match && !down) { keyboardState=0; skStatus|=4u; }
        break;
    }
}
// POKEY counters have a +4 fast-clock divider offset, with an additional
// three cycles through a 16-bit chained counter. For slower clocks, the
// base clock divides by 28 or 114 master cycles (NTSC).
uint32_t Pokey::period(unsigned ch) const noexcept {
    const uint8_t ctl=registers[8];
    const uint32_t base=(ctl&1)?114u:28u;
    const bool fast=(ch<2)?(ctl&0x40)!=0:(ctl&0x20)!=0;
    if (ch==1 && (ctl&0x10)) {
        const uint32_t n=(uint32_t(registers[2])<<8)|registers[0];
        return fast ? n+7u : (n+1u)*base;
    }
    if (ch==3 && (ctl&0x08)) {
        const uint32_t n=(uint32_t(registers[6])<<8)|registers[4];
        return fast ? n+7u : (n+1u)*base;
    }
    // Only channels 1 and 3 select the 1.79MHz clock on their own;
    // the upper channels use the combined clock in 16-bit join mode.
    const bool fastSolo=(ch==0 && (ctl&0x40))||(ch==2 && (ctl&0x20));
    return fastSolo ? uint32_t(registers[ch*2])+4u
                    : (uint32_t(registers[ch*2])+1u)*base;
}
bool Pokey::usesSlowClock(unsigned channel,uint8_t ctl) const noexcept {
    // Upper channel inherits its low partner's 1.79MHz clock only in
    // 16-bit join mode. All remaining channels use the common slow divider.
    if (channel==0) return (ctl&0x40)==0;
    if (channel==2) return (ctl&0x20)==0;
    if (channel==1 && (ctl&0x10) && (ctl&0x40)) return false;
    if (channel==3 && (ctl&0x08) && (ctl&0x20)) return false;
    return true;
}
uint32_t Pokey::alignedTimerPeriod(unsigned channel) const noexcept {
    const uint8_t ctl=registers[8];
    const uint32_t fullPeriod=period(channel);
    if (!usesSlowClock(channel,ctl)) return fullPeriod;
    const uint32_t divisor=(ctl&1) ? 114u : 28u;
    const uint32_t until=(ctl&1) ? slow15UntilPulse : slow64UntilPulse;
    // An STIMER reload is delivered after four machine clocks, but the
    // oscillator itself is not restarted. Timer output must be aligned to
    // the next common oscillator pulse, plus whole slow-clock intervals.
    return (fullPeriod/divisor-1u)*divisor + until;
}
static uint32_t advanceDivider(uint32_t remaining,uint32_t period,uint32_t cycles) noexcept {
    if (cycles<remaining) return remaining-cycles;
    const uint32_t after=(cycles-remaining)%period;
    return after ? period-after : period;
}
uint32_t Pokey::shiftPoly(uint32_t state,unsigned width,unsigned tap) noexcept {
    // Maximal length LFSRs. Their exact initial phase is not yet calibrated
    // against die-level POKEY traces, but all use independent counter state.
    const uint32_t incoming=(state^(state>>tap))&1u;
    return (state>>1)|(incoming<<(width-1));
}

void Pokey::advancePolynomials(uint32_t cycles) noexcept {
    // POKEY's counters all clock at 1.79 MHz, regardless of AUDCTL.
    // Precompute complete POKEY LFSR sequences (4/5 XNOR, 9 XOR, and
    // 17-bit coupled shift paths) so the sound/RANDOM register follow the
    // reference polynomial *transitions* without per-cycle overhead.
    // Absolute power-up oscillator phase remains unspecified.
    static const auto sequences=[] {
        std::array<std::vector<uint32_t>,4> result;
        constexpr unsigned width[4]={4,5,9,17};
        constexpr unsigned count[4]={15,31,511,131071};
        for (unsigned i=0;i<4;++i) {
            auto& states=result[i];
            states.resize(count[i]);
            const uint32_t mask=(1u<<width[i])-1u;
            uint32_t state=i<2 ? 0u : mask;
            for (unsigned j=0;j<count[i];++j) {
                states[j]=state;
                if (i<2) {
                    const uint32_t feedback=(~((state>>2)^(state>>(width[i]-1)))&1u);
                    state=((state<<1)|feedback)&mask;
                } else if (i==2) {
                    const uint32_t feedback=((state>>0)^(state>>5))&1u;
                    state=(state>>1)|(feedback<<8);
                } else {
                    // The 17-bit generator is two coupled shift paths,
                    // including the injection into bit 7 of the low byte.
                    const uint32_t feedback=((state>>8)^(state>>13))&1u;
                    const uint32_t oldBit0=state&1u;
                    state=((state>>1)&0xff7fu)|(feedback<<7)|(oldBit0<<16);
                }
            }
        }
        return result;
    }();
    for (unsigned i=0;i<4;++i)
        polyPhases[i]=(polyPhases[i]+cycles)%sequences[i].size();
    poly4=sequences[0][polyPhases[0]];
    poly5=sequences[1][polyPhases[1]];
    poly9=sequences[2][polyPhases[2]];
    poly17=sequences[3][polyPhases[3]];
    randomState=poly17;
}
void Pokey::startSerialFrame() noexcept {
    if (serialTransmitting || !serialHoldingFull || !(registers[15]&3)
        || !(registers[15]&0x60)) return;
    serialTransmitting=true;
    serialFrame=static_cast<uint16_t>((1u<<9)|(uint16_t(serialHolding)<<1));
    serialFrameIndex=0;
    serialOutLevel=false; // start bit
    serialHoldingFull=false; // holding register available for another byte
    serialCountdown=std::max<uint32_t>(1,period((registers[15]&0x60)==0x60?1u:3u));
    if (irqEnable&0x10u) irqStatus=static_cast<uint8_t>(irqStatus&~0x10u);
}
void Pokey::serialBitEvent() noexcept {
    if (!serialTransmitting) return;
    ++serialFrameIndex;
    if (serialFrameIndex>=10) {
        serialTransmitting=false;
        serialOutLevel=true;
        ++serialFramesCompleted;
        // SEROC is a completion latch even if its interrupt is masked.
        // Enabling its IRQ later must expose an already-finished frame.
        irqStatus=static_cast<uint8_t>(irqStatus&~0x08u);
        serialCountdown=0;
    } else {
        serialOutLevel=(serialFrame&(1u<<serialFrameIndex))!=0;
        serialCountdown=std::max<uint32_t>(1,period((registers[15]&0x60)==0x60?1u:3u));
    }
}
void Pokey::receiveSerialByte(uint8_t value,bool validStopBit) noexcept {
    // An external SIO adapter can eventually feed this path. The 5200
    // expansion port is currently not connected to any frontend peripheral.
    if (!(registers[15]&3)) return;
    if (!(irqStatus&0x20u)) skStatus=static_cast<uint8_t>(skStatus&~0x20u);
    serialInput=value;
    if (!validStopBit) skStatus=static_cast<uint8_t>(skStatus&~0x80u);
    if (irqEnable&0x20u) irqStatus=static_cast<uint8_t>(irqStatus&~0x20u);
}

void Pokey::timerPulse(unsigned channel) noexcept {
    ++timerEvents[channel];
    constexpr uint8_t irqBits[4]={0x01,0x02,0x00,0x04};
    const uint8_t bit=irqBits[channel];
    // In hardware an event is only latched when the source is enabled.
    if (bit && (irqEnable & bit)) irqStatus=static_cast<uint8_t>(irqStatus & ~bit);
    const uint8_t ctrl=registers[1+2*channel];
    // Distortion: poly5 is a conditional clock when AUDC bit 7 is clear.
    if ((ctrl&0x80) || (poly5&1u)) {
        if (ctrl&0x20) soundOutput[channel]^=1u; // pure tone
        else if (ctrl&0x40) soundOutput[channel]=static_cast<uint8_t>(poly4&1u);
        else soundOutput[channel]=static_cast<uint8_t>(((registers[8]&0x80)?poly9:poly17)&1u);
    }
    // Filter 1 is clocked by channel 3; filter 2 by channel 4.
    if (channel==2 && (registers[8]&0x04)) filterSample[0]=soundOutput[0];
    if (channel==3 && (registers[8]&0x02)) filterSample[1]=soundOutput[1];
    currentMix=instantaneousSample();
}
int16_t Pokey::instantaneousSample() const noexcept {
    int mix=0;
    for (unsigned ch=0;ch<4;++ch) {
        if (!(outputMask & (1u<<ch))) continue;
        const uint8_t c=registers[1+2*ch];
        const int vol=c&15;
        if (!vol) continue;
        const bool high=(c&0x10)!=0 ||
            ((soundOutput[ch]^((ch<2 && (registers[8]&(ch==0?4:2)))?filterSample[ch]:0))!=0);
        // Each unipolar channel contributes positive/negative PCM around
        // zero. This is not the nonlinear analog POKEY mixing curve.
        mix+=high?vol:-vol;
    }
    return static_cast<int16_t>(mix*380);
}
void Pokey::queueSample() noexcept {
    if (audioQueue.size()>=8192) audioQueue.pop_front();
    // Arithmetic mean over all audio clock ticks since the previous sample.
    // The amplitude of static DAC signals is unchanged while transitions
    // within a PCM output interval no longer vanish into aliasing artifacts.
    const auto value=integratedTicks ? sampleIntegral / integratedTicks : 0;
    audioQueue.push_back(static_cast<int16_t>(std::clamp<int64_t>(value,-32768,32767)));
    sampleIntegral=0;integratedTicks=0;
}
void Pokey::write(uint8_t reg,uint8_t value) noexcept {
    reg&=0x0f;
    const uint8_t previous=registers[reg];
    registers[reg]=value;
    if (reg==9) { // STIMER: hardware reloads counters four clocks later.
        // Existing timer events can continue during the strobe pipeline;
        // a second STIMER restarts the pending strobe without an early reload.
        if (registers[15]&3u) {
            timersStarted=true;
            stimerDelay=4;
        }
    } else if (reg==8) { // AUDCTL changes divisor selection; keep phase bounded
        if (timersStarted) {
            for (unsigned i=0;i<4;++i) {
                // A different base clock may already be partway through its
                // polynomial cycle; do not restart the shared oscillator.
                const bool changed=usesSlowClock(i,previous)!=usesSlowClock(i,value)
                    || (usesSlowClock(i,value) && ((previous^value)&1u));
                if (changed) timerRemaining[i]=alignedTimerPeriod(i);
                else timerRemaining[i]=std::min(timerRemaining[i],period(i));
            }
        }
    } else if (reg==0x0d) { // SEROUT holding register
        if (serialHoldingFull) skStatus=static_cast<uint8_t>(skStatus&~0x20u);
        serialHolding=value;
        serialHoldingFull=true;
        // New serial transfer clears the old transmit-completion flag.
        irqStatus=static_cast<uint8_t>(irqStatus|0x18u);
    } else if (reg==0x0e) { // Disabling a source resets only its pending IRQ
        irqEnable=value;
        // Most disabled IRQ sources acknowledge pending events. SEROC is
        // the exception: transmitter complete remains latched while masked.
        irqStatus=static_cast<uint8_t>(irqStatus | (static_cast<uint8_t>(~value)&0xf7u));
    } else if (reg==0x0a) {
        skStatus=static_cast<uint8_t>(skStatus|0xe0u);
    } else if (reg==0x0f) {
        if (!(value&2u)) { keyboardCounter=keyboardState=0; skStatus|=4u; }
        if ((value&3u)==0) {
            // SKCTL oscillator initialization; all countdowns are halted.
            timersStarted=false;
            stimerDelay=0;
            slow64UntilPulse=0;
            slow15UntilPulse=0;
            timerRemaining.fill(0);
            poly4=0;poly5=0;poly9=0x1ff;poly17=0x1ffff;
            polyPhases.fill(0);
            serialHoldingFull=false;serialTransmitting=false;
            serialCountdown=0;serialOutLevel=true;
        } else if ((previous&3u)==0) {
            // Exiting initialization starts the channel counters even if
            // software did not issue a new STIMER strobe (e.g. BIOS handoff).
            timersStarted=true;
            // In the hardware the two slow clocks begin at different phases
            // after oscillator initialization. STIMER does not restart them.
            slow64UntilPulse=24;
            slow15UntilPulse=83;
            for (unsigned i=0;i<4;++i) timerRemaining[i]=alignedTimerPeriod(i);
        }
    }
    // Register writes may change volume, filters or waveform latch.
    currentMix=instantaneousSample();
}
void Pokey::potTick(uint32_t elapsed) noexcept {
    if (!potScanning) return;
    potScanlines=static_cast<uint16_t>(std::min<uint32_t>(228u,uint32_t(potScanlines)+elapsed));
    for (unsigned i=0;i<8;++i) {
        if (!(allPot&(1u<<i))) continue;
        if (potScanlines>=potTargets[i]) {
            potValues[i]=potTargets[i];
            allPot=static_cast<uint8_t>(allPot&~(1u<<i));
        } else potValues[i]=static_cast<uint8_t>(potScanlines);
    }
    if (potScanlines>=228u) potScanning=false;
}
void Pokey::advance(uint32_t cycles) noexcept {
    // Event-driven 1.789773 MHz scheduler. Audio integration must account
    // for the last tick of a timer edge with the *new* waveform state. This
    // preserves the old per-clock scheduler exactly for a fixed register
    // trace while avoiding per-cycle work in the inactive intervals.
    constexpr uint64_t ClockHz=1789773;
    while (cycles) {
        if (!serialTransmitting && serialHoldingFull) startSerialFrame();
        const uint32_t sampleDistance=static_cast<uint32_t>(
            (ClockHz-sampleClock+SampleRate-1)/SampleRate);
        uint32_t step=std::min(cycles,std::max<uint32_t>(1,sampleDistance));
        const bool clocksActive=(registers[15]&3u)!=0;
        if (timersStarted && clocksActive) {
            if (stimerDelay) step=std::min<uint32_t>(step,stimerDelay);
            for (unsigned ch=0;ch<4;++ch) {
                if (timerRemaining[ch]) step=std::min(step,timerRemaining[ch]);
            }
        }
        const bool keyboardEnabled=(registers[15]&2u)!=0;
        const bool fastPot=(registers[15]&4u)!=0;
        const bool slowPot=potScanning && !fastPot && clocksActive;
        if (keyboardEnabled || slowPot) step=std::min(step,slow15UntilPulse);
        if (serialTransmitting) step=std::min(step,serialCountdown);
        if (keyboardEnabled && step==slow15UntilPulse) keyboardScanTick();
        if (fastPot) potTick(step);
        else if (slowPot && step==slow15UntilPulse) potTick(1);
        if (clocksActive) advancePolynomials(step);
        masterCycles+=step;
        cycles-=step;
        if (clocksActive) {
            slow64UntilPulse=advanceDivider(slow64UntilPulse,28,step);
            slow15UntilPulse=advanceDivider(slow15UntilPulse,114,step);
        }
        bool timerEdge[4]={false,false,false,false};
        bool anyEdge=false;
        if (timersStarted && clocksActive) {
            for (unsigned ch=0;ch<4;++ch) {
                auto& remaining=timerRemaining[ch];
                if (remaining && !(remaining-=step)) {
                    timerEdge[ch]=true;
                    anyEdge=true;
                }
            }
        }
        // A STIMER write reaches the counters at the end of its four-clock
        // pipeline. Reload wins over any divider edge on that same tick.
        const int16_t preEdgeMix=currentMix;
        bool stimerEdge=false;
        if (clocksActive && stimerDelay) {
            stimerDelay=static_cast<uint8_t>(stimerDelay-step);
            if (!stimerDelay) {
                stimerEdge=true;
                for (unsigned ch=0;ch<4;++ch) {
                    timerRemaining[ch]=alignedTimerPeriod(ch);
                    timerEdge[ch]=false;
                }
                anyEdge=false;
                soundOutput.fill(1);
                filterSample.fill(0);
                currentMix=instantaneousSample();
            }
        }
        // Normal ticks get the old waveform; the edge tick gets the new
        // waveform after all simultaneous timer and STIMER events.
        const bool waveformEdge=anyEdge || stimerEdge;
        sampleIntegral+=int64_t(preEdgeMix)*(step-(waveformEdge?1u:0u));
        if (anyEdge) {
            for (unsigned ch=0;ch<4;++ch) {
                if (timerEdge[ch]) {
                    timerPulse(ch);
                    timerRemaining[ch]=period(ch);
                }
            }
        }
        if (waveformEdge) sampleIntegral+=currentMix;
        integratedTicks+=step;
        if (serialTransmitting) {
            serialCountdown-=step;
            if (!serialCountdown) serialBitEvent();
        }
        sampleClock+=uint64_t(step)*SampleRate;
        if (sampleClock>=ClockHz) {
            sampleClock-=ClockHz;
            queueSample();
        }
    }
}
size_t Pokey::drainAudio(int16_t* output,size_t capacity) noexcept {
    if (!output || !capacity) return 0;
    const size_t count=std::min(capacity,audioQueue.size());
    for (size_t i=0;i<count;++i) { output[i]=audioQueue.front(); audioQueue.pop_front(); }
    return count;
}
} // namespace cipher5200

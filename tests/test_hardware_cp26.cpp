#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
static uint32_t step(Bus& b) {
    auto before=b.pokey.masterCycles;auto cpuBefore=b.cpu.cycles;
    b.beginCpuTiming();const auto executed=b.cpu.step(b);const auto elapsed=b.finishCpuTiming(executed);
    assert(executed>0&&elapsed>=executed&&b.pokey.masterCycles-before==elapsed&&b.cpu.cycles-cpuBefore==elapsed);
    return elapsed;
}
int main() {
    Bus b;b.reset();
    // POKEY SKCTL changes oscillator state on the actual write cycle, not
    // at the beginning of the STA. No polynomial time has elapsed at return.
    b.write(0,0xa9);b.write(1,3);b.write(2,0x8d);b.write(3,0x0f);b.write(4,0xe8);b.write(5,0xea);
    assert(step(b)==2&&b.pokey.masterCycles==2);
    const auto write=step(b);assert(write>=4&&b.pokey.registers[15]==3&&b.pokey.polyPhases[3]==0);
    auto elapsed=step(b);assert(b.pokey.polyPhases[3]==elapsed);
    // STIMER's pipeline begins after the final RMW write, not before all
    // six CPU clocks. The next CPU reads advance the pipeline.
    b.write(6,0xee);b.write(7,0x09);b.write(8,0xe8);b.write(9,0xea);b.write(10,0xea);
    step(b);assert(b.pokey.stimerDelay==4);
    elapsed=step(b);assert(b.pokey.stimerDelay==(elapsed<4?4-elapsed:0));
    step(b);assert(b.pokey.stimerDelay==0);
    // POTGO with fast scan mode begins at count 0 on the write cycle.
    b.write(0xe80f,7);b.write(0xc01f,4);b.write(11,0x8d);b.write(12,0x0b);b.write(13,0xe8);b.write(14,0xea);
    step(b);assert(b.read(0xe800)==0&&b.pokey.allPot==0xff);
    elapsed=step(b);assert(b.read(0xe800)==elapsed);
    // WSYNC halts subsequent read slots until horizontal blank. CPU,
    // ANTIC, and POKEY have equal elapsed wall time through the stall.
    b.write(15,0x8d);b.write(16,0x0a);b.write(17,0xd4);b.write(18,0xea);
    step(b);assert(b.antic.remainder==105 && b.antic.scanline==0 && !b.antic.wsyncRequested);
    assert(b.pokey.masterCycles==105&&b.cpu.cycles==105);
    step(b);assert(b.antic.remainder>105 || b.antic.scanline==1);
    // Late WSYNC write crosses to next line's release point.
    b.reset();b.write(0,0x8d);b.write(1,0x0a);b.write(2,0xd4);
    b.antic.advance(106,b);b.pokey.advance(106);b.cpu.cycles=106;
    step(b);assert(b.antic.scanline==1&&b.antic.remainder==105&&b.pokey.masterCycles==219);
    // CPU writes cannot be stretched by RDY. Select a reserved DMA slot
    // at the start of a read-only refresh region's trailing clock.
    b.reset();b.antic.advance(113,b);b.pokey.advance(113);
    b.beginCpuTiming();b.cpuWrite(0x10,0x77);const auto wall=b.finishCpuTiming(1);
    assert(wall==1&&b.antic.scanline==1&&b.antic.remainder==0&&b.read(0x10)==0x77);
    std::cout<<"PASS: CP26 per-access peripheral clock, RMW STIMER, POTGO, WSYNC, RDY write immunity\n";
}

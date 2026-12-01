#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
int main(){
    Pokey p;std::array<bool,21> pins{};pins[10]=true;
    p.reset();p.write(14,0xc0);p.observeKeypad(pins);p.advance(20000);
    assert(p.keyCode==0xff&&p.irqStatus==0xff&&(p.skStatus&4));
    p.write(15,2);p.advance(83+31*114-1);assert(p.keyCode==0xff);
    p.advance(1);assert(p.keyCode==31 && !(p.irqStatus&0x40) && !(p.skStatus&4));
    p.advance(114);assert(!(p.skStatus&4));p.advance(114);assert(p.skStatus&4);
    // The redundant scan pair recurs 32 ticks later. Uncleared IRQ overruns.
    p.advance(30*114);assert(p.keyCode==63 && !(p.skStatus&0x40));
    p.write(10,0);assert(p.skStatus&0x40);p.write(14,0);assert(p.irqStatus&0x40);
    p.advance(2*114);p.write(15,3);p.advance(256*114);assert(p.keyCode==63 && (p.skStatus&4));
    // Enabling debounce immediately after a detected key holds it until release.
    p.reset();p.observeKeypad(pins);p.write(15,2);p.advance(83+31*114);p.write(15,3);
    p.advance(256*114);assert(!(p.skStatus&4));pins[10]=false;p.observeKeypad(pins);
    p.advance(128*114);assert(p.skStatus&4);
    // Modifier and BREAK use separate scan positions. Disabling scan preserves
    // KBCODE and SHIFT state but releases the keypad status.
    p.reset();pins[5]=true;p.observeKeypad(pins);p.write(14,0x80);p.write(15,2);
    p.advance(83+16*114-1);assert(p.skStatus&8);p.advance(1);assert(!(p.skStatus&8));
    p.advance(32*114-1);assert(p.irqStatus&0x80);p.advance(1);assert(!(p.irqStatus&0x80));
    p.write(14,0);p.write(14,0x80);p.advance(64*114);assert(p.irqStatus&0x80);
    p.write(15,0);pins[5]=false;p.observeKeypad(pins);p.advance(10000);assert(!(p.skStatus&8));
    // Slow POTGO follows the shared oscillator (not time since POTGO).
    p.reset();std::array<uint8_t,8> targets{};targets.fill(228);targets[0]=2;
    p.startPotScanTargets(targets);p.advance(1000);assert(p.readPot(0)==0);
    p.write(15,2);p.advance(50);p.startPotScanTargets(targets);p.advance(32);assert(p.readPot(0)==0);
    p.advance(1);assert(p.readPot(0)==1);p.advance(114);assert(p.readPot(0)==2&&!(p.allPot&1));
    p.write(15,0);p.advance(500);assert(p.readPot(1)==2);
    p.write(15,4);p.advance(226);assert(p.readPot(1)==228&&p.allPot==0);
    // Clocked bus IRQ sees the keyboard IRQ without a further input event.
    Bus b;b.reset();b.write(0xe80f,2);b.write(0xe80e,0x40);b.setButton(10,true);
    for(unsigned i=0;i<4000&&!b.cpu.irqLevel;++i){b.beginCpuTiming();b.cpuRead(0);b.finishCpuTiming(1);}
    assert(b.cpu.irqLevel && b.read(0xe809)==31);
    std::cout<<"PASS: CP34 keyboard scanner, debounce, modifier timing, IRQ, POTGO shared clock\n";
}

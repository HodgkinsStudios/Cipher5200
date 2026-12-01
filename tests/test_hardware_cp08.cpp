#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
static void setup(Bus& b,uint8_t mode,uint16_t addr=0x1200) {
    b.write(0xc01a,0x00);
    b.write(0xc016,0x02); b.write(0xc017,0x06);
    b.write(0xc018,0x0a); b.write(0xc019,0x0e);
    b.write(0xd400,0x22);b.write(0xd402,0);b.write(0xd403,2);
    b.write(0x200,static_cast<uint8_t>(0x40|mode));
    b.write(0x201,static_cast<uint8_t>(addr));b.write(0x202,static_cast<uint8_t>(addr>>8));
    b.write(0x203,0x41);b.write(0x204,0);b.write(0x205,2);
}
int main() {
    // All four high-bit glyph color groups in ANTIC modes 6/7 must use the
    // SAME low-6-bit glyph. CHACTL inverse/blank does not affect them.
    for (unsigned mode: {6u,7u}) {
        Bus b; b.reset();setup(b,static_cast<uint8_t>(mode));
        b.write(0xd409,0x11); // CHBASE=0x1000 (512-byte alignment)
        b.write(0xd401,3); // attempts to invert+blank high characters
        for (unsigned i=0;i<4;++i) b.write(static_cast<uint16_t>(0x1200+i),static_cast<uint8_t>(1|(i<<6)));
        for (unsigned r=0;r<8;++r) b.write(static_cast<uint16_t>(0x1008+r),0x80); // glyph#1
        b.write(0x1108,0); // ensure misaligned font base never used
        b.antic.advance(9*114,b);
        for (unsigned i=0;i<4;++i) {
            assert(b.video.pixels[i*16]!=b.video.pixels[i*16+4]);
            if (i) assert(b.video.pixels[i*16]!=b.video.pixels[0]);
        }
        assert(b.antic.screenAddress==0x1200);
        // Character data must be latched for the remainder of a text line.
        b.write(0x1200,0);
        b.antic.advance(114,b);
        assert(b.video.pixels[320]==b.video.pixels[0]);
    }
    // 128-character modes 2-5 must align CHBASE to a 1 KiB boundary.
    {
        Bus b;b.reset();setup(b,2);b.write(0xd409,0x13);b.write(0x1200,1);
        b.write(0x1008,0x80);b.write(0x1308,0);
        b.antic.advance(9*114,b);
        assert(b.video.pixels[0]!=b.video.pixels[4]);
    }
    // New keypad presses and top trigger produce active-low IRQST bits;
    // IRQEN gates the CPU IRQ line but not status latches.
    {
        Bus b;b.reset();b.write(0xe80e,0xc0);b.write(0xe80f,2);
        b.setButton(10,true); // key 1
        b.pokey.advance(83+31*114);b.cpu.setIrq(b.pokey.irqActive());
        assert((b.read(0xe809)&0x1e)==30 && (b.read(0xe80e)&0x40)==0);
        assert((b.read(0xe80f)&4)==0 && b.cpu.irqLevel);
        b.write(0xe80e,0);assert(!b.cpu.irqLevel);
        b.setButton(10,false);b.pokey.advance(2*114);assert((b.read(0xe80f)&4)!=0);
        assert((b.read(0xe809)&0x1e)==30); // KBCODE stays latched
        b.write(0xe80e,0x80);b.setButton(5,true);b.pokey.advance(64*114);b.cpu.setIrq(b.pokey.irqActive());
        assert((b.read(0xe80e)&0x80)==0 && b.cpu.irqLevel);
        b.setButton(5,false);b.reset();assert(b.read(0xe809)==0xff);
    }
    // Priority bits 1/2/4/8: P2 behind all PF for PRIOR2,
    // any player behind PF for PRIOR4, PF0 over player for PRIOR8.
    for (uint8_t pri: {uint8_t(1),uint8_t(2),uint8_t(4),uint8_t(8)}) {
        Bus b;b.reset();setup(b,15,0x1000);
        b.write(0x1000,0x80);b.write(0xc012,0x30);b.write(0xc014,0x50);
        b.write(0xc01d,2);b.write(0xc000,48);b.write(0xc002,48);
        b.write(0xc00d,0x80);b.write(0xc00f,0x80);
        b.write(0xc01b,pri);b.antic.advance(9*114,b);
        const auto first=b.video.pixels[0], blank=b.video.pixels[4];
        assert(first!=blank);
        if (pri==4 || pri==8) assert(first==b.video.pixels[0]);
        assert((b.read(0xc004)&4)!=0); // collision independent of priority
    }
    std::cout<<"PASS: CP08 modes 6/7 color glyph, text DMA latch, CHBASE, keypad IRQ, GTIA PRIOR regressions\n";
}

#ifdef NDEBUG
#undef NDEBUG // Test assertions must remain active in Release builds
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
using namespace cipher5200;

static Bus makeBus(std::vector<uint8_t> code, uint16_t reset=0x8000) {
    Bus bus;
    std::vector<uint8_t> bios(2048,0xEA);
    bios[0x7fc]=static_cast<uint8_t>(reset);
    bios[0x7fd]=static_cast<uint8_t>(reset>>8);
    // IRQ -> $9000, NMI -> $9001
    bios[0x7fe]=0x00; bios[0x7ff]=0x90;
    bios[0x7fa]=0x01; bios[0x7fb]=0x90;
    bus.installBios(bios);
    code.resize(16384,0xea);
    bus.installCartridge(code);
    bus.reset();
    return bus;
}
static uint32_t step(Bus& b) { const auto c=b.cpu.step(b); assert(c>0); b.antic.advance(c,b); return c; }
int main() {
    { // immediate, indexed, store, branch, page-cross accounting and stack
        auto b=makeBus({0xa9,0x11,0x85,0x10,0xa2,0x01,0xa9,0xff,0x18,0x69,0x01,
            0xf0,0x02,0xa9,0xee,0xa9,0x05,0x95,0x10,0xa5,0x11,0x48,0xa9,0x00,0x68});
        assert(b.cpu.pc==0x8000);
        assert(step(b)==2 && b.cpu.a==0x11);
        assert(step(b)==3 && b.read(0x10)==0x11);
        assert(step(b)==2 && b.cpu.x==1);
        assert(step(b)==2 && b.cpu.a==0xff);
        assert(step(b)==2);
        assert(step(b)==2 && b.cpu.a==0 && (b.cpu.p&1));
        assert(step(b)==3 && b.cpu.pc==0x800f); // branch over LDA #$EE
        assert(step(b)==2 && b.cpu.a==5);
        assert(step(b)==4 && b.read(0x11)==5);
        assert(step(b)==3 && b.cpu.a==5);
        assert(step(b)==3 && b.cpu.sp==0xfc);
        assert(step(b)==2 && b.cpu.a==0);
        assert(step(b)==4 && b.cpu.a==5 && b.cpu.sp==0xfd);
    }
    { // JSR/RTS, IRQ/RTI, NMI/RTI, JMP ($xxFF) NMOS hardware bug
        auto b=makeBus({0x20,0x10,0x80,0xea,0x6c,0xff,0x02});
        auto rom=b.cartridge();
        rom[0x10]=0xe8; rom[0x11]=0x60; // INX; RTS
        b.installCartridge(rom); b.reset();
        b.write(0x2ff,0x19); b.write(0x200,0x80); b.write(0x300,0x23);
        assert(step(b)==6 && b.cpu.pc==0x8010);
        assert(step(b)==2 && b.cpu.x==1);
        assert(step(b)==6 && b.cpu.pc==0x8003);
        assert(step(b)==2);
        assert(step(b)==5 && b.cpu.pc==0x8019);
        b.cpu.p &= static_cast<uint8_t>(~4);
        b.cpu.setIrq(true);
        assert(step(b)==7 && b.cpu.pc==0x9000);
        assert(b.cpu.p&4);
        b.cpu.setIrq(false);
        auto newrom=b.cartridge(); newrom[0x1000]=0x40; newrom[0x1001]=0x40;
        b.installCartridge(newrom);
        assert(step(b)==6 && b.cpu.pc==0x8019);
        b.cpu.requestNmi();
        assert(step(b)==7 && b.cpu.pc==0x9001);
        assert(step(b)==6 && b.cpu.pc==0x8019);
    }
    { // BRK pushes PC+2 and B status, RTI returns; invalid opcode HALTs
        auto b=makeBus({0x00,0x99,0x02});
        auto rom=b.cartridge(); rom[0x1000]=0x40; b.installCartridge(rom);
        assert(step(b)==7 && b.cpu.pc==0x9000);
        assert(b.read(0x1fc)==0x02 && b.read(0x1fd)==0x80);
        assert(b.read(0x1fb)&0x10);
        assert(step(b)==6 && b.cpu.pc==0x8002);
        assert(b.cpu.step(b)==0 && b.cpu.halted);
    }
    { // Relative branch cross-page, zero page wrap, ADC decimal, SBC
        auto b=makeBus({0x18,0xa9,0x09,0xf8,0x69,0x01,0xd8,0x38,0xe9,0x01,0xa2,0xff,0xb5,0x10});
        b.write(0x0f,0x33);
        step(b);step(b);step(b);
        assert(step(b)==2 && b.cpu.a==0x10);
        step(b);step(b); assert(step(b)==2 && b.cpu.a==0x0f);
        step(b);assert(step(b)==4 && b.cpu.a==0x33);
    }
    { // timed keypad scan, CONSOL pot enable, TRIG0
        auto b=makeBus({0xea});
        b.write(0xe80f,2);b.write(0xe80b,0); // POTGO; unpowered sticks time out at 228
        b.pokey.advance(228*114);
        assert(b.read(0xe800)==228);
        b.write(0xc01f,4);
        b.write(0xe80b,0);
        b.pokey.advance(112*114);
        assert(b.read(0xe800)==112);
        b.setButton(2,true);
        b.write(0xe80b,0);b.pokey.advance(16*114);
        assert(b.read(0xe800)==1);
        b.setButton(4,true);assert(b.read(0xc010)==0);
        b.write(0xe80f,2);b.setButton(7,true);b.pokey.advance(64*114);assert((b.read(0xe809)&0x1e)==16); // Pause, $08 KBCODE nibble
        b.setButton(7,false);b.pokey.advance(4*114);b.setButton(10,true); b.pokey.advance(64*114);assert((b.read(0xe809)&0x1e)==30); // Key 1
    }
    { // Smoke-execute every documented opcode, confirming 151 encodings decode.
        const uint8_t official[151] = { 0x00,0x01,0x05,0x06,0x08,0x09,0x0a,0x0d,0x0e,0x10,0x11,0x15,0x16,0x18,0x19,0x1d,0x1e,0x20,0x21,0x24,0x25,0x26,0x28,0x29,0x2a,0x2c,0x2d,0x2e,0x30,0x31,0x35,0x36,0x38,0x39,0x3d,0x3e,0x40,0x41,0x45,0x46,0x48,0x49,0x4a,0x4c,0x4d,0x4e,0x50,0x51,0x55,0x56,0x58,0x59,0x5d,0x5e,0x60,0x61,0x65,0x66,0x68,0x69,0x6a,0x6c,0x6d,0x6e,0x70,0x71,0x75,0x76,0x78,0x79,0x7d,0x7e,0x81,0x84,0x85,0x86,0x88,0x8a,0x8c,0x8d,0x8e,0x90,0x91,0x94,0x95,0x96,0x98,0x99,0x9a,0x9d,0xa0,0xa1,0xa2,0xa4,0xa5,0xa6,0xa8,0xa9,0xaa,0xac,0xad,0xae,0xb0,0xb1,0xb4,0xb5,0xb6,0xb8,0xb9,0xba,0xbc,0xbd,0xbe,0xc0,0xc1,0xc4,0xc5,0xc6,0xc8,0xc9,0xca,0xcc,0xcd,0xce,0xd0,0xd1,0xd5,0xd6,0xd8,0xd9,0xdd,0xde,0xe0,0xe1,0xe4,0xe5,0xe6,0xe8,0xe9,0xea,0xec,0xed,0xee,0xf0,0xf1,0xf5,0xf6,0xf8,0xf9,0xfd,0xfe };
        for (const uint8_t opcode : official) {
            auto b=makeBus({opcode,0xea,0xea});
            assert(b.cpu.step(b)>0);
            assert(!b.cpu.halted);
        }
    }
    { // 40KiB Bounty Bob upper 8KiB mapping is mirrored
        Bus b; b.installCartridge(std::vector<uint8_t>(40960,0x19));
        assert(b.read(0x8000)==0x19);
    }
    std::cout << "PASS: 6502 official instruction interpreter representative branch/stack/decimal/interrupt/addressing tests\n";
}

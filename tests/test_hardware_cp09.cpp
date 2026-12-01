#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
#include <vector>
using namespace cipher5200;
static Bus setup(const std::vector<uint8_t>& code) {
    Bus b;
    auto bios=std::vector<uint8_t>(2048,0xea);
    bios[0x7fc]=0x00;bios[0x7fd]=0x80;
    b.installBios(bios);
    b.installCartridge(code);
    b.reset();
    return b;
}
int main() {
    // Regression: a 16 KiB two-chip cartridge whose BIOS start vector is
    // $8386, not a lower-bank ($4xxx) entry. A one-chip image would point at
    // unpopulated $FF, while the second chip contains a valid SEI instruction.
    {
        auto rom=std::vector<uint8_t>(16384,0xff);
        rom[0x2000+0x386]=0x78; // SEI at two-chip $8386
        rom[0x2000+0x387]=0xea;
        rom[0x3ffe]=0x86;rom[0x3fff]=0x83;
        auto b=setup(rom);
        assert(b.cartridgeType()==Bus::CartridgeType::TwoChip16K);
        assert(b.read(0x8386)==0x78);
        assert(b.read(0xa386)==0x78); // mirrored second 8 KiB chip
        assert(b.read(0x4386)==0xff); // blank first chip
    }
    // Both entry bytes can be valid instructions even when the first bank
    // is data. Prefer a conventional interrupt-masked startup, while an
    // explicit mapper remains authoritative.
    {
        auto rom=std::vector<uint8_t>(16384,0xff);
        rom[0x386]=0xc0;rom[0x387]=0;rom[0x2386]=0x78;rom[0x2387]=0xa9;
        rom[0x3ffe]=0x86;rom[0x3fff]=0x83;
        auto b=setup(rom);assert(b.cartridgeType()==Bus::CartridgeType::TwoChip16K);
        assert(b.read(0x8386)==0x78);
        b.installCartridge(rom,Bus::CartridgeType::OneChip16K);
        assert(b.cartridgeType()==Bus::CartridgeType::OneChip16K&&b.read(0x8386)==0xc0);
    }
    // A normal one-chip 16 KiB game must not be switched to two-chip.
    {
        auto rom=std::vector<uint8_t>(16384,0xea);
        rom[0]=0x78;rom[0x2000]=0xff;
        rom[0x3ffe]=0x00;rom[0x3fff]=0x80;
        auto b=setup(rom);
        assert(b.cartridgeType()==Bus::CartridgeType::OneChip16K);
        assert(b.read(0x8000)==0x78);
        assert(b.read(0xa000)==0xff);
    }
    // Supported NMOS "DOP/TOP" NOPs must consume the full operand length,
    // leave flags unchanged, and apply indexed read page-cross timing.
    {
        auto rom=std::vector<uint8_t>(16384,0xea);
        const uint8_t program[]={0xa2,0x01,0x04,0x02,0x80,0x12,0x1c,0xff,0x80,0x02};
        for (unsigned i=0;i<sizeof(program);++i)rom[i]=program[i];
        auto b=setup(rom);
        assert(!Cpu6502C::isOfficialOpcode(0x04));
        assert(Cpu6502C::isOfficialOpcode(0xea));
        assert(b.cpu.step(b)==2 && b.cpu.x==1);
        auto flags=b.cpu.p;
        assert(b.cpu.step(b)==3 && b.cpu.pc==0x8004 && b.cpu.p==flags);
        assert(b.cpu.step(b)==2 && b.cpu.pc==0x8006 && b.cpu.p==flags);
        assert(b.cpu.step(b)==5 && b.cpu.pc==0x8009 && b.cpu.p==flags);
        assert(b.cpu.step(b)==0 && b.cpu.halted); // 0x02 JAM still rejected
    }
    std::cout << "PASS: CP09 ambiguous 16K cartridge layout and NMOS NOP decoding\n";
}

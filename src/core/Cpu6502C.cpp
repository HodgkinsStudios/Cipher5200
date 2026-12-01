#include "Cipher5200/Core.hpp"
#include <array>
#include <cstdint>

namespace cipher5200 {
namespace {
enum class Op : uint8_t { Invalid, ADC, AND, ASL, BCC, BCS, BEQ, BIT, BMI, BNE, BPL, BRK, BVC, BVS,
    CLC, CLD, CLI, CLV, CMP, CPX, CPY, DEC, DEX, DEY, EOR, INC, INX, INY, JMP, JSR, LDA, LDX, LDY,
    LSR, NOP, ORA, PHA, PHP, PLA, PLP, ROL, ROR, RTI, RTS, SBC, SEC, SED, SEI, STA, STX, STY,
    TAX, TAY, TSX, TXA, TXS, TYA,
    SLO, RLA, SRE, RRA, DCP, ISC, LAX, SAX, ANC, ALR, AXS, ARR, LAS, AHX, TAS, SHX, SHY };
enum class Mode : uint8_t { Imp, Acc, Imm, Zp, Zpx, Zpy, Abs, Abx, Aby, Ind, Izx, Izy, Rel };
struct Spec { Op op = Op::Invalid; Mode mode = Mode::Imp; uint8_t cycles = 0; bool page = false; bool official = false; };
const std::array<Spec, 256>& table() {
    static const auto result = [] {
        std::array<Spec,256> t{};
        auto add = [&](int code, Op op, Mode mode, int cycles, bool page = false) {
            t[static_cast<size_t>(code)] = {op,mode,static_cast<uint8_t>(cycles),page,true};
        };
                add(0x00,Op::BRK,Mode::Imp,7);
        add(0x01,Op::ORA,Mode::Izx,6);
        add(0x05,Op::ORA,Mode::Zp,3);
        add(0x06,Op::ASL,Mode::Zp,5);
        add(0x08,Op::PHP,Mode::Imp,3);
        add(0x09,Op::ORA,Mode::Imm,2);
        add(0x0A,Op::ASL,Mode::Acc,2);
        add(0x0D,Op::ORA,Mode::Abs,4);
        add(0x0E,Op::ASL,Mode::Abs,6);
        add(0x10,Op::BPL,Mode::Rel,2);
        add(0x11,Op::ORA,Mode::Izy,5,true);
        add(0x15,Op::ORA,Mode::Zpx,4);
        add(0x16,Op::ASL,Mode::Zpx,6);
        add(0x18,Op::CLC,Mode::Imp,2);
        add(0x19,Op::ORA,Mode::Aby,4,true);
        add(0x1D,Op::ORA,Mode::Abx,4,true);
        add(0x1E,Op::ASL,Mode::Abx,7);
        add(0x20,Op::JSR,Mode::Abs,6);
        add(0x21,Op::AND,Mode::Izx,6);
        add(0x24,Op::BIT,Mode::Zp,3);
        add(0x25,Op::AND,Mode::Zp,3);
        add(0x26,Op::ROL,Mode::Zp,5);
        add(0x28,Op::PLP,Mode::Imp,4);
        add(0x29,Op::AND,Mode::Imm,2);
        add(0x2A,Op::ROL,Mode::Acc,2);
        add(0x2C,Op::BIT,Mode::Abs,4);
        add(0x2D,Op::AND,Mode::Abs,4);
        add(0x2E,Op::ROL,Mode::Abs,6);
        add(0x30,Op::BMI,Mode::Rel,2);
        add(0x31,Op::AND,Mode::Izy,5,true);
        add(0x35,Op::AND,Mode::Zpx,4);
        add(0x36,Op::ROL,Mode::Zpx,6);
        add(0x38,Op::SEC,Mode::Imp,2);
        add(0x39,Op::AND,Mode::Aby,4,true);
        add(0x3D,Op::AND,Mode::Abx,4,true);
        add(0x3E,Op::ROL,Mode::Abx,7);
        add(0x40,Op::RTI,Mode::Imp,6);
        add(0x41,Op::EOR,Mode::Izx,6);
        add(0x45,Op::EOR,Mode::Zp,3);
        add(0x46,Op::LSR,Mode::Zp,5);
        add(0x48,Op::PHA,Mode::Imp,3);
        add(0x49,Op::EOR,Mode::Imm,2);
        add(0x4A,Op::LSR,Mode::Acc,2);
        add(0x4C,Op::JMP,Mode::Abs,3);
        add(0x4D,Op::EOR,Mode::Abs,4);
        add(0x4E,Op::LSR,Mode::Abs,6);
        add(0x50,Op::BVC,Mode::Rel,2);
        add(0x51,Op::EOR,Mode::Izy,5,true);
        add(0x55,Op::EOR,Mode::Zpx,4);
        add(0x56,Op::LSR,Mode::Zpx,6);
        add(0x58,Op::CLI,Mode::Imp,2);
        add(0x59,Op::EOR,Mode::Aby,4,true);
        add(0x5D,Op::EOR,Mode::Abx,4,true);
        add(0x5E,Op::LSR,Mode::Abx,7);
        add(0x60,Op::RTS,Mode::Imp,6);
        add(0x61,Op::ADC,Mode::Izx,6);
        add(0x65,Op::ADC,Mode::Zp,3);
        add(0x66,Op::ROR,Mode::Zp,5);
        add(0x68,Op::PLA,Mode::Imp,4);
        add(0x69,Op::ADC,Mode::Imm,2);
        add(0x6A,Op::ROR,Mode::Acc,2);
        add(0x6C,Op::JMP,Mode::Ind,5);
        add(0x6D,Op::ADC,Mode::Abs,4);
        add(0x6E,Op::ROR,Mode::Abs,6);
        add(0x70,Op::BVS,Mode::Rel,2);
        add(0x71,Op::ADC,Mode::Izy,5,true);
        add(0x75,Op::ADC,Mode::Zpx,4);
        add(0x76,Op::ROR,Mode::Zpx,6);
        add(0x78,Op::SEI,Mode::Imp,2);
        add(0x79,Op::ADC,Mode::Aby,4,true);
        add(0x7D,Op::ADC,Mode::Abx,4,true);
        add(0x7E,Op::ROR,Mode::Abx,7);
        add(0x81,Op::STA,Mode::Izx,6);
        add(0x84,Op::STY,Mode::Zp,3);
        add(0x85,Op::STA,Mode::Zp,3);
        add(0x86,Op::STX,Mode::Zp,3);
        add(0x88,Op::DEY,Mode::Imp,2);
        add(0x8A,Op::TXA,Mode::Imp,2);
        add(0x8C,Op::STY,Mode::Abs,4);
        add(0x8D,Op::STA,Mode::Abs,4);
        add(0x8E,Op::STX,Mode::Abs,4);
        add(0x90,Op::BCC,Mode::Rel,2);
        add(0x91,Op::STA,Mode::Izy,6);
        add(0x94,Op::STY,Mode::Zpx,4);
        add(0x95,Op::STA,Mode::Zpx,4);
        add(0x96,Op::STX,Mode::Zpy,4);
        add(0x98,Op::TYA,Mode::Imp,2);
        add(0x99,Op::STA,Mode::Aby,5);
        add(0x9A,Op::TXS,Mode::Imp,2);
        add(0x9D,Op::STA,Mode::Abx,5);
        add(0xA0,Op::LDY,Mode::Imm,2);
        add(0xA1,Op::LDA,Mode::Izx,6);
        add(0xA2,Op::LDX,Mode::Imm,2);
        add(0xA4,Op::LDY,Mode::Zp,3);
        add(0xA5,Op::LDA,Mode::Zp,3);
        add(0xA6,Op::LDX,Mode::Zp,3);
        add(0xA8,Op::TAY,Mode::Imp,2);
        add(0xA9,Op::LDA,Mode::Imm,2);
        add(0xAA,Op::TAX,Mode::Imp,2);
        add(0xAC,Op::LDY,Mode::Abs,4);
        add(0xAD,Op::LDA,Mode::Abs,4);
        add(0xAE,Op::LDX,Mode::Abs,4);
        add(0xB0,Op::BCS,Mode::Rel,2);
        add(0xB1,Op::LDA,Mode::Izy,5,true);
        add(0xB4,Op::LDY,Mode::Zpx,4);
        add(0xB5,Op::LDA,Mode::Zpx,4);
        add(0xB6,Op::LDX,Mode::Zpy,4);
        add(0xB8,Op::CLV,Mode::Imp,2);
        add(0xB9,Op::LDA,Mode::Aby,4,true);
        add(0xBA,Op::TSX,Mode::Imp,2);
        add(0xBC,Op::LDY,Mode::Abx,4,true);
        add(0xBD,Op::LDA,Mode::Abx,4,true);
        add(0xBE,Op::LDX,Mode::Aby,4,true);
        add(0xC0,Op::CPY,Mode::Imm,2);
        add(0xC1,Op::CMP,Mode::Izx,6);
        add(0xC4,Op::CPY,Mode::Zp,3);
        add(0xC5,Op::CMP,Mode::Zp,3);
        add(0xC6,Op::DEC,Mode::Zp,5);
        add(0xC8,Op::INY,Mode::Imp,2);
        add(0xC9,Op::CMP,Mode::Imm,2);
        add(0xCA,Op::DEX,Mode::Imp,2);
        add(0xCC,Op::CPY,Mode::Abs,4);
        add(0xCD,Op::CMP,Mode::Abs,4);
        add(0xCE,Op::DEC,Mode::Abs,6);
        add(0xD0,Op::BNE,Mode::Rel,2);
        add(0xD1,Op::CMP,Mode::Izy,5,true);
        add(0xD5,Op::CMP,Mode::Zpx,4);
        add(0xD6,Op::DEC,Mode::Zpx,6);
        add(0xD8,Op::CLD,Mode::Imp,2);
        add(0xD9,Op::CMP,Mode::Aby,4,true);
        add(0xDD,Op::CMP,Mode::Abx,4,true);
        add(0xDE,Op::DEC,Mode::Abx,7);
        add(0xE0,Op::CPX,Mode::Imm,2);
        add(0xE1,Op::SBC,Mode::Izx,6);
        add(0xE4,Op::CPX,Mode::Zp,3);
        add(0xE5,Op::SBC,Mode::Zp,3);
        add(0xE6,Op::INC,Mode::Zp,5);
        add(0xE8,Op::INX,Mode::Imp,2);
        add(0xE9,Op::SBC,Mode::Imm,2);
        add(0xEA,Op::NOP,Mode::Imp,2);
        add(0xEC,Op::CPX,Mode::Abs,4);
        add(0xED,Op::SBC,Mode::Abs,4);
        add(0xEE,Op::INC,Mode::Abs,6);
        add(0xF0,Op::BEQ,Mode::Rel,2);
        add(0xF1,Op::SBC,Mode::Izy,5,true);
        add(0xF5,Op::SBC,Mode::Zpx,4);
        add(0xF6,Op::INC,Mode::Zpx,6);
        add(0xF8,Op::SED,Mode::Imp,2);
        add(0xF9,Op::SBC,Mode::Aby,4,true);
        add(0xFD,Op::SBC,Mode::Abx,4,true);
        add(0xFE,Op::INC,Mode::Abx,7);
        // Stable NMOS 6502C unofficial NOP families (also present on Atari
        // 5200 hardware). JAM/KIL remain explicit halts; never silently treat them as NOP.
        const auto nop = [&](int code, Mode mode, int cycles, bool page=false) {
            t[static_cast<size_t>(code)] = {Op::NOP, mode,
                static_cast<uint8_t>(cycles), page, false};
        };
        for (const int code : {0x1a,0x3a,0x5a,0x7a,0xda,0xfa}) nop(code,Mode::Imp,2);
        for (const int code : {0x80,0x82,0x89,0xc2,0xe2}) nop(code,Mode::Imm,2);
        for (const int code : {0x04,0x44,0x64}) nop(code,Mode::Zp,3);
        for (const int code : {0x14,0x34,0x54,0x74,0xd4,0xf4}) nop(code,Mode::Zpx,4);
        nop(0x0c,Mode::Abs,4);
        for (const int code : {0x1c,0x3c,0x5c,0x7c,0xdc,0xfc}) nop(code,Mode::Abx,4,true);
        // CP13: deterministic, widely used NMOS 6502 undocumented opcodes.
        // Combined RMW families perform the read/old-write/new-write bus
        // sequence and are NOT emulated as NOPs. Some unstable undocumented opcodes still require hardware characterization.
        const auto illegal = [&](int code, Op op, Mode mode, int cycles, bool page=false) {
            t[static_cast<size_t>(code)] = {op,mode,static_cast<uint8_t>(cycles),page,false};
        };
        struct RmwFamily { Op op; std::array<int,7> codes; };
        for (const auto& f : std::array<RmwFamily,6>{{
            {Op::SLO, {0x03,0x07,0x0f,0x13,0x17,0x1b,0x1f}},
            {Op::RLA, {0x23,0x27,0x2f,0x33,0x37,0x3b,0x3f}},
            {Op::SRE, {0x43,0x47,0x4f,0x53,0x57,0x5b,0x5f}},
            {Op::RRA, {0x63,0x67,0x6f,0x73,0x77,0x7b,0x7f}},
            {Op::DCP, {0xc3,0xc7,0xcf,0xd3,0xd7,0xdb,0xdf}},
            {Op::ISC, {0xe3,0xe7,0xef,0xf3,0xf7,0xfb,0xff}}
        }}) {
            for (unsigned i=0;i<7;++i) {
                constexpr Mode modes[]={Mode::Izx,Mode::Zp,Mode::Abs,Mode::Izy,
                                         Mode::Zpx,Mode::Aby,Mode::Abx};
                constexpr int times[]={8,5,6,8,6,7,7};
                illegal(f.codes[i],f.op,modes[i],times[i]);
            }
        }
        illegal(0xa3,Op::LAX,Mode::Izx,6);
        illegal(0xa7,Op::LAX,Mode::Zp,3);
        illegal(0xaf,Op::LAX,Mode::Abs,4);
        illegal(0xb3,Op::LAX,Mode::Izy,5,true);
        illegal(0xb7,Op::LAX,Mode::Zpy,4);
        illegal(0xbf,Op::LAX,Mode::Aby,4,true);
        illegal(0x83,Op::SAX,Mode::Izx,6);
        illegal(0x87,Op::SAX,Mode::Zp,3);
        illegal(0x8f,Op::SAX,Mode::Abs,4);
        illegal(0x97,Op::SAX,Mode::Zpy,4);
        illegal(0x0b,Op::ANC,Mode::Imm,2);
        illegal(0x2b,Op::ANC,Mode::Imm,2);
        illegal(0x4b,Op::ALR,Mode::Imm,2);
        illegal(0xcb,Op::AXS,Mode::Imm,2);
        illegal(0x6b,Op::ARR,Mode::Imm,2);
        illegal(0xbb,Op::LAS,Mode::Aby,4,true);
        // Nominal NMOS high-byte-masked store behavior; RDY/DMA instability is not modeled.
        illegal(0x93,Op::AHX,Mode::Izy,6);
        illegal(0x9f,Op::AHX,Mode::Aby,5);
        illegal(0x9b,Op::TAS,Mode::Aby,5);
        illegal(0x9c,Op::SHY,Mode::Abx,5);
        illegal(0x9e,Op::SHX,Mode::Aby,5);
        illegal(0xeb,Op::SBC,Mode::Imm,2); // immediate SBC alias
        return t;
    }();
    return result;
}
constexpr uint8_t C=1, Z=2, I=4, D=8, B=16, U=32, V=64, N=128;
}
bool Cpu6502C::isOfficialOpcode(uint8_t opcode) noexcept { return table()[opcode].official; }
uint32_t Cpu6502C::step(Bus& bus) noexcept {
    if (halted) return 0;
    // Capture interrupt inputs at each completed CPU access. The last two
    // snapshots allow normal penultimate-cycle polling; a short taken
    // branch instead polls on its opcode fetch. A direct test/host line
    // change between steps invalidates the old sample via the setters.
    struct Poll { bool irq=false, nmi=false; } first{}, previous{}, last{};
    unsigned access=0;
    stepping=true;
    struct EndStep { bool& value; ~EndStep(){value=false;} } endStep{stepping};
    auto sample=[&](){ previous=last;last={irqLevel && !(p&I),nmiPending};if (++access==1) first=last; };
    auto rd = [&](uint16_t addr) -> uint8_t { const auto v=bus.cpuRead(addr);sample();return v; };
    auto wr = [&](uint16_t addr, uint8_t val) { bus.cpuWrite(addr,val);sample(); };
    auto fetch = [&]() -> uint8_t { const uint8_t v=rd(pc); pc=static_cast<uint16_t>(pc+1); return v; };
    auto fetch16 = [&]() -> uint16_t { const uint8_t l=fetch(); const uint8_t hi=fetch(); return static_cast<uint16_t>(l | (uint16_t(hi)<<8)); };
    auto push = [&](uint8_t v) { wr(static_cast<uint16_t>(0x100|sp),v); sp=static_cast<uint8_t>(sp-1); };
    auto pop = [&]() -> uint8_t { sp=static_cast<uint8_t>(sp+1); return rd(static_cast<uint16_t>(0x100|sp)); };
    auto flag = [&](uint8_t f) -> bool { return (p&f)!=0; };
    auto setFlag = [&](uint8_t f, bool v) { p = static_cast<uint8_t>(v ? p|f : p&~f); };
    auto nz = [&](uint8_t v) { setFlag(Z,v==0); setFlag(N,(v&0x80)!=0); };
    auto interrupt = [&](uint16_t vector, bool software) {
        push(static_cast<uint8_t>(pc>>8)); push(static_cast<uint8_t>(pc));
        // NMI may redirect an IRQ/BRK sequence during the first four bus
        // cycles. The pushed flags still identify the original BRK/IRQ.
        if (vector==0xfffe && nmiPending) { vector=0xfffa; nmiPending=false; }
        push(static_cast<uint8_t>(software ? (p|U|B) : ((p|U)&~B)));
        p = static_cast<uint8_t>((p|I|U)&~B);
        const auto lo=rd(vector); const auto hi=rd(static_cast<uint16_t>(vector+1));
        pc = static_cast<uint16_t>(lo | (uint16_t(hi)<<8));
        afterInterrupt=true;pollValid=false;
    };
    const bool irqMasked=irqMaskOverride<0?flag(I):irqMaskOverride!=0;
    const bool acceptNMI=!afterInterrupt && (pollValid?pollNMI:nmiPending);
    const bool acceptIRQ=!afterInterrupt && (pollValid?pollIRQ:(irqLevel && !irqMasked));
    irqMaskOverride=-1;afterInterrupt=false;pollValid=false;
    if (acceptNMI) { nmiPending = false; (void)rd(pc); (void)rd(pc); interrupt(0xfffa,false); cycles += 7; return 7; }
    if (acceptIRQ) { (void)rd(pc); (void)rd(pc); interrupt(0xfffe,false); cycles += 7; return 7; }
    const uint8_t opcode=fetch();
    const Spec spec=table()[opcode];
    if (spec.op==Op::Invalid) { halted=true; return 0; } // halt, never silently treat undocumented opcode as NOP
    uint16_t addr=0, indexedBase=0;
    uint8_t value=0;
    bool crossed=false;
    const bool indexedWrite=spec.op==Op::STA || spec.op==Op::STX || spec.op==Op::STY ||
        (!spec.page && (spec.mode==Mode::Abx || spec.mode==Mode::Aby || spec.mode==Mode::Izy));
    const auto indexed = [&](uint16_t base, uint8_t index) -> uint16_t {
        indexedBase=base;
        const uint16_t sum=static_cast<uint16_t>(base+index);
        crossed=(base & 0xff00)!=(sum & 0xff00);
        if (crossed || indexedWrite) (void)rd(static_cast<uint16_t>((base&0xff00)|(sum&0xff)));
        return sum;
    };
    switch (spec.mode) {
        case Mode::Imp: case Mode::Acc: (void)rd(pc); break;
        case Mode::Imm: addr=pc++; break;
        case Mode::Zp: addr=fetch(); break;
        case Mode::Zpx: {const auto base=fetch(); (void)rd(base); addr=static_cast<uint8_t>(base+x); break;}
        case Mode::Zpy: {const auto base=fetch(); (void)rd(base); addr=static_cast<uint8_t>(base+y); break;}
        case Mode::Abs: if (spec.op!=Op::JSR) addr=fetch16(); else addr=fetch(); break;
        case Mode::Abx: addr=indexed(fetch16(),x); break;
        case Mode::Aby: addr=indexed(fetch16(),y); break;
        case Mode::Ind: {
            const uint16_t ptr=fetch16();
            // NMOS 6502 JMP ($xxFF) high-byte wrap bug.
            const auto lo=rd(ptr); const auto hi=rd(static_cast<uint16_t>((ptr&0xff00)|uint8_t(ptr+1)));
            addr=static_cast<uint16_t>(lo|(uint16_t(hi)<<8));
            break;
        }
        case Mode::Izx: {
            const auto base=fetch(); (void)rd(base);
            const uint8_t ptr=static_cast<uint8_t>(base+x);
            const auto lo=rd(ptr); const auto hi=rd(static_cast<uint8_t>(ptr+1));
            addr=static_cast<uint16_t>(lo|(uint16_t(hi)<<8));
            break;
        }
        case Mode::Izy: {
            const uint8_t ptr=fetch();
            const auto lo=rd(ptr); const auto hi=rd(static_cast<uint8_t>(ptr+1));
            const uint16_t base=static_cast<uint16_t>(lo|(uint16_t(hi)<<8));
            addr=indexed(base,y);
            break;
        }
        case Mode::Rel: value=fetch(); break;
    }
    uint32_t used=spec.cycles + (spec.page && crossed ? 1u : 0u);
    auto branch = [&](bool condition) {
        if (!condition) return;
        const uint16_t dest=static_cast<uint16_t>(pc+static_cast<int8_t>(value));
        (void)rd(pc); ++used;
        if ((dest&0xff00)!=(pc&0xff00)) { (void)rd(static_cast<uint16_t>((pc&0xff00)|(dest&0xff))); ++used; }
        pc=dest;
    };
    auto compare = [&](uint8_t lhs) { const uint8_t rhs=rd(addr); const uint16_t r=uint16_t(lhs)-rhs;
        setFlag(C,lhs>=rhs); nz(static_cast<uint8_t>(r)); };
    auto arithmetic = [&](uint8_t rhs, bool subtract) {
        const uint8_t original=rhs;
        const uint8_t operand=subtract ? uint8_t(~rhs) : rhs;
        const uint16_t r=uint16_t(a)+operand+(flag(C)?1:0);
        const uint8_t binary=static_cast<uint8_t>(r);
        setFlag(V,((~(a^operand))&(a^binary)&0x80)!=0);
        // NMOS SBC uses binary flags; ADC N/V use the intermediate high digit.
        nz(binary);
        if (!flag(D)) { setFlag(C,r>0xff); a=binary; return; }
        if (!subtract) {
            uint16_t lo=(a&15)+(original&15)+(flag(C)?1:0);
            uint16_t hi=(a>>4)+(original>>4);
            if (lo>9) { lo+=6; ++hi; }
            const uint8_t intermediate=static_cast<uint8_t>((hi<<4)|(lo&15));
            setFlag(N,(intermediate&0x80)!=0);
            setFlag(V,((~(a^original))&(a^intermediate)&0x80)!=0);
            if (hi>9) hi+=6;
            setFlag(C,hi>15);
            a=static_cast<uint8_t>((hi<<4)|(lo&15));
        } else {
            int lo=int(a&15)-int(original&15)-(flag(C)?0:1);
            int hi=int(a>>4)-int(original>>4);
            if (lo<0) { lo-=6; --hi; }
            if (hi<0) hi-=6;
            setFlag(C,r>0xff);
            a=static_cast<uint8_t>((hi*16)|(lo&15));
        }
    };
    const auto rmw = [&](Op op) -> uint8_t {
        uint8_t v=spec.mode==Mode::Acc ? a : rd(addr);
        // The NMOS 6502 performs a dummy write of the original value on
        // every memory RMW instruction, even at device register addresses.
        if (spec.mode!=Mode::Acc) wr(addr,v);
        const bool previousCarry=flag(C);
        if (op==Op::ASL || op==Op::ROL || op==Op::SLO || op==Op::RLA) {
            setFlag(C,(v&0x80)!=0);
            v=static_cast<uint8_t>((v<<1)|((op==Op::ROL || op==Op::RLA) && previousCarry?1:0));
        } else if (op==Op::LSR || op==Op::ROR || op==Op::SRE || op==Op::RRA) {
            setFlag(C,(v&1)!=0);
            v=static_cast<uint8_t>((v>>1)|((op==Op::ROR || op==Op::RRA) && previousCarry?0x80:0));
        } else if (op==Op::DCP) --v;
        else if (op==Op::ISC) ++v;
        if (spec.mode==Mode::Acc) a=v; else wr(addr,v);
        return v;
    };
    switch (spec.op) {
        case Op::ADC: arithmetic(rd(addr),false); break;
        case Op::SBC: arithmetic(rd(addr),true); break;
        case Op::AND: a &= rd(addr); nz(a); break;
        case Op::ORA: a |= rd(addr); nz(a); break;
        case Op::EOR: a ^= rd(addr); nz(a); break;
        case Op::ASL: case Op::LSR: case Op::ROL: case Op::ROR: { nz(rmw(spec.op)); break; }
        case Op::SLO: { const auto v=rmw(spec.op); a=static_cast<uint8_t>(a|v); nz(a); break; }
        case Op::RLA: { const auto v=rmw(spec.op); a=static_cast<uint8_t>(a&v); nz(a); break; }
        case Op::SRE: { const auto v=rmw(spec.op); a=static_cast<uint8_t>(a^v); nz(a); break; }
        case Op::RRA: { const auto v=rmw(spec.op); arithmetic(v,false); break; }
        case Op::DCP: { const auto v=rmw(spec.op); const uint16_t r=uint16_t(a)-v;
            setFlag(C,a>=v); nz(static_cast<uint8_t>(r)); break; }
        case Op::ISC: { const auto v=rmw(spec.op); arithmetic(v,true); break; }
        case Op::LAX: { const auto v=rd(addr); a=v; x=v; nz(v); break; }
        case Op::SAX: wr(addr,static_cast<uint8_t>(a&x)); break;
        case Op::ANC: { a=static_cast<uint8_t>(a&rd(addr)); nz(a); setFlag(C,(a&N)!=0); break; }
        case Op::ALR: { a=static_cast<uint8_t>(a&rd(addr)); setFlag(C,(a&1)!=0); a>>=1; nz(a); break; }
        case Op::LAS: a=x=sp=static_cast<uint8_t>(rd(addr)&sp); nz(a); break;
        case Op::ARR: {
            const uint8_t masked=static_cast<uint8_t>(a&rd(addr));
            a=static_cast<uint8_t>((masked>>1)|(flag(C)?0x80:0));
            nz(a); setFlag(V,((a^(a<<1))&0x40)!=0);
            if (flag(D)) {
                if ((masked&15)+(masked&1)>5) a=static_cast<uint8_t>((a&0xf0)|((a+6)&15));
                const bool carry=(masked&0xf0)+(masked&0x10)>0x50;
                if (carry) a=static_cast<uint8_t>(a+0x60);
                setFlag(C,carry);
            } else setFlag(C,(a&0x40)!=0);
            break;
        }
        case Op::AXS: { const uint8_t rhs=rd(addr); const uint8_t source=static_cast<uint8_t>(a&x);
            setFlag(C,source>=rhs); x=static_cast<uint8_t>(source-rhs); nz(x); break; }
        case Op::BCC: branch(!flag(C)); break;
        case Op::BCS: branch(flag(C)); break;
        case Op::BEQ: branch(flag(Z)); break;
        case Op::BMI: branch(flag(N)); break;
        case Op::BNE: branch(!flag(Z)); break;
        case Op::BPL: branch(!flag(N)); break;
        case Op::BVC: branch(!flag(V)); break;
        case Op::BVS: branch(flag(V)); break;
        case Op::BIT: { const uint8_t v=rd(addr); setFlag(Z,(a&v)==0); setFlag(N,(v&N)!=0); setFlag(V,(v&V)!=0); break; }
        case Op::BRK: ++pc; interrupt(0xfffe,true); break;
        case Op::CLC: p &= ~C; break;
        case Op::CLD: p &= ~D; break;
        case Op::CLI: irqMaskOverride=flag(I); p &= ~I; break;
        case Op::CLV: p &= ~V; break;
        case Op::SEC: p |= C; break;
        case Op::SED: p |= D; break;
        case Op::SEI: irqMaskOverride=flag(I); p |= I; break;
        case Op::CMP: compare(a); break;
        case Op::CPX: compare(x); break;
        case Op::CPY: compare(y); break;
        case Op::DEC: { uint8_t v=rd(addr); wr(addr,v); --v; wr(addr,v); nz(v); break; }
        case Op::INC: { uint8_t v=rd(addr); wr(addr,v); ++v; wr(addr,v); nz(v); break; }
        case Op::DEX: --x; nz(x); break;
        case Op::DEY: --y; nz(y); break;
        case Op::INX: ++x; nz(x); break;
        case Op::INY: ++y; nz(y); break;
        case Op::JMP: pc=addr; break;
        case Op::JSR: { (void)rd(static_cast<uint16_t>(0x100|sp)); const uint16_t ret=pc; push(static_cast<uint8_t>(ret>>8)); push(static_cast<uint8_t>(ret)); const auto hi=fetch(); pc=static_cast<uint16_t>(addr|(uint16_t(hi)<<8)); break; }
        case Op::LDA: a=rd(addr); nz(a); break;
        case Op::LDX: x=rd(addr); nz(x); break;
        case Op::LDY: y=rd(addr); nz(y); break;
        case Op::NOP: // NMOS multi-byte NOPs still perform their operand read.
            if (spec.mode!=Mode::Imp) (void)rd(addr);
            break;
        case Op::PHA: push(a); break;
        case Op::PHP: push(p|B|U); break;
        case Op::PLA: (void)rd(static_cast<uint16_t>(0x100|sp)); a=pop(); nz(a); break;
        case Op::PLP: irqMaskOverride=flag(I); (void)rd(static_cast<uint16_t>(0x100|sp)); p=static_cast<uint8_t>((pop()|U)&~B); break;
        case Op::RTI: { (void)rd(static_cast<uint16_t>(0x100|sp)); p=static_cast<uint8_t>((pop()|U)&~B); const uint8_t lo=pop(); pc=static_cast<uint16_t>(lo|(uint16_t(pop())<<8)); break; }
        case Op::RTS: { (void)rd(static_cast<uint16_t>(0x100|sp)); const uint8_t lo=pop(); pc=static_cast<uint16_t>(lo|(uint16_t(pop())<<8)); (void)rd(pc); ++pc; break; }
        case Op::AHX: case Op::TAS: case Op::SHX: case Op::SHY: {
            if (spec.op==Op::TAS) sp=static_cast<uint8_t>(a&x);
            const uint8_t source=spec.op==Op::SHX?x:spec.op==Op::SHY?y:static_cast<uint8_t>(a&x);
            const uint8_t stored=static_cast<uint8_t>(source & ((indexedBase>>8)+1u));
            const uint16_t target=crossed?static_cast<uint16_t>((uint16_t(stored)<<8)|(addr&0xff)):addr;
            wr(target,stored); break;
        }
        case Op::STA: wr(addr,a); break;
        case Op::STX: wr(addr,x); break;
        case Op::STY: wr(addr,y); break;
        case Op::TAX: x=a; nz(x); break;
        case Op::TAY: y=a; nz(y); break;
        case Op::TSX: x=sp; nz(x); break;
        case Op::TXA: a=x; nz(a); break;
        case Op::TXS: sp=x; break;
        case Op::TYA: a=y; nz(a); break;
        default: halted=true; return 0;
    }
    if (!afterInterrupt) {
        const auto sampled=(spec.mode==Mode::Rel && used==3)?first:previous;
        pollIRQ=sampled.irq;pollNMI=sampled.nmi;pollValid=true;
    }
    p=static_cast<uint8_t>((p|U)&~B);
    cycles+=used;
    return used;
}
} // namespace cipher5200

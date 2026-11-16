#pragma once
#include <cstdint>
namespace cipher5200 {
class Bus;
struct Cpu6502C {
    uint16_t pc = 0;
    uint8_t a = 0, x = 0, y = 0, sp = 0xFD, p = 0x24;
    uint64_t cycles = 0;
    bool halted = false;
    bool nmiPending = false;
    bool irqLevel = false;
    void resetState() noexcept { *this = Cpu6502C{}; }
    uint32_t step(Bus& bus) noexcept; // instruction-granular; no bus-cycle timing or undocumented opcodes
    void requestNmi() noexcept { nmiPending = true; }
    void setIrq(bool asserted) noexcept { irqLevel = asserted; }
    static bool isOfficialOpcode(uint8_t opcode) noexcept;
};
} // namespace cipher5200

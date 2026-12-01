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
    // CLI/SEI/PLP change I after the instruction IRQ poll.
    int8_t irqMaskOverride = -1;
    // Polling is latched at the NMOS instruction's interrupt sample point.
    bool stepping=false, pollValid=false, pollIRQ=false, pollNMI=false;
    bool afterInterrupt=false;
    void resetState() noexcept { *this = Cpu6502C{}; }
    uint32_t step(Bus& bus) noexcept; // instruction execution with ordered bus transactions
    void requestNmi() noexcept { nmiPending = true; if (!stepping) pollValid=false; }
    void setIrq(bool asserted) noexcept { if (!stepping && irqLevel!=asserted) pollValid=false; irqLevel = asserted; }
    static bool isOfficialOpcode(uint8_t opcode) noexcept;
};
} // namespace cipher5200

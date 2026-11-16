#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <string>
#include <vector>
#include "Cipher5200/Cpu.hpp"

namespace cipher5200 {

struct Result {
    bool ok;
    std::string message;
    explicit operator bool() const noexcept { return ok; }
    static Result success(std::string message = {}) { return {true, std::move(message)}; }
    static Result failure(std::string message) { return {false, std::move(message)}; }
};

class Bus;

struct Video {
    static constexpr uint32_t Width = 320;
    static constexpr uint32_t Height = 240;
    // Native-endian 0xAARRGGBB (Cairo ARGB32-compatible on little-endian Linux).
    std::array<uint32_t, Width * Height> pixels{};
    // Ephemeral playfield-identity mask for the scanline being composed.
    std::array<uint8_t, Width> playfieldMask{};
    void clear() noexcept { pixels.fill(0xff000000u); playfieldMask.fill(0); }
    void drawScanline(uint16_t scanline, uint8_t mode, uint16_t screenAddress,
                      uint8_t row, const Bus& bus, uint8_t dmaWidth=2, int horizontalScroll=0) noexcept;
};

struct Antic {
    std::array<uint8_t, 16> registers{};
    void reset() {
        registers.fill(0); scanline = 0; remainder = 0; nmiStatus = 0;
        listPC = 0; screenAddress = 0; activeMode = 0; activeRow = 0;
        lineHeight = 0; lineBytes = 0; dli = false; waitingVblank = false;
        wsyncRequested = false; listStarted = false; activeHScroll=false; activeVScroll=false;
        charCache.fill(0); charCacheValid=false; dmaFraction=0; dmaStolenTotal=0;
    }
    void advance(uint32_t wallCycles, Bus& bus) noexcept;
    // Approximate ANTIC bus arbitration, returning CPU+DMA wall-clock slots.
    // A constant scanline DMA estimate is used, NOT exact bus cycle phases.
    uint32_t advanceCpu(uint32_t cpuCycles, Bus& bus) noexcept;
    uint8_t estimatedDmaSlots() const noexcept;
    void finishScanline(Bus& bus) noexcept;
    void fetchDisplayList(Bus& bus) noexcept;
    uint16_t scanline = 0;
    uint16_t remainder = 0;
    uint8_t nmiStatus = 0;
    uint16_t listPC = 0, screenAddress = 0;
    uint8_t activeMode = 0, activeRow = 0, lineHeight = 0, lineBytes = 0;
    bool activeHScroll = false, activeVScroll = false;
    std::array<uint8_t,48> charCache{};
    bool charCacheValid=false;
    uint32_t dmaFraction=0;
    uint64_t dmaStolenTotal=0;
    bool dli = false, waitingVblank = false, wsyncRequested = false, listStarted = false;
    // Scanline-level display-list simulation; DMA bus stealing and precise scroll timing pending.

};
struct Gtia {
    // Write-only GTIA graphics/colour registers are separate from read-only
    // collision registers (hardware maps both into the same CPU addresses).
    std::array<uint8_t, 32> registers{};
    std::array<uint8_t, 16> collisions{};
    std::array<uint8_t, 4> triggerLatch{};
    void reset() noexcept { registers.fill(0); collisions.fill(0); triggerLatch.fill(1); }
    void observeTriggers(const std::array<bool,21>& buttons) noexcept;
    void fetchPlayerMissile(uint16_t scanline, const Bus& bus) noexcept;
    void compositeScanline(uint16_t scanline, Bus& bus) noexcept;
};
struct Pokey {
    std::array<uint8_t, 16> registers{};
    void reset() noexcept;
    void write(uint8_t reg, uint8_t value) noexcept;
    void advance(uint32_t cpuCycles) noexcept;
    uint8_t randByte() const noexcept { return !(registers[15]&3) ? 0xffu : (registers[8]&0x80) ? static_cast<uint8_t>(poly9) : static_cast<uint8_t>(poly17 >> 8); }
    bool irqActive() const noexcept { return (static_cast<uint8_t>(~irqStatus) & irqEnable) != 0; }
    uint8_t irqStatus=0xff, irqEnable=0;
    // 5200 keypad scan code remains latched after key release. IRQST is
    // active-low: bit 6 keypad, bit 7 top trigger/BREAK.
    uint8_t keyCode=0xff;
    uint8_t skStatus=0xff;
    int activeKey=-1;
    bool topTrigger=false;
    void observeKeypad(const std::array<bool,21>& buttons) noexcept;
    std::array<uint32_t,4> timerRemaining{};
    std::array<uint64_t,4> timerEvents{};
    uint32_t randomState = 0x1ffff;
    // Atari paddle scanning is a timed operation started by POTGO.
    std::array<uint8_t,8> potValues{};
    std::array<uint8_t,8> potTargets{};
    uint8_t allPot = 0xff; // 1 = reading still in progress
    uint16_t potScanlines = 0, potCycles = 0;
    bool potScanning = false;
    void startPotScan(const std::array<bool,21>& buttons, bool enabled) noexcept;
    uint8_t readPot(unsigned index) const noexcept { return index<8 ? potValues[index] : 0xff; }
    static constexpr uint32_t SampleRate = 44100;
    size_t drainAudio(int16_t* out, size_t capacity) noexcept;
    // CP10: a single clock domain drives IRQ, waveform edges and PCM sampling.
    // Channel output is latched on divider underflow; filters sample on 3/4.
    std::array<uint8_t,4> soundOutput{};
    std::array<uint8_t,2> filterSample{};
    uint32_t poly4=0x0f, poly5=0x1f, poly9=0x1ff, poly17=0x1ffff;
    // Exact repeat lengths of the independent polynomial sequences. This
    // allows timebase advance without evaluating all four LFSRs every cycle.
    std::array<uint32_t,4> polyPhases{};
    // Serial I/O is not wired to an external device yet. TX timing, holding
    // register, shift bits, and serial IRQ flags are modeled in the core.
    bool serialHoldingFull=false, serialTransmitting=false, serialOutLevel=true;
    uint8_t serialHolding=0, serialFrameIndex=0;
    uint16_t serialFrame=0;
    uint32_t serialCountdown=0;
    uint64_t serialFramesCompleted=0;
    uint8_t serialInput=0xff;
    void receiveSerialByte(uint8_t value, bool validStopBit=true) noexcept;

    uint64_t masterCycles=0;
    bool timersStarted=false;
    // STIMER takes four master-clock ticks before the counter reload.
    // Track it separately so timing is deterministic across advance() chunks.
    uint8_t stimerDelay=0;
    // CP19: two shared, free-running slow clock sources. These represent
    // the effective timer pulse phases (including timer IRQ propagation),
    // not independent phase counters associated with individual channels.
    // The first pulses after leaving SKCTL INIT are 24 and 83 clocks later;
    // subsequent pulses repeat at the NTSC /28 and /114 rates.
    uint32_t slow64UntilPulse=0, slow15UntilPulse=0;
    // Sample fractional phase (NTSC CPU clock domain, not per-instruction oscillator).
    uint64_t sampleClock=0;
    // Integrated rectangular waveform across the output sample interval.
    // Avoids severe high-frequency aliasing from single-point decimation.
    int16_t currentMix=0;
    int64_t sampleIntegral=0;
    uint32_t integratedTicks=0;
    std::deque<int16_t> audioQueue;

    // 16-bit joins and 15/64 kHz base divisions supported at functional level;
    // crystal clock phase, carry propagation and IRQ pipeline still approximate.
private:
    static uint32_t shiftPoly(uint32_t state,unsigned width,unsigned tap) noexcept;
    void advancePolynomials(uint32_t cycles) noexcept;
    void startSerialFrame() noexcept;
    void serialBitEvent() noexcept;
    void timerPulse(unsigned channel) noexcept;
    int16_t instantaneousSample() const noexcept;
    void queueSample() noexcept;
    uint32_t period(unsigned channel) const noexcept;
    bool usesSlowClock(unsigned channel, uint8_t ctl) const noexcept;
    uint32_t alignedTimerPeriod(unsigned channel) const noexcept;
};

class Bus {
public:
    static constexpr size_t RamSize = 16384;
    static constexpr size_t BiosSize = 2048;
    void installBios(const std::vector<uint8_t>& bytes);
    enum class CartridgeType : uint8_t { Raw4K, Raw8K, OneChip16K, TwoChip16K, Standard32K, BountyBob40K, Unsupported };
    void installCartridge(const std::vector<uint8_t>& bytes, CartridgeType type = CartridgeType::Unsupported);
    CartridgeType cartridgeType() const noexcept { return cartType_; }
    bool cartridgeExecutable() const noexcept { return !cartridge_.empty() && cartType_ != CartridgeType::Unsupported; }
    void reset();
    void setButton(size_t index, bool pressed) noexcept;
    uint8_t read(uint16_t address) const noexcept;
    void write(uint16_t address, uint8_t value) noexcept;
    bool hasBios() const noexcept { return biosLoaded_; }
    const std::vector<uint8_t>& cartridge() const noexcept { return cartridge_; }
    Cpu6502C cpu;
    std::array<bool, 21> buttons{};
    Antic antic;
    Gtia gtia;
    Pokey pokey;
    Video video;
private:
    std::array<uint8_t, RamSize> ram_{};
    std::array<uint8_t, BiosSize> bios_{};
    std::vector<uint8_t> cartridge_;
    CartridgeType cartType_ = CartridgeType::Unsupported;
    mutable uint8_t bobLowBank_ = 0, bobHighBank_ = 4;
    bool biosLoaded_ = false;
};

// Portable core and file-management wrapper. Emulation is pre-alpha.
class System {
public:
    explicit System(std::filesystem::path dataDirectory = defaultDataDirectory());
    static std::filesystem::path defaultDataDirectory();
    std::filesystem::path installedBiosPath() const;
    Result importBios(const std::filesystem::path& selectedFile);
    Result loadInstalledBios();
    Result loadCartridge(const std::filesystem::path& selectedFile);
    Result reset();
    void pause(bool requested) noexcept { paused_ = requested; }
    bool paused() const noexcept { return paused_; }
    bool hasBios() const noexcept { return bus_.hasBios(); }
    bool hasCartridge() const noexcept { return !bus_.cartridge().empty(); }
    const std::filesystem::path& cartridgePath() const noexcept { return cartridgePath_; }
    const Bus& bus() const noexcept { return bus_; }
    // Advances an approximate frame budget; video/audio are not hardware-accurate.
    bool runFrame() noexcept;
    uint32_t stepInstruction() noexcept;
    uint64_t frameCount() const noexcept { return frames_; }
    void setButton(size_t index, bool pressed) noexcept { bus_.setButton(index, pressed); }
    uint8_t peek(uint16_t address) const noexcept { return bus_.read(address); }
    const Video& video() const noexcept { return bus_.video; }
    size_t drainAudio(int16_t* output,size_t samples) noexcept { return bus_.pokey.drainAudio(output,samples); }
private:
    std::filesystem::path dataDirectory_;
    std::filesystem::path cartridgePath_;
    Bus bus_;
    bool paused_ = false;
    uint64_t frames_ = 0;
    uint32_t frameOverrun_ = 0; // carry instruction-boundary overshoot to next NTSC frame
};

} // namespace cipher5200

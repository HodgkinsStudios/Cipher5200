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
    // Hires data and GTIA special-mode input are separate from collision IDs.
    std::array<uint8_t, Width> hiresMask{}, specialCode{};
    void clear() noexcept { pixels.fill(0xff000000u); playfieldMask.fill(0); hiresMask.fill(0); specialCode.fill(0xff); }
    void drawScanline(uint16_t scanline, uint8_t mode, uint16_t screenAddress,
                      uint8_t row, const Bus& bus, uint8_t dmaWidth=2, int horizontalScroll=0, unsigned first=0, unsigned last=Width,
                      const std::array<uint8_t,32>* raster=nullptr) noexcept;
};

struct Antic {
    std::array<uint8_t, 16> registers{};
    void reset() {
        registers.fill(0); scanline = 0; remainder = 0; nmiStatus = 0;
        listPC = 0; screenAddress = 0; activeMode = 0; activeRow = 0; rowStart=0;
        lineHeight = 0; lineBytes = 0; dli = false; waitingVblank = false;
        wsyncRequested = false; listStarted = false; activeHScroll=false; activeVScroll=false;
        charCache.fill(0); glyphCache.fill(0); glyphFetched.fill(false); charCacheValid=false; dmaStolenTotal=0;
        scanlinePrepared=false; drawEnabled=false; lineNmi=0; displayListFetches=0; dlInstruction=dlAddressLow=0; lineDmaSlots=9; dmaMask.fill(0); dmaIndex.fill(0); rasterX=0; rasterInitialized=false; rasterEventCount=0;
    }
    void advance(uint32_t wallCycles, Bus& bus) noexcept;
    // Normal-mode per-slot DMA arbitration; scanline-latched registers/data.
    uint32_t advanceCpu(uint32_t cpuCycles, Bus& bus) noexcept;
    void buildDmaMask() noexcept;
    void performDmaSlot(unsigned slot, Bus& bus) noexcept;
    void prepareScanline(Bus& bus) noexcept;
    void renderScanline(Bus& bus) noexcept;
    void syncRaster(Bus& bus) noexcept;
    void renderTo(Bus& bus,unsigned end) noexcept;
    void rasterWrite(Bus& bus,uint8_t reg,uint8_t value) noexcept;
    void renderSpan(Bus& bus,unsigned end) noexcept;
    void finishScanline(Bus& bus) noexcept;
    void fetchDisplayList(Bus& bus, unsigned slot) noexcept;
    void decodeDisplayInstruction(uint8_t instruction) noexcept;
    uint16_t scanline = 0;
    uint16_t remainder = 0;
    uint8_t nmiStatus = 0;
    uint16_t listPC = 0, screenAddress = 0;
    uint8_t activeMode = 0, activeRow = 0, rowStart=0, lineHeight = 0, lineBytes = 0;
    bool activeHScroll = false, activeVScroll = false;
    std::array<uint8_t,48> charCache{}, glyphCache{};
    std::array<bool,48> glyphFetched{};
    bool charCacheValid=false;
    bool scanlinePrepared=false, drawEnabled=false;
    uint8_t lineNmi=0, displayListFetches=0, lineDmaSlots=9;
    uint8_t dlInstruction=0, dlAddressLow=0;
    unsigned rasterX=0;
    bool rasterInitialized=false;
    struct RasterEvent { unsigned x; uint8_t reg, value, mask; };
    unsigned rasterEventCount=0;
    std::array<RasterEvent,64> rasterEvents{};
    std::array<uint8_t,32> rasterRegisters{};
    void queueRasterEvent(int x,uint8_t reg,uint8_t value,uint8_t mask) noexcept;
    enum DmaKind : uint8_t { Refresh=1, DisplayList=2, PlayerMissile=4, Playfield=8, Glyph=16 };
    std::array<uint8_t,114> dmaMask{}, dmaIndex{};
    uint64_t dmaStolenTotal=0;
    bool dli = false, waitingVblank = false, wsyncRequested = false, listStarted = false;
    // Normal playfield/glyph/P-M fetches use their assigned slots. DL decode and raster output still use batch processing.

};
struct Gtia {
    // Write-only GTIA graphics/colour registers are separate from read-only
    // collision registers (hardware maps both into the same CPU addresses).
    std::array<uint8_t, 32> registers{};
    std::array<uint8_t, 16> collisions{};
    std::array<uint8_t, 4> triggerLatch{};
    struct SpriteShift { uint8_t data=0, bitsLeft=0, phase=0; };
    std::array<SpriteShift,8> spriteShift{};
    void reset() noexcept { registers.fill(0); collisions.fill(0); triggerLatch.fill(1); spriteShift.fill({}); }
    void observeTriggers(const std::array<bool,4>& triggers) noexcept;
    void fetchPlayerMissile(uint16_t scanline, const Bus& bus) noexcept;
    void fetchPlayerMissileSlot(uint16_t scanline, unsigned slot, const Bus& bus) noexcept;
    void compositeScanline(uint16_t scanline, Bus& bus,unsigned first=0,unsigned last=Video::Width,
                           const std::array<uint8_t,32>* raster=nullptr) noexcept;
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
    std::array<bool,21> keypadPins{};
    uint8_t keyboardCounter=0, keyboardCompare=0, keyboardState=0;
    bool topTrigger=false, controlLatch=false;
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
    void startPotScanTargets(const std::array<uint8_t,8>& targets) noexcept;
    uint8_t readPot(unsigned index) const noexcept { return index<8 ? potValues[index] : 0xff; }
    static constexpr uint32_t SampleRate = 44100;
    size_t drainAudio(int16_t* out, size_t capacity) noexcept;
    // Host-only output channel selection; never changes clocks or registers.
    uint8_t outputMask=15;
    void setOutputMask(uint8_t mask) noexcept { outputMask=mask&15; currentMix=instantaneousSample(); }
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
    void keyboardScanTick() noexcept;
    void potTick(uint32_t count) noexcept;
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
    enum class CartridgeType : uint8_t { Raw4K, Raw8K, OneChip16K, TwoChip16K, Standard32K, BountyBob40K, Unsupported, SuperCart };
    void installCartridge(const std::vector<uint8_t>& bytes, CartridgeType type = CartridgeType::Unsupported);
    CartridgeType cartridgeType() const noexcept { return cartType_; }
    bool cartridgeExecutable() const noexcept { return !cartridge_.empty() && cartType_ != CartridgeType::Unsupported; }
    void reset();
    void setButton(size_t index, bool pressed) noexcept;
    void setPortButton(unsigned port, size_t index, bool pressed) noexcept;
    void setPortConnected(unsigned port, bool connected) noexcept;
    void setAnalog(unsigned port, unsigned axis, int16_t value) noexcept;
    uint8_t read(uint16_t address) const noexcept;
    uint8_t peek(uint16_t address) const noexcept;
    void refreshKeypad() noexcept;
    void refreshTriggers() noexcept;
    void startPotScan() noexcept;
    const std::array<bool,21>& portButtons(unsigned port) const noexcept;
    void write(uint16_t address, uint8_t value) noexcept;
    // CPU transactions are distinct from ANTIC DMA and debugger reads.
    // During integrated execution, each bus access advances the shared clock.
    uint8_t cpuRead(uint16_t address) noexcept {
        if (cpuTimingActive_) clockCpuAccess(false,address);
        return read(address);
    }
    void cpuWrite(uint16_t address,uint8_t value) noexcept {
        if (cpuTimingActive_) clockCpuAccess(true);
        write(address,value);
    }
    void beginCpuTiming() noexcept { cpuTimingActive_=true; cpuElapsed_=0; cpuAccessCount_=0; }
    uint32_t finishCpuTiming(uint32_t executed) noexcept;
    bool hasBios() const noexcept { return biosLoaded_; }
    const std::vector<uint8_t>& cartridge() const noexcept { return cartridge_; }
    Cpu6502C cpu;
    std::array<bool, 21> buttons{};
    Antic antic;
    Gtia gtia;
    Pokey pokey;
    Video video;
private:
    void clockCpuAccess(bool write,uint16_t address=0) noexcept;
    void drainWsync() noexcept;
    void advancePeripherals(uint32_t wall) noexcept;
    bool cpuTimingActive_=false;
    uint32_t cpuElapsed_=0, cpuAccessCount_=0;
    std::array<std::array<bool,21>,3> extraButtons_{};
    std::array<bool,4> connected_{{true,false,false,false}};
    std::array<std::array<int16_t,2>,4> analog_{};
    std::array<uint8_t, RamSize> ram_{};
    std::array<uint8_t, BiosSize> bios_{};
    std::vector<uint8_t> cartridge_;
    CartridgeType cartType_ = CartridgeType::Unsupported;
    mutable uint8_t bobLowBank_ = 0, bobHighBank_ = 4, superBank_=0;
    void selectSuperBank(uint16_t address) const noexcept;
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
    void setPortButton(unsigned port, size_t index, bool pressed) noexcept { bus_.setPortButton(port,index,pressed); }
    void setPortConnected(unsigned port, bool connected) noexcept { bus_.setPortConnected(port,connected); }
    void setAnalog(unsigned port, unsigned axis, int16_t value) noexcept { bus_.setAnalog(port,axis,value); }
    uint8_t peek(uint16_t address) const noexcept { return bus_.peek(address); }
    const Video& video() const noexcept { return bus_.video; }
    size_t drainAudio(int16_t* output,size_t samples) noexcept { return bus_.pokey.drainAudio(output,samples); }
    void setAudioMask(uint8_t mask) noexcept { bus_.pokey.setOutputMask(mask); }
    bool writeRam(uint16_t address,uint8_t value) noexcept { if(address>=Bus::RamSize)return false; bus_.write(address,value); return true; }
private:
    std::filesystem::path dataDirectory_;
    std::filesystem::path cartridgePath_;
    Bus bus_;
    bool paused_ = false;
    uint64_t frames_ = 0;
    uint32_t frameOverrun_ = 0; // carry instruction-boundary overshoot to next NTSC frame
};

} // namespace cipher5200

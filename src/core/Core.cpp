#include "Cipher5200/Core.hpp"
#include <cassert>
#include "ZipRom.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <cstring>
#include <iterator>
#include <system_error>
#include <utility>

namespace cipher5200 {
namespace fs = std::filesystem;
namespace {
Result readBinary(const fs::path& path, std::vector<uint8_t>& result) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) return Result::failure("Unable to open file: " + path.string());
    const auto count = file.tellg();
    if (count < 0 || count > 4 * 1024 * 1024) return Result::failure("File is empty or exceeds the 4 MiB safety limit.");
    result.resize(static_cast<size_t>(count));
    file.seekg(0);
    if (!result.empty() && !file.read(reinterpret_cast<char*>(result.data()), count))
        return Result::failure("Unable to read the complete file.");
    return Result::success();
}
} // namespace

void Bus::installBios(const std::vector<uint8_t>& bytes) {
    if (bytes.size() != BiosSize) return;
    std::copy(bytes.begin(), bytes.end(), bios_.begin());
    biosLoaded_ = true;
}
void Bus::installCartridge(const std::vector<uint8_t>& bytes, CartridgeType type) {
    cartridge_ = bytes;
    if (type == CartridgeType::Unsupported) {
        switch (bytes.size()) {
            case 4096: type=CartridgeType::Raw4K; break;
            case 8192: type=CartridgeType::Raw8K; break;
            case 16384: {
                // Unheadered 5200 16K images can be either one chip ($8000-BFFF)
                // or two 8K chips mirrored in $4000-7FFF / $8000-BFFF.
                // Both expose the initial entry vector at $BFFE-FFFF; distinguish
                // unambiguous lower-window vectors without guessing file names.
                const uint16_t entry=static_cast<uint16_t>(bytes[16382] | (uint16_t(bytes[16383])<<8));
                // Some unheadered 16 KiB games store separate 8 KiB chips:
                // first bank at $4000-$5FFF, second at $8000-$9FFF, mirrored
                // through $BFFF. Their reset entry can be *above* $8000.
                // In that case compare entry opcodes for BOTH possible layouts.
                // Pac-Man and RealSports Soccer, for instance, have $FF in the
                // one-chip entry slot but SEI ($78) in the two-chip entry slot.
                // Restrict auto-detection to unambiguous startup signatures;
                // otherwise preserve the CP08 one-chip default.
                bool twoChip=(entry>=0x4000 && entry<0x8000) &&
                    Cpu6502C::isOfficialOpcode(bytes[(entry-0x4000)&0x1fff]) &&
                    bytes[(entry-0x4000)&0x1fff]!=0x00;
                if (!twoChip && entry>=0x8000 && entry<0xa000) {
                    const uint8_t one=bytes[entry-0x8000];
                    const uint8_t two=bytes[0x2000+(entry&0x1fff)];
                    const bool oneValid=Cpu6502C::isOfficialOpcode(one) && one!=0x00;
                    const bool twoValid=Cpu6502C::isOfficialOpcode(two) && two!=0x00;
                    // Raw format lacks a mapper tag. When both candidates decode,
                    // prefer an interrupt-masked startup sequence (SEI) over
                    // an unrelated entry opcode; explicit CART IDs override.
                    if (twoValid && (!oneValid || (two==0x78 && one!=0x78))) twoChip=true;
                }
                type=twoChip ? CartridgeType::TwoChip16K : CartridgeType::OneChip16K;
                break;
            }
            case 32768: type=CartridgeType::Standard32K; break;
            // Without a CART header, 40K is distinguishable from standard cartridges.
            case 40960: type=CartridgeType::BountyBob40K; break;
            case 65536: case 131072: case 262144: case 524288: type=CartridgeType::SuperCart; break;
            default: type=CartridgeType::Unsupported; break;
        }
    }
    const size_t size=bytes.size();
    const bool valid = (type==CartridgeType::Raw4K && size==4096) ||
        (type==CartridgeType::Raw8K && size==8192) ||
        ((type==CartridgeType::OneChip16K || type==CartridgeType::TwoChip16K) && size==16384) ||
        (type==CartridgeType::Standard32K && size==32768) ||
        (type==CartridgeType::BountyBob40K && size==40960) ||
        (type==CartridgeType::SuperCart && (size==65536 || size==131072 || size==262144 || size==524288));
    cartType_ = valid ? type : CartridgeType::Unsupported;
    bobLowBank_=0; bobHighBank_=4;
    superBank_=cartType_==CartridgeType::SuperCart ? static_cast<uint8_t>(cartridge_.size()/32768-1) : 0;
}
const std::array<bool,21>& Bus::portButtons(unsigned port) const noexcept {
    static const std::array<bool,21> disconnected{};
    if (port>=4 || !connected_[port]) return disconnected;
    return port==0 ? buttons : extraButtons_[port-1];
}
void Bus::setButton(size_t index, bool pressed) noexcept { setPortButton(0,index,pressed); }
void Bus::setPortButton(unsigned port, size_t index, bool pressed) noexcept {
    if (port>=4 || index>=buttons.size()) return;
    auto& key=(port==0 ? buttons : extraButtons_[port-1])[index];
    if (key==pressed) return;
    key=pressed;
    refreshTriggers(); refreshKeypad();
}
void Bus::setPortConnected(unsigned port, bool connected) noexcept {
    if (port>=4) return;
    connected_[port]=connected;
    if (!connected) {
        (port==0 ? buttons : extraButtons_[port-1]).fill(false);
        analog_[port].fill(0);
    }
    refreshTriggers(); refreshKeypad();
}
void Bus::setAnalog(unsigned port, unsigned axis, int16_t value) noexcept {
    if (port<4 && axis<2 && connected_[port]) analog_[port][axis]=value;
}
void Bus::refreshTriggers() noexcept {
    std::array<bool,4> triggers{};
    for (unsigned i=0;i<4;++i) triggers[i]=portButtons(i)[4];
    gtia.observeTriggers(triggers);
}
void Bus::refreshKeypad() noexcept {
    pokey.observeKeypad(portButtons(gtia.registers[0x1f]&3));
    cpu.setIrq(pokey.irqActive());
}
void Bus::startPotScan() noexcept {
    std::array<uint8_t,8> targets{}; targets.fill(228);
    if (gtia.registers[0x1f]&4) for (unsigned port=0;port<4;++port) {
        if (!connected_[port]) continue;
        const auto& keys=portButtons(port);
        for (unsigned axis=0;axis<2;++axis) {
            const unsigned negative=axis==0?2:0, positive=negative+1;
            int value=analog_[port][axis];
            if (keys[negative] != keys[positive]) value=keys[negative]?-32768:32767;
            // Center at 112, with full documented 5200 POT range 1..228.
            // Asymmetric spans preserve neutral and both endpoint readings.
            targets[port*2+axis]=static_cast<uint8_t>(112 + (value*(value<0?111:116))/(value<0?32768:32767));
        }
    }
    pokey.startPotScanTargets(targets);
}
void Bus::reset() {
    ram_.fill(0);
    buttons.fill(false);
    for (auto& state:extraButtons_) state.fill(false);
    for (auto& state:analog_) state.fill(0);
    bobLowBank_=0; bobHighBank_=4;
    superBank_=cartType_==CartridgeType::SuperCart ? static_cast<uint8_t>(cartridge_.size()/32768-1) : 0;
    cpu.resetState();
    cpuTimingActive_=false;cpuElapsed_=0;cpuAccessCount_=0;
    antic.reset(); gtia.reset(); pokey.reset(); video.clear();
    if (biosLoaded_) cpu.pc = static_cast<uint16_t>(read(0xFFFC) | (uint16_t(read(0xFFFD)) << 8));
}
uint8_t Bus::peek(uint16_t address) const noexcept {
    if (cartType_==CartridgeType::BountyBob40K && address>=0x4000 && address<0x6000)
        return cartridge_[size_t(address<0x5000?bobLowBank_:bobHighBank_)*4096+(address&0xfff)];
    if (cartType_==CartridgeType::SuperCart && address>=0x4000 && address<=0xbfff)
        return cartridge_[size_t(superBank_)*32768+(address-0x4000)];
    return read(address);
}
void Bus::selectSuperBank(uint16_t address) const noexcept {
    if (address<0xbfc0 || address>0xbfff) return;
    const auto mask=static_cast<uint8_t>(cartridge_.size()/32768-1);
    if (address>=0xbfe0) superBank_=mask;
    else if (address>=0xbfd0) superBank_=static_cast<uint8_t>((superBank_&12)|((address>>2)&3));
    else superBank_=static_cast<uint8_t>((superBank_&3)|(((address>>2)&3)<<2));
    superBank_ &= mask;
}
uint8_t Bus::read(uint16_t address) const noexcept {
    if (address < 0x4000) return ram_[address];
    if (address >= 0x4000 && address <= 0xBFFF) {
        const auto index=static_cast<size_t>(address-0x4000);
        switch (cartType_) {
            case CartridgeType::Raw4K:
                return address>=0x8000 ? cartridge_[(address-0x8000)&0x0fff] : 0xff;
            case CartridgeType::Raw8K:
                return address>=0x8000 ? cartridge_[(address-0x8000)&0x1fff] : 0xff;
            case CartridgeType::OneChip16K:
                return address>=0x8000 ? cartridge_[address-0x8000] : 0xff;
            case CartridgeType::TwoChip16K:
                return cartridge_[(index < 16384 ? 0 : 8192)+(index&8191)];
            case CartridgeType::Standard32K:
                return cartridge_[index];
            case CartridgeType::SuperCart:
                selectSuperBank(address);
                return cartridge_[size_t(superBank_)*32768+index];
            case CartridgeType::BountyBob40K:
                // Bounty Bob switches on *reads* of these hardware hotspots.
                if (address>=0x4ff6 && address<=0x4ff9) bobLowBank_=static_cast<uint8_t>(address-0x4ff6);
                if (address>=0x5ff6 && address<=0x5ff9) bobHighBank_=static_cast<uint8_t>(address-0x5ff6+4);
                if (address<0x5000) return cartridge_[size_t(bobLowBank_)*4096+(address&0xfff)];
                if (address<0x6000) return cartridge_[size_t(bobHighBank_)*4096+(address&0xfff)];
                if (address>=0x8000) return cartridge_[32768+(address&0x1fff)];
                return 0xff;
            default: return 0xff;
        }
    }
    if (address >= 0xC000 && address <= 0xCFFF) {
        const uint8_t r=static_cast<uint8_t>(address & 0x1F);
        if (r <= 0x0F) return gtia.collisions[r];
        if (r >= 0x10 && r <= 0x13) {
            const uint8_t trigger = portButtons(r-0x10)[4] ? 0 : 1;
            return (gtia.registers[0x1D] & 4) ? static_cast<uint8_t>(trigger & gtia.triggerLatch[r-0x10]) : trigger;
        }
        if (r == 0x14) return 0x0f; // NTSC GTIA PAL register (PAL would return 0x01)
        if (r == 0x1F) return 0xFF; // No Atari keyboard/console switches on 5200
        return 0x0F; // write-only GTIA address readback approximation
    }
    if (address >= 0xD400 && address <= 0xD4FF) {
        const uint8_t r=static_cast<uint8_t>(address & 0x0F);
        if (r==0x0B) return static_cast<uint8_t>(((antic.scanline+(antic.remainder>=100?1:0))%262)>>1); // VCOUNT
        if (r==0x0F) return static_cast<uint8_t>(antic.nmiStatus | 0x1f); // NMIST: low five bits read high
        return 0xFF;
    }
    if (address >= 0xE800 && address <= 0xEFFF) {
        const uint8_t r=static_cast<uint8_t>(address & 0x0F);
        if (r==0x09) return pokey.keyCode;
        if (r<=7) return pokey.readPot(r);
        if (r==8) return pokey.allPot;
        if (r==0x0A) return pokey.randByte(); // evolving deterministic RNG; phase not hardware exact
        if (r==0x0d) return pokey.serialInput; // SERIN, expansion port not connected
        if (r==0x0E) return pokey.irqStatus; // active-low interrupt status
        if (r==0x0F) return pokey.skStatus; // active-low key status
        return 0xFF;
    }
    if (address >= 0xF800 && biosLoaded_) return bios_[address - 0xF800];
    return 0xFF;
}
void Bus::write(uint16_t address, uint8_t value) noexcept {
    // Bounty Bob switches banks on an access to the hot spots, including
    // writes. The cartridge ROM itself remains read-only.
    if (cartType_==CartridgeType::BountyBob40K) {
        if (address>=0x4ff6 && address<=0x4ff9) bobLowBank_=static_cast<uint8_t>(address-0x4ff6);
        if (address>=0x5ff6 && address<=0x5ff9) bobHighBank_=static_cast<uint8_t>(address-0x5ff6+4);
    }
    if (address < 0x4000) ram_[address] = value;
    else if (address >= 0xC000 && address <= 0xCFFF) {
        const auto reg=static_cast<uint8_t>(address&0x1F);
        if (reg==0x1E) {antic.syncRaster(*this);gtia.collisions.fill(0);} // HITCLR (write-only)
        else {
            // Ordinary GTIA color registers physically omit luminance bit zero.
            // GTIA 9 still produces 16 luminances directly from pixel data.
            const auto stored=static_cast<uint8_t>(reg>=0x12 && reg<=0x1a?value&0xfe:value);
            antic.rasterWrite(*this,reg,stored);
            gtia.registers[reg]=stored;
            if (reg==0x1D) refreshTriggers();
            if (reg==0x1F) refreshKeypad();
        }
    }
    else if (address >= 0xD400 && address <= 0xD4FF) {
        const uint8_t r=static_cast<uint8_t>(address&0x0F);
        if (r==0 || r==1 || r==4) antic.syncRaster(*this);
        if (r==0x0F) antic.nmiStatus=0; // NMIRES
        else if (r==0x0A) antic.wsyncRequested=true; // WSYNC (CPU wait until scanline boundary)
        else {
            antic.registers[r] = value;
            // DLIST writes update the live pointer; JVB already loads its
            // own destination and the next frame must not overwrite it.
            if (r==2) antic.listPC=static_cast<uint16_t>((antic.listPC&0xff00)|value);
            if (r==3) antic.listPC=static_cast<uint16_t>((antic.listPC&0x00ff)|(uint16_t(value)<<8));
        }
    }
    else if (address >= 0xE800 && address <= 0xEFFF) {
        const auto reg=static_cast<uint8_t>(address&0x0f);
        pokey.write(reg,value);
        if (reg==0x0b) startPotScan();
        cpu.setIrq(pokey.irqActive());
    }
}

fs::path System::defaultDataDirectory() {
    if (const char* home = std::getenv("HOME"); home && *home)
        return fs::path(home) / ".local/share/HodgkinsStudios/Cipher5200";
    return fs::current_path() / "Cipher5200_user_data";
}
System::System(fs::path dataDirectory) : dataDirectory_(std::move(dataDirectory)) {
    (void)loadInstalledBios();
}
fs::path System::installedBiosPath() const { return dataDirectory_ / "bios/atari5200.rom"; }
Result System::loadInstalledBios() {
    const auto path = installedBiosPath();
    if (!fs::exists(path)) return Result::failure("Atari 5200 BIOS is not installed. Use File > Load 5200 BIOS.");
    std::vector<uint8_t> bytes;
    auto result = readBinary(path, bytes);
    if (!result) return result;
    if (bytes.size() != Bus::BiosSize)
        return Result::failure("Invalid Atari 5200 BIOS: expected exactly 2,048 bytes (2 KiB).");
    bus_.installBios(bytes);
    return Result::success("Atari 5200 BIOS loaded.");
}
Result System::importBios(const fs::path& selectedFile) {
    std::vector<uint8_t> bytes;
    auto result = readBinary(selectedFile, bytes);
    if (!result) return result;
    if (bytes.size() != Bus::BiosSize)
        return Result::failure("The selected file is not a 2 KiB Atari 5200 BIOS. Please choose a 2,048-byte BIOS image.");
    const auto target = installedBiosPath();
    std::error_code error;
    fs::create_directories(target.parent_path(), error);
    if (error) return Result::failure("Cannot create the persistent BIOS directory: " + error.message());
    const auto temporary = target.string() + ".tmp";
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        if (!file || !file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) {
            fs::remove(temporary, error);
            return Result::failure("Cannot copy BIOS into the application data folder.");
        }
        file.close();
        if (!file) { fs::remove(temporary, error); return Result::failure("Failed to flush BIOS copy."); }
    }
    fs::rename(temporary, target, error);
    if (error) {
        fs::remove(temporary);
        return Result::failure("Cannot finalize the BIOS copy: " + error.message());
    }
    bus_.installBios(bytes);
    if (hasCartridge()) { bus_.reset(); frames_ = 0; frameOverrun_ = 0; }
    return Result::success("BIOS copied to " + target.string());
}
Result System::loadCartridge(const fs::path& selectedFile) {
    if (!hasBios()) return Result::failure("Please load an Atari 5200 BIOS first (File > Load 5200 BIOS). Games require a BIOS.");
    std::vector<uint8_t> bytes;
    // ZIP detection is based on both the requested extension and file magic;
    // all decompression occurs in memory, with no temporary ROM files.
    std::string embeddedName;
    std::string extension=selectedFile.extension().string();
    std::transform(extension.begin(),extension.end(),extension.begin(),
        [](unsigned char c){return static_cast<char>(std::tolower(c));});
    std::ifstream probe(selectedFile,std::ios::binary);
    char magic[4]{};
    if (probe) probe.read(magic,4);
    const bool zip = extension==".zip" || (probe.gcount()==4 &&
        magic[0]=='P' && magic[1]=='K' &&
        (static_cast<unsigned char>(magic[2])==3 || static_cast<unsigned char>(magic[2])==5) &&
        (static_cast<unsigned char>(magic[3])==4 || static_cast<unsigned char>(magic[3])==6));
    auto result = zip ? loadZippedCartridge(selectedFile,bytes,embeddedName)
                      : readBinary(selectedFile,bytes);
    if (!result) return result;
    Bus::CartridgeType type=Bus::CartridgeType::Unsupported;
    size_t superExpected=0;
    if (bytes.size()>=16 && std::memcmp(bytes.data(),"CART",4)==0) {
        const uint32_t id=(uint32_t(bytes[4])<<24)|(uint32_t(bytes[5])<<16)|
            (uint32_t(bytes[6])<<8)|bytes[7];
        switch (id) {
            case 4: type=Bus::CartridgeType::Standard32K; break;
            case 6: type=Bus::CartridgeType::TwoChip16K; break;
            case 7: type=Bus::CartridgeType::BountyBob40K; break;
            case 16: type=Bus::CartridgeType::OneChip16K; break;
            case 19: type=Bus::CartridgeType::Raw8K; break;
            case 20: type=Bus::CartridgeType::Raw4K; break;
            case 71: case 72: case 73: case 74:
                type=Bus::CartridgeType::SuperCart; superExpected=size_t(65536)<<(id-71); break;
            default: return Result::failure("Unsupported Atari CART cartridge type " + std::to_string(id) + ".");
        }
        const uint32_t checksum=(uint32_t(bytes[8])<<24)|(uint32_t(bytes[9])<<16)|
            (uint32_t(bytes[10])<<8)|bytes[11];
        uint32_t actual=0;
        for (size_t i=16;i<bytes.size();++i) actual+=bytes[i];
        if (checksum!=actual) return Result::failure("Atari CART checksum mismatch.");
        bytes.erase(bytes.begin(),bytes.begin()+16);
    } else if (bytes.size()>=4 && std::memcmp(bytes.data(),"CART",4)==0)
        return Result::failure("Truncated Atari CART cartridge header.");
    constexpr std::array<size_t, 9> supportedSizes={4096,8192,16384,32768,40960,65536,131072,262144,524288};
    if (std::find(supportedSizes.begin(), supportedSizes.end(), bytes.size())==supportedSizes.end())
        return Result::failure("Unsupported cartridge size: expected a 4/8/16/32/40/64/128/256/512 KiB ROM.");
    if (type!=Bus::CartridgeType::Unsupported) {
        const size_t expected=type==Bus::CartridgeType::SuperCart?superExpected:
            type==Bus::CartridgeType::Standard32K?32768:
            type==Bus::CartridgeType::BountyBob40K?40960:
            type==Bus::CartridgeType::Raw8K?8192:
            type==Bus::CartridgeType::Raw4K?4096:16384;
        if (bytes.size()!=expected) return Result::failure("CART header type does not match ROM data length.");
    }
    bus_.installCartridge(bytes,type);
    cartridgePath_ = selectedFile;
    bus_.reset(); frames_=0; frameOverrun_=0;
    if (!bus_.cartridgeExecutable())
        return Result::success("ROM imported for inspection only: cartridge mapper unsupported.");
    if (zip) return Result::success("ZIP ROM loaded: " + embeddedName + " (video and audio fidelity incomplete).");
    return Result::success("ROM loaded into core (video and audio fidelity incomplete).");
}
Result System::reset() {
    if (!hasBios()) return Result::failure("Load an Atari 5200 BIOS before resetting.");
    if (!hasCartridge()) return Result::failure("Load an Atari 5200 ROM before resetting.");
    bus_.reset(); frames_ = 0; frameOverrun_ = 0;
    return Result::success("Hardware reset; pre-alpha video/audio enabled, hardware accuracy incomplete.");
}
void Bus::advancePeripherals(uint32_t wall) noexcept {
    pokey.advance(wall);
    cpu.setIrq(pokey.irqActive());
    cpuElapsed_+=wall;
}
void Bus::drainWsync() noexcept {
    if (!antic.wsyncRequested) return;
    antic.wsyncRequested=false;
    const uint32_t phase=antic.remainder;
    const uint32_t stall=phase<105u?105u-phase:219u-phase;
    antic.advance(stall,*this);
    advancePeripherals(stall);
}
void Bus::clockCpuAccess(bool writeCycle,uint16_t address) noexcept {
    // RDY delays read cycles, not writes. Normal DMA slots are scheduled;
    // overlapping CPU-write/DMA data bus contention is still approximate.
    if (!writeCycle) drainWsync();
    uint32_t wall=1;
    if (writeCycle) antic.advance(1,*this);
    else wall=antic.advanceCpu(1,*this);
    advancePeripherals(wall);
    if (!writeCycle && address>=0xc000 && address<=0xcfff && (address&31)<16) antic.syncRaster(*this);
    ++cpuAccessCount_;
}
uint32_t Bus::finishCpuTiming(uint32_t executed) noexcept {
    // All supported instructions perform one bus transaction per CPU clock.
    // An invalid/JAM opcode fetch is counted as elapsed time, but the public
    // step result still reports a halt (0) to preserve diagnostic semantics.
    assert(!executed || cpuAccessCount_==executed);
    while (cpuAccessCount_<executed) clockCpuAccess(false);
    if (executed) drainWsync();
    cpuTimingActive_=false;
    cpu.cycles+=cpuElapsed_-executed;
    return executed?cpuElapsed_:0;
}
uint32_t System::stepInstruction() noexcept {
    if (!hasBios() || !hasCartridge() || paused_) return 0;
    if (!bus_.cartridgeExecutable() || bus_.cpu.halted) return 0;
    bus_.beginCpuTiming();
    const uint32_t executed=bus_.cpu.step(bus_);
    return bus_.finishCpuTiming(executed);
}
bool System::runFrame() noexcept {
    if (!hasBios() || !hasCartridge() || paused_ || bus_.cpu.halted) return false;
    if (!bus_.cartridgeExecutable()) return false;
    // Scheduler: NTSC 262 x 114 wall-clock slots with scheduled normal DMA.
    // Always return false when a bad/unsupported instruction halts the CPU.
    uint32_t consumed=0;
    constexpr uint32_t frameSlots=262u*114u;
    while (consumed+frameOverrun_ < frameSlots) {
        const auto cycles=stepInstruction();
        if (!cycles) return false;
        consumed+=cycles;
    }
    frameOverrun_=consumed+frameOverrun_-frameSlots;
    ++frames_;
    return true;
}
} // namespace cipher5200

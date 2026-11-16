#ifdef NDEBUG
#undef NDEBUG // Test assertions must remain active in Release builds
#endif
#include "Cipher5200/Core.hpp"
#include "Cipher5200/Input.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace fs = std::filesystem;
using namespace cipher5200;
static void writeFile(const fs::path& path, const std::vector<uint8_t>& data) {
    std::ofstream out(path, std::ios::binary);
    assert(out);
    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    assert(out);
}
int main() {
    // Synthetic fixtures only. No proprietary BIOS/ROM is packaged.
    const auto dir = fs::temp_directory_path() / "cipher5200_cp01_tests";
    fs::remove_all(dir);
    fs::create_directories(dir);
    {
        System system(dir / "userdata");
        assert(!system.hasBios());
        assert(!system.hasCartridge());
        assert(!system.loadCartridge(dir / "missing.a52")); // must gate BEFORE file I/O
        assert(!system.reset());
        const auto bad = dir / "bad_bios.bin";
        writeFile(bad, std::vector<uint8_t>(1024, 0));
        assert(!system.importBios(bad));
        assert(!system.hasBios());
        std::vector<uint8_t> bios(2048, 0xEA);
        bios[0x7FC] = 0x34; bios[0x7FD] = 0x12; // reset vector $1234
        const auto biosFile = dir / "bios.bin";
        writeFile(biosFile, bios);
        assert(system.importBios(biosFile));
        assert(system.hasBios());
        assert(fs::file_size(system.installedBiosPath()) == 2048);
        fs::remove(biosFile);
        std::vector<uint8_t> rom(16384, 0x5A);
        rom[0] = 0x77;
        auto romFile = dir / "test.a52";
        writeFile(romFile, rom);
        assert(system.loadCartridge(romFile));
        assert(system.hasCartridge());
        assert(system.bus().read(0x8000) == 0x77);
        assert(system.bus().read(0xBFFF) == 0x5A);
        assert(system.bus().read(0x4000) == 0xFF);
        assert(system.bus().read(0xFFFC) == 0x34);
        assert(system.bus().cpu.pc == 0x1234);
        assert(system.reset());
        // The BIOS reset vector points into empty RAM, which contains BRK.
        // No playable output is expected, but the CPU interpreter must advance.
        assert(system.stepInstruction() > 0);
        system.pause(true);
        assert(system.paused());
        system.pause(false);
        assert(!system.paused());
        std::vector<uint8_t> header(16384, 0);
        header[0]='C'; header[1]='A'; header[2]='R'; header[3]='T';
        writeFile(dir / "header.car", header);
        assert(!system.loadCartridge(dir / "header.car"));
        assert(system.bus().cartridge().size() == 16384); // failed load preserves cartridge
        writeFile(dir / "big.bin", std::vector<uint8_t>(40960, 0x9F));
        assert(system.loadCartridge(dir / "big.bin")); // recognized Bounty Bob mapper
        assert(system.bus().read(0x8000) == 0x9F); // upper 8K bank is mirrored
    }
    {
        System restored(dir / "userdata");
        assert(restored.hasBios()); // persisted BIOS still works after original is deleted
        assert(!restored.hasCartridge());
        assert(restored.bus().read(0xFFFC) == 0x34);
    }
    {
        auto original = InputConfig::defaults();
        assert(original.at(Action::BottomFire).pad.button == 0);
        assert(original.at(Action::Up).pad.axis == 1);
        const auto path = dir / "userdata/input.cfg";
        original.at(Action::Key5).key = 'z';
        original.at(Action::Key5).pad = {9, -1, 0};
        assert(original.save(path));
        auto loaded = InputConfig::defaults();
        assert(loaded.load(path));
        assert(loaded.at(Action::Key5).key == 'z');
        assert(loaded.at(Action::Key5).pad.button == 9);
        writeFile(dir / "fake_cfg", {'b','a','d'});
        assert(!loaded.load(dir / "fake_cfg"));
    }
    fs::remove_all(dir);
    std::cout << "PASS: BIOS gating / validation / persistence, ROM validation / reset / bus scaffolding, input defaults / persistence\n";
}

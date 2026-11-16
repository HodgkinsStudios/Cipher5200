#pragma once
#include "Cipher5200/Core.hpp"

namespace cipher5200 {
// Loads one cartridge from an ordinary ZIP file into memory, without writing
// archive paths to disk. Not part of the public C ABI.
Result loadZippedCartridge(const std::filesystem::path& zipPath,
                          std::vector<uint8_t>& romBytes,
                          std::string& memberName);
}

#include "ZipRom.hpp"
#include <zlib.h>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

namespace cipher5200 {
namespace {
// Keep compressed files bounded and reject ZIP bombs before decompression.
constexpr size_t MaxZipBytes = 16u * 1024u * 1024u;
constexpr size_t MaxRomBytes = 4u * 1024u * 1024u;
constexpr uint16_t MaxEntries = 4096;

uint16_t le16(const uint8_t* p) { return uint16_t(p[0]) | uint16_t(p[1]) << 8; }
uint32_t le32(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 |
           uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}
// Subtraction-based bounds checking avoids unsigned integer wraparound.
bool within(size_t pos, size_t count, size_t limit) {
    return pos <= limit && count <= limit - pos;
}
bool isRomMember(const std::string& name) {
    if (name.empty() || name.back() == '/') return false;
    const auto slash = name.find_last_of("/\\");
    const auto dot = name.find_last_of('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return false;
    std::string ext = name.substr(dot);
    std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::tolower(c));});
    return ext == ".a52" || ext == ".bin" || ext == ".rom" || ext == ".car";
}
struct Entry {
    std::string name;
    uint32_t crc = 0, compressed = 0, uncompressed = 0, localOffset = 0;
    uint16_t method = 0, flags = 0;
};
} // namespace

Result loadZippedCartridge(const std::filesystem::path& path,
                          std::vector<uint8_t>& romBytes,
                          std::string& memberName) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) return Result::failure("Unable to open ZIP file: " + path.string());
    const auto length = input.tellg();
    if (length < 22 || length > static_cast<std::streamoff>(MaxZipBytes))
        return Result::failure("ZIP archive is empty, truncated, or exceeds the 16 MiB safety limit.");
    std::vector<uint8_t> archive(static_cast<size_t>(length));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(archive.data()), length))
        return Result::failure("Unable to read ZIP archive.");
    const size_t total = archive.size();
    // EOCD is at most 65,535 comment bytes from EOF. Validate the comment
    // length to avoid mistaking a signature inside file data for the directory.
    size_t eocd = total;
    const size_t lowest = total > 22 + 65535 ? total - 22 - 65535 : 0;
    for (size_t pos = total - 22;; --pos) {
        if (le32(&archive[pos]) == 0x06054b50 &&
            within(pos, 22u + le16(&archive[pos + 20]), total) &&
            pos + 22u + le16(&archive[pos + 20]) == total) {
            eocd = pos;
            break;
        }
        if (pos == lowest) break;
    }
    if (eocd == total) return Result::failure("Invalid ZIP: end-of-central-directory record not found.");
    const uint8_t* end = archive.data() + eocd;
    const uint16_t disk = le16(end + 4), directoryDisk = le16(end + 6);
    const uint16_t entriesOnDisk = le16(end + 8), entryCount = le16(end + 10);
    const uint32_t centralSize = le32(end + 12), centralOffset = le32(end + 16);
    if (disk != 0 || directoryDisk != 0 || entriesOnDisk != entryCount)
        return Result::failure("Multi-volume ZIP archives are not supported.");
    if (entryCount == 0 || entryCount == 0xffff || entryCount > MaxEntries ||
        centralOffset == 0xffffffffu || centralSize == 0xffffffffu)
        return Result::failure("ZIP is empty, too large, or requires unsupported ZIP64 features.");
    if (!within(centralOffset,centralSize,eocd))
        return Result::failure("Invalid ZIP central-directory bounds.");
    const size_t centralEnd = size_t(centralOffset) + centralSize;
    size_t position = centralOffset;
    std::vector<Entry> matches;
    for (uint16_t i=0; i<entryCount; ++i) {
        if (!within(position,46,centralEnd) || le32(&archive[position]) != 0x02014b50)
            return Result::failure("Malformed ZIP central-directory entry.");
        const uint8_t* p = archive.data() + position;
        const uint16_t filenameLength = le16(p + 28);
        const uint16_t extraLength = le16(p + 30);
        const uint16_t commentLength = le16(p + 32);
        const size_t recordSize = 46u + filenameLength + extraLength + commentLength;
        if (!within(position,recordSize,centralEnd))
            return Result::failure("Truncated ZIP central-directory entry.");
        std::string name(reinterpret_cast<const char*>(p + 46), filenameLength);
        if (isRomMember(name)) {
            Entry entry;
            entry.name=std::move(name);
            entry.flags=le16(p+8); entry.method=le16(p+10);
            entry.crc=le32(p+16); entry.compressed=le32(p+20);
            entry.uncompressed=le32(p+24); entry.localOffset=le32(p+42);
            if (le16(p+34) != 0 || le16(p+36) != 0)
                return Result::failure("Multi-volume ZIP entries are not supported.");
            matches.push_back(std::move(entry));
        }
        position += recordSize;
    }
    if (matches.empty())
        return Result::failure("ZIP contains no Atari 5200 ROM (.a52, .bin, .rom or .car).");
    if (matches.size() != 1)
        return Result::failure("ZIP contains multiple ROMs. Select an archive containing exactly one ROM.");
    const Entry& entry = matches.front();
    if (entry.flags & 0x0001u)
        return Result::failure("Encrypted ZIP ROMs are not supported.");
    if (entry.method != 0 && entry.method != 8)
        return Result::failure("Unsupported ZIP compression method (only stored and Deflate are supported).");
    if (entry.uncompressed == 0 || entry.uncompressed > MaxRomBytes)
        return Result::failure("ZIP ROM is empty or exceeds the 4 MiB extracted-data limit.");
    if (entry.localOffset >= centralOffset ||
        !within(entry.localOffset,30,centralOffset) ||
        le32(archive.data()+entry.localOffset) != 0x04034b50)
        return Result::failure("Invalid ZIP local-file header.");
    const uint8_t* local = archive.data() + entry.localOffset;
    if (le16(local+8) != entry.method || (le16(local+6) & 1u) != (entry.flags & 1u))
        return Result::failure("Conflicting ZIP local-file header.");
    const size_t dataPos = size_t(entry.localOffset) + 30u + le16(local+26) + le16(local+28);
    if (entry.compressed > MaxZipBytes || !within(dataPos,entry.compressed,centralOffset))
        return Result::failure("ZIP compressed data exceeds archive bounds.");
    if (entry.method == 0 && entry.compressed != entry.uncompressed)
        return Result::failure("Invalid stored ZIP entry size.");
    std::vector<uint8_t> extracted(entry.uncompressed);
    if (entry.method == 0) {
        std::copy_n(archive.data() + dataPos,entry.uncompressed,extracted.data());
    } else {
        z_stream stream{};
        stream.next_in = archive.data() + dataPos;
        stream.avail_in = entry.compressed;
        stream.next_out = extracted.data();
        stream.avail_out = entry.uncompressed;
        if (inflateInit2(&stream,-MAX_WBITS) != Z_OK)
            return Result::failure("Cannot initialize ZIP decompression.");
        const int outcome = inflate(&stream,Z_FINISH);
        const bool complete = outcome == Z_STREAM_END &&
            stream.total_out == entry.uncompressed && stream.total_in == entry.compressed;
        inflateEnd(&stream);
        if (!complete) return Result::failure("Invalid or truncated Deflate ROM data in ZIP.");
    }
    const uint32_t actualCrc = crc32(0L,extracted.data(),static_cast<uInt>(extracted.size()));
    if (actualCrc != entry.crc) return Result::failure("ZIP ROM CRC-32 mismatch (corrupt archive).");
    romBytes=std::move(extracted);
    memberName=entry.name;
    return Result::success();
}
} // namespace cipher5200

#include "data/atari_st_stx.hpp"
#include "data/zip_archive.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <vector>

// Coverage-guided testing uses synthetic inputs only. Keep both input size
// and decoded output bounded even when a mutation advertises a large entry.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    constexpr std::size_t limit = 64 * 1024;
    if (size < 16 || size > limit) return 0;
    const std::vector<std::uint8_t> bytes(data, data + size);
    try {
        const eon::ZipArchive archive(bytes);
        std::size_t remaining = 1024 * 1024;
        for (const auto& entry : archive.entries()) {
            if (entry.directory || entry.uncompressed_size > limit
                || entry.uncompressed_size > remaining) continue;
            remaining -= entry.uncompressed_size;
            try {
                const auto decoded = archive.extract(entry);
                if (decoded.size() != entry.uncompressed_size) std::abort();
            } catch (const std::runtime_error&) {
                // Unsupported methods and invalid compressed data are expected.
            }
        }
    } catch (const std::runtime_error&) {
        // Malformed containers are expected.
    }
    try {
        const eon::AtariStStxPhysicalDisk disk(bytes);
        for (const auto& sector : disk.sectors()) {
            const auto payload = disk.sector(sector.track, sector.side, sector.id);
            if (sector.payload_offset > size || payload.size() > size - sector.payload_offset
                || payload.size() != sector.payload_size
                || !std::equal(payload.begin(), payload.end(), bytes.begin()
                    + static_cast<std::ptrdiff_t>(sector.payload_offset))) std::abort();
        }
    } catch (const std::runtime_error&) {
        // Malformed containers are expected.
    }
    return 0;
}

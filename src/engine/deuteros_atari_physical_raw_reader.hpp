#pragma once

#include "data/deuteros_atari_boot.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace eon {

// The source divides D7 by $1200 and switches to side 1 at track
// $50. Its logical track order is therefore all of side 0, then side 1.
// The supplied ST image stores the two sides together for each cylinder.
[[nodiscard]] inline std::optional<std::vector<std::uint8_t>>
read_deuteros_atari_physical_raw_range(std::span<const std::uint8_t> disk,
    std::size_t logical_offset, std::size_t count) {
    constexpr std::size_t side_bytes = 0x1200, sector_bytes = 512, tracks = 80;
    if (disk.size() != DeuterosAtariDisk::standard_size || logical_offset % side_bytes
        || !count || count % sector_bytes || logical_offset >= side_bytes * tracks * 2
        || count > side_bytes * tracks * 2 - logical_offset) return std::nullopt;
    try {
        const DeuterosAtariDisk source(disk);
        std::vector<std::uint8_t> result;
        result.reserve(count);
        auto track = logical_offset / side_bytes;
        while (result.size() < count) {
            const auto remaining = count - result.size();
            // The source rounds its final request up by one sector.
            const auto sectors = remaining >= side_bytes ? 9U
                : static_cast<unsigned>(remaining / sector_bytes + 1U);
            const auto part = source.read_sectors(static_cast<std::uint16_t>(track % tracks),
                static_cast<std::uint8_t>(track / tracks), 1, static_cast<std::uint16_t>(sectors));
            const auto take = std::min(remaining, part.size());
            result.insert(result.end(), part.begin(), part.begin() + static_cast<std::ptrdiff_t>(take));
            ++track;
        }
        return result;
    } catch (const std::runtime_error&) {
        return std::nullopt;
    }
}

} // namespace eon

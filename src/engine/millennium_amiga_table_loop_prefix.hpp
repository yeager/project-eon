#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaTableLoopRow {
    std::uint32_t destination = 0, source_next = 0;
    std::uint16_t half_length = 0, quotient = 0;
};
struct MillenniumAmigaTableLoopPrefix {
    std::array<MillenniumAmigaTableLoopRow, 4> rows;
    std::uint32_t final_source = 0, final_destination = 0, next_instruction = 0;
};

// Complete the four remaining iterations after the first DBRA.
[[nodiscard]] inline std::optional<MillenniumAmigaTableLoopPrefix>
millennium_amiga_table_loop_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a0, std::uint32_t a5, std::uint16_t d1) {
    if (entry != 0x49f44 || a0 != 0x51bac || a5 != 0x49b42 || d1 != 4
        || stage.size() != 0x24200 || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c")
        return std::nullopt;
    MillenniumAmigaTableLoopPrefix result{};
    std::uint32_t source = a0, destination = a5;
    for (auto& row : result.rows) {
        const auto offset = static_cast<std::size_t>(source - 0x41000);
        if (offset > stage.size() || stage.size() - offset < 6) return std::nullopt;
        const auto length = (std::uint32_t(stage[offset]) << 24U)
            | (std::uint32_t(stage[offset+1]) << 16U)
            | (std::uint32_t(stage[offset+2]) << 8U) | stage[offset+3];
        const auto divisor = (std::uint32_t(stage[offset+4]) << 8U) | stage[offset+5];
        if (!divisor || 0x369e99U / divisor > 0xffffU
            || length > 0xffffffU - source - 6U) return std::nullopt;
        source += 6U + length;
        row = {destination, source, static_cast<std::uint16_t>(length >> 1U),
            static_cast<std::uint16_t>(0x369e99U / divisor)};
        destination += 12;
    }
    result.final_source = source;
    result.final_destination = destination;
    result.next_instruction = 0x49f48;
    return result;
}

} // namespace eon

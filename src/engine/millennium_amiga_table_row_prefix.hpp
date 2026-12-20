#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaTableRowPrefix {
    std::uint32_t source_next = 0, destination = 0, next_source = 0;
    std::uint16_t half_length = 0, quotient = 0, remainder = 0;
    std::uint32_t next_destination = 0, next_instruction = 0;
};

// One iteration of the five-row loop. The runtime validates the live source
// bytes and applies the three local writes before admitting the next DBRA.
[[nodiscard]] inline std::optional<MillenniumAmigaTableRowPrefix>
millennium_amiga_table_row_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a3) {
    if (entry != 0x49f1a || a3 != 0x49408 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8f1a, 0x28))) !=
            "5f36167777f27a5f37e11f768f30dcd2106ddcb6dd8df20c09869974b07a65ac"
        || to_hex(sha256(stage.subspan(0x90ea, 0x24))) !=
            "0733e3f3512a35d8fb208aeac6f7a044156b87e0ae0eb967a448fa087eea71dc")
        return std::nullopt;
    const auto long_at = [&](std::size_t p) {
        return (std::uint32_t(stage[p]) << 24U) | (std::uint32_t(stage[p+1]) << 16U)
            | (std::uint32_t(stage[p+2]) << 8U) | stage[p+3];
    };
    const auto length = long_at(0x90ea);
    const auto divisor = (std::uint32_t(stage[0x90ee]) << 8U) | stage[0x90ef];
    if (!divisor || 0x369e99U / divisor > 0xffffU) return std::nullopt;
    return MillenniumAmigaTableRowPrefix{0x4a0f0, 0x49b36, 0x4a0f0 + length,
        static_cast<std::uint16_t>(length >> 1U),
        static_cast<std::uint16_t>(0x369e99U / divisor),
        static_cast<std::uint16_t>(0x369e99U % divisor), 0x49b42, 0x49f44};
}

} // namespace eon

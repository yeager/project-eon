#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaDisplayRowPrefix {
    std::uint32_t a0 = 0, pointer_slot = 0, next_a1 = 0, next_instruction = 0;
    std::uint16_t next_d0 = 0, next_d7 = 0;
};

// First indexed row and loop test. Source word is supplied from owned memory.
[[nodiscard]] inline std::optional<MillenniumAmigaDisplayRowPrefix>
millennium_amiga_display_row_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a0, std::uint32_t a1, std::uint16_t word) {
    if (entry != 0x494b0 || a0 != 0x774 || a1 != 0x49994 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x84b0, 0x12))) !=
            "ba040361b97221caa6aaa20875771feb6fbae6cf57277b226b243123a7214a5a")
        return std::nullopt;
    const auto signed_word = word & 0x8000U ? 0xffff0000U | word : std::uint32_t(word);
    return MillenniumAmigaDisplayRowPrefix{0x49408U + signed_word, 0x49998,
        0x499c4, 0x4947c, 2, 1};
}

} // namespace eon

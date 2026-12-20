#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaDisplayModePrefix {
    std::uint32_t mode_slot = 0, next_instruction = 0;
    std::uint16_t mode = 0;
};

// MOVE.W only. The subsequent indexed MOVEA.W remains pending.
[[nodiscard]] inline std::optional<MillenniumAmigaDisplayModePrefix>
millennium_amiga_display_mode_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a1) {
    if (entry != 0x494aa || a1 != 0x49994 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x84aa, 6))) !=
            "b752a8c05c76c81249163d82f994f02270173c1dab6d88d0abecc19fa135feef")
        return std::nullopt;
    return MillenniumAmigaDisplayModePrefix{0x4999e, 0x494b0, 2};
}

} // namespace eon

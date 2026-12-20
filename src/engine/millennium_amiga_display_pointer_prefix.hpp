#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaDisplayPointerPrefix {
    std::uint32_t a0 = 0, pointer_slot = 0, mode_slot = 0, next_instruction = 0;
    std::uint16_t pointer_word = 0;
};

// MOVEA.W sign extends the indexed source word. The caller must read that
// word from owned memory before applying the following MOVE.W.
[[nodiscard]] inline std::optional<MillenniumAmigaDisplayPointerPrefix>
millennium_amiga_display_pointer_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a1, std::uint16_t d0, std::uint16_t source) {
    if (entry != 0x494a2 || a1 != 0x49994 || d0 != 0 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x849e, 0x0c))) !=
            "4c121ca07755f71b0897dcc7382ed51b32a196b50c48d175c0c54f4b4c617159")
        return std::nullopt;
    const auto a0 = source & 0x8000U ? 0xffff0000U | source : std::uint32_t(source);
    return MillenniumAmigaDisplayPointerPrefix{a0, 0x4999c, 0x4999e, 0x494aa, source};
}

} // namespace eon

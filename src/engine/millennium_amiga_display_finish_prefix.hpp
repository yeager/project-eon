#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaDisplayFinishPrefix {
    std::uint32_t mode_slot = 0, flag_a = 0, flag_b = 0, flag_c = 0;
    std::uint32_t return_instruction = 0, return_address = 0;
};

// Local stores and RTS instruction. The caller must own the return slot.
[[nodiscard]] inline std::optional<MillenniumAmigaDisplayFinishPrefix>
millennium_amiga_display_finish_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a3, std::uint32_t ret) {
    if (entry != 0x494c8 || a3 != 0x49408 || ret != 0x49410 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x84c8, 0x14))) !=
            "df927fb2e708325132b015737f7d1c88948621788fd66ad6f9c10fc8f7965c96")
        return std::nullopt;
    return MillenniumAmigaDisplayFinishPrefix{0x49982, 0x49987, 0x4998c,
        0x4998a, 0x494da, ret};
}

} // namespace eon

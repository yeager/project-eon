#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPalettePointerLoad {
    std::uint32_t pointer=0,next_instruction=0;
};

// MOVEA.L reads the channel's source pointer. The following byte read
// through A2 is pending and requires its own owned address.
[[nodiscard]] inline std::optional<MillenniumAmigaPalettePointerLoad>
millennium_amiga_palette_pointer_load(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint32_t pointer) {
    if (entry!=0x49676 || pointer>0xffffffU || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8676,6)))!=
            "4e4fddf0a7ed869b98ecdfe7a74c7743e82e5398cb121db7f0410896254aff96")
        return std::nullopt;
    return MillenniumAmigaPalettePointerLoad{pointer,0x4967a};
}

} // namespace eon

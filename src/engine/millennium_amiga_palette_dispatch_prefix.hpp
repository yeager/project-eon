#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteDispatchPrefix {
    std::uint32_t next_instruction=0,source_after=0,fallback=0;
    std::uint16_t period=0,fallback_length=0;
};

// Local stores before the channel's hardware-enable test. No chip
// register is written by this prefix.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteDispatchPrefix>
millennium_amiga_palette_dispatch_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint32_t source_after,std::uint16_t period,std::uint32_t fallback) {
    if (entry!=0x498b8 || source_after!=0x49b90 || period!=60 || fallback>0xffffffU
        || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x88b8,0x16)))!=
            "23312a50d98231e8da674a0407bc30776612ca9e84d4966b050fd721b5e3f4e4")
        return std::nullopt;
    return MillenniumAmigaPaletteDispatchPrefix{0x498ce,source_after,fallback,period,0x20};
}

} // namespace eon

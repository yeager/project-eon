#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteBusyPrefix {
    std::uint32_t counter_address=0,next_instruction=0;
    std::uint16_t counter_after=0;
};

// The busy first channel skips the buffer and hardware setup. Admit the
// decrement and taken branch only when the owned count reaches zero.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteBusyPrefix>
millennium_amiga_palette_busy_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint8_t busy,std::uint16_t count) {
    if (entry!=0x495e0 || !busy || count!=1 || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x85e0,6)))!=
            "3f3bb9734d1b7f95cf9640ccc2c51162cc4f9220f75a3151a3fea64b79b04c8b"
        || to_hex(sha256(stage.subspan(0x8634,6)))!=
            "43d3bdee3d37e3cbafe2f514b6013f6d7b1d1e704944461f26ab4602047e2c6b")
        return std::nullopt;
    return MillenniumAmigaPaletteBusyPrefix{0x499b2,0x4965e,0};
}

} // namespace eon

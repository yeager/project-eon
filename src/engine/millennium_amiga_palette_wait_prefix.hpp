#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteWaitPrefix {
    std::uint32_t palette_return=0, wait_call=0, wait_return=0;
    std::uint32_t counter_address=0, sampled_counter=0;
    std::uint32_t d0=0, d1=0, d2=0, next_instruction=0;
};

// Local entry and one equal-counter comparison only. No interrupt is
// synthesized and no elapsed time is inferred from this checkpoint.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteWaitPrefix>
millennium_amiga_palette_wait_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t palette_return, std::uint32_t caller_return,
    std::uint32_t owned_counter) {
    if (palette_return!=0x42432 || caller_return!=0x42592 || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x14e0,0x16)))!="230920a1d342624f4b3bead480441cbede2d5bfff56ef869a84d5d986583d32c"
        || to_hex(sha256(stage.subspan(0x158c,0x1e)))!="b3b99342650f76440c045659313b662a6eee2c60f84bf870d89782348395b23d")
        return std::nullopt;
    return MillenniumAmigaPaletteWaitPrefix{0x42432,0x42598,0x4259e,0x41edc,
        owned_counter,0x168,owned_counter,owned_counter,0x424e6};
}

} // namespace eon

#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteCommandPrefix {
    std::uint32_t clear_address=0,next_instruction=0,a1_after=0;
    std::uint8_t command=0;
};

// The first channel clears its state byte and reads a negative command.
// BMI transfers to the command-control branch.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteCommandPrefix>
millennium_amiga_palette_command_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint32_t source,std::uint8_t command) {
    if (entry!=0x4965e || source!=0x49b8c || !(command&0x80U) || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x865e,0x0c)))!=
            "11dfd68e7d485467ea4d4003324440b310dcb384a9f6a199961eb51330d24b9a"
        || stage[source-0x41000]!=command) return std::nullopt;
    return MillenniumAmigaPaletteCommandPrefix{0x49994,0x497f6,source+1,command};
}

} // namespace eon

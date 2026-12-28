#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteNextCommand {
    std::uint32_t a1_after=0,next_instruction=0;
    std::uint8_t command=0;
};

// MOVEQ clears D0 before MOVE.B. The negative byte branches back to
// the command decoder. No memory write occurs on this path.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteNextCommand>
millennium_amiga_palette_next_command(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint32_t source,std::uint8_t command) {
    if (entry!=0x49662 || source!=0x49b8d || command!=0xa1 || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8662,8)))!=
            "fd2e733db227e4cb449eb4b11afeedacef9b74ec04f39906868c0838e843bb42"
        || stage[source-0x41000]!=command) return std::nullopt;
    return MillenniumAmigaPaletteNextCommand{source+1,0x497f6,command};
}

} // namespace eon

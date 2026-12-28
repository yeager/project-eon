#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteControlPrefix {
    std::uint32_t pointer_slot=0,channel_state=0,next_instruction=0;
    std::uint16_t d0_word=0;
};

// Signed byte comparisons select the channel-state index command.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteControlPrefix>
millennium_amiga_palette_control_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint8_t command) {
    if (entry!=0x497f6 || command!=0xb2 || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x87f6,0x32)))!=
            "3b81ababb81ffcd28717bd2b9d89e4d4e10aa74afd789926a212ce767060cb70")
        return std::nullopt;
    const auto signed_byte=[](std::uint8_t byte) { return byte&0x80U ? int(byte)-256 : int(byte); };
    if (signed_byte(command)>=signed_byte(0xe0) || signed_byte(command)<signed_byte(0xb0))
        return std::nullopt;
    const auto index=static_cast<std::uint8_t>(command-0xb0U);
    if (index!=2) return std::nullopt;
    return MillenniumAmigaPaletteControlPrefix{0x499ac,0x49b36U+index*12U,0x49662,
        static_cast<std::uint16_t>(index*12U)};
}

} // namespace eon

#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPalettePositiveCommand {
    std::uint32_t command_slot=0,next_instruction=0;
    std::uint8_t command=0,adjusted=0;
};

// Store the positive command and add the two owned offsets. The
// indexed source pointer is not dereferenced at the next instruction.
[[nodiscard]] inline std::optional<MillenniumAmigaPalettePositiveCommand>
millennium_amiga_palette_positive_command(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint8_t command,std::uint8_t offset,std::uint8_t channel_offset) {
    if (entry!=0x4966a || command!=0x21 || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x866a,0x0c)))!=
            "a9c9789295a17c0c44de312ee6a737887643059a1898759a86013a2d299372a9")
        return std::nullopt;
    return MillenniumAmigaPalettePositiveCommand{0x499c6,0x49676,command,
        static_cast<std::uint8_t>(unsigned(command)+offset+channel_offset)};
}

} // namespace eon

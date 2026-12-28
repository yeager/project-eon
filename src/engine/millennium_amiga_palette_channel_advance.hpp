#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteChannelAdvance {
    std::uint32_t audio_pointer_register=0,audio_length_register=0,audio_pointer=0;
    std::uint32_t next_instruction=0;
    std::uint16_t audio_length=0,channel=0;
};

// The first channel's local hardware-write intent and DBRA-style channel
// advance. The caller owns the flag and fallback. DMA is not enabled here.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteChannelAdvance>
millennium_amiga_palette_channel_advance(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint8_t busy,std::uint32_t fallback,std::uint16_t channel) {
    if (entry!=0x498ce || busy || fallback>0xffffffU || channel!=0
        || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x88ce,0x16)))!=
            "1a168be143b8a69e64eba11bb1e53170e4dc324ede6354276bc37f230f0f98c2"
        || to_hex(sha256(stage.subspan(0x86f6,0x0a)))!=
            "6e349d0773f905fb6c95abd996649314e5af7628012ff139bf0b4b0e98b5272d")
        return std::nullopt;
    return MillenniumAmigaPaletteChannelAdvance{0xdff0a0,0xdff0a4,fallback,0x495b0,0x20,1};
}

} // namespace eon

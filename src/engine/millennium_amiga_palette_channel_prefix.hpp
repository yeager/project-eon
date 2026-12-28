#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteChannelPrefix {
    std::uint32_t next_instruction=0, status_address=0;
    std::uint32_t a0=0,a1=0,a4=0,a5=0,a6=0,d0=0,d7=0;
    std::uint8_t status=0;
};

// The first channel pass reaches the busy flag test before any custom-chip
// write. The caller supplies the live channel pointers and proves ownership.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteChannelPrefix>
millennium_amiga_palette_channel_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint8_t animation_setting,
    std::uint32_t channel_data,std::uint32_t channel_state) {
    if (entry!=0x4958a || animation_setting!=0 || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x858a,0x56)))!=
            "7f4d94001a63b46811acaec7ac42025a4344165fe92f6a6e3906355a7940b6ef"
        || channel_data>0xffffff || channel_state>0xffffff
        || (channel_data&1U) || (channel_state&1U)) return std::nullopt;
    return MillenniumAmigaPaletteChannelPrefix{0x495e0,0x49f5c,
        0x49994,channel_data,0x49f52,channel_state,0xdff000,0,0,0xff};
}

} // namespace eon

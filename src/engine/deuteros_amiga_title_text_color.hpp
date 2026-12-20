#pragma once

#include "data/deuteros_amiga_bundle.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// The glyph writer consumes the low byte of each plane's mask word.
// A uniform foreground is representable by one SDL text color only if all
// eight bits select the same palette entry.
[[nodiscard]] inline std::optional<std::uint32_t> deuteros_title_text_color(
    std::span<const std::uint8_t> background, std::span<const std::uint8_t> foreground,
    std::span<const RgbColor,16> palette) {
    if (background.size()!=8 || foreground.size()!=8) return std::nullopt;
    std::optional<unsigned> foreground_index;
    for (unsigned bit=0;bit<8;++bit) {
        unsigned bg=0,fg=0;
        for (unsigned plane=0;plane<4;++plane) {
            bg|=((background[plane*2U+1U]>>bit)&1U)<<plane;
            fg|=((foreground[plane*2U+1U]>>bit)&1U)<<plane;
        }
        if (bg!=0 || (foreground_index && *foreground_index!=fg)) return std::nullopt;
        foreground_index=fg;
    }
    if (!foreground_index || !*foreground_index) return std::nullopt;
    const auto color=palette[*foreground_index];
    return (std::uint32_t(color.red)<<24U)|(std::uint32_t(color.green)<<16U)
        |(std::uint32_t(color.blue)<<8U)|0xffU;
}

} // namespace eon

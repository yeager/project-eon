#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

// Standard ST colour modes. The caller must supply an owned screen and its
// current hardware palette. This decoder does not select a screen or mode.
enum class AtariStColourMode { low, medium };

struct AtariStRgbaFrame {
    unsigned width;
    unsigned height;
    std::vector<std::uint8_t> rgba;
};

[[nodiscard]] std::optional<AtariStRgbaFrame> decode_atari_st_colour_frame(
    AtariStColourMode mode, std::span<const std::uint8_t> screen,
    const std::array<std::uint16_t, 16>& palette);

} // namespace eon

#pragma once

#include "engine/millennium_atari_config_consumer_session.hpp"
#include "platform/atari_st_frame.hpp"

#include <algorithm>

namespace eon {

// Project only a complete owned ST screen and the last committed Eon palette.
// The pending Setpalette words are deliberately not used for display.
[[nodiscard]] inline std::optional<AtariStRgbaFrame> present_millennium_atari_display(
    const MillenniumAtariConfigConsumerCheckpoint& c, const NativeRuntimeMemoryCheckpoint& memory) {
    if (!c.eon_game_init_decoded || !c.eon_display_revision || c.eon_display_base != 0xf8000
        || c.eon_display_resolution != 0) return std::nullopt;
    for (const auto colour : c.eon_active_palette)
        if (colour & 0xf888U) return std::nullopt;
    std::vector<std::uint8_t> screen;
    screen.reserve(32000);
    auto it = std::lower_bound(memory.initialized_bytes.begin(), memory.initialized_bytes.end(),
        NativeRuntimeLocation{NativeRuntimeAddressSpace::linear, std::nullopt, 0xf8000},
        [](const auto& cell, const auto& location) { return cell.location < location; });
    for (std::uint32_t i = 0; i < 32000; ++i, ++it) {
        const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, 0xf8000U + i};
        if (it == memory.initialized_bytes.end() || it->location != location) return std::nullopt;
        screen.push_back(it->value);
    }
    return decode_atari_st_colour_frame(AtariStColourMode::low, screen, c.eon_active_palette);
}

} // namespace eon

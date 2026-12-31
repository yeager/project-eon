#pragma once

#include "display_geometry.hpp"
#include <cstdint>

namespace eon {

// The Atari screen is presented at this exact renderer-space rectangle.
inline constexpr DisplayViewport deuteros_atari_viewport{160, 0, 960, 720};

struct DeuterosAtariPointerPosition {
    std::uint16_t x, y;
};

[[nodiscard]] inline std::optional<DeuterosAtariPointerPosition>
deuteros_atari_pointer_position(DisplayPoint renderer_point) {
    const auto point = display_to_game_point(deuteros_atari_viewport, renderer_point, 320, 200);
    if (!point) return std::nullopt;
    return DeuterosAtariPointerPosition{
        static_cast<std::uint16_t>(static_cast<unsigned>(point->x) * 2U),
        static_cast<std::uint16_t>(point->y)};
}

} // namespace eon

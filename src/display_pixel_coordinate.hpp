#pragma once

#include <cmath>
#include <cstdint>

namespace eon {

// Coordinates denote the pixel containing a point in a half-open viewport.
// Clamp rounding noise at the far edge before converting to the host ABI.
[[nodiscard]] inline std::uint16_t display_pixel_coordinate(
    const float position, const std::uint16_t extent) {
    if (!extent || !std::isfinite(position) || position <= 0.0F) return 0;
    if (position >= static_cast<float>(extent - 1U))
        return static_cast<std::uint16_t>(extent - 1U);
    return static_cast<std::uint16_t>(position);
}

} // namespace eon

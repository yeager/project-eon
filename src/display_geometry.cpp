#include "display_geometry.hpp"

#include <cmath>
#include <stdexcept>

namespace eon {

std::optional<DisplayPoint> display_to_game_point(const DisplayViewport v, const DisplayPoint p,
    const float width, const float height) {
    if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.width)
        || !std::isfinite(v.height) || !std::isfinite(p.x) || !std::isfinite(p.y)
        || !std::isfinite(width) || !std::isfinite(height)
        || !(v.width > 0 && v.height > 0 && width > 0 && height > 0
        && p.x >= v.x && p.y >= v.y && p.x < v.x + v.width && p.y < v.y + v.height))
        return std::nullopt;
    return DisplayPoint{((p.x - v.x) / v.width) * width, ((p.y - v.y) / v.height) * height};
}

DisplayViewport deuteros_frame_viewport(const bool published_frame, const float aspect_ratio) {
    return published_frame ? fit_display_aspect_viewport(0, 0, 1280, 720, aspect_ratio)
        : fit_display_aspect_viewport(64, 350, 576, 350, aspect_ratio);
}

DisplayViewport millennium_frame_viewport(const bool native_surface, const float aspect_ratio) {
    return native_surface ? fit_display_aspect_viewport(0, 0, 1280, 720, aspect_ratio)
        : fit_display_aspect_viewport(64, 250, 576, 400, aspect_ratio);
}

DisplayViewport fit_display_aspect_viewport(const float x, const float y,
    const float maximum_width, const float maximum_height,
    const float display_aspect_ratio) {
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(maximum_width)
        || !std::isfinite(maximum_height) || !std::isfinite(display_aspect_ratio)
        || maximum_width <= 0.0F || maximum_height <= 0.0F
        || display_aspect_ratio <= 0.0F) {
        throw std::invalid_argument("display aspect viewport requires finite positive bounds and ratio");
    }

    float width = maximum_width;
    float height = width / display_aspect_ratio;
    if (height > maximum_height) {
        height = maximum_height;
        width = height * display_aspect_ratio;
    }
    return {x + (maximum_width - width) / 2.0F,
        y + (maximum_height - height) / 2.0F, width, height};
}

} // namespace eon

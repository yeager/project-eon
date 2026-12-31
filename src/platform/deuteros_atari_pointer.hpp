#pragma once

#include "display_geometry.hpp"
#include "millennium_input_latch.hpp"
#include <cstdint>
#include <string_view>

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

// Labels originate in the source menu. Include the numeric prefix when
// mapping a host click to the corresponding source number-row key.
[[nodiscard]] inline std::optional<unsigned> deuteros_atari_language_make_at(std::string_view id,
    DeuterosAtariPointerPosition point, unsigned x, unsigned y, unsigned width, unsigned height) {
    const unsigned pixel_x = point.x / 2U;
    const unsigned left = x >= 24 ? x - 24 : 0;
    if (pixel_x < left || pixel_x >= x + width || point.y < y || point.y - y >= height)
        return std::nullopt;
    if (id == "deuteros.atari.start.language.english") return 2;
    if (id == "deuteros.atari.start.language.french") return 3;
    if (id == "deuteros.atari.start.language.german") return 4;
    return std::nullopt;
}

inline constexpr DisplayViewport deuteros_atari_disk_prompt_panel{330, 250, 620, 170};

[[nodiscard]] inline bool deuteros_atari_disk_prompt_hit(DisplayPoint point) noexcept {
    const auto r = deuteros_atari_disk_prompt_panel;
    return point.x >= r.x && point.x < r.x + r.width && point.y >= r.y && point.y < r.y + r.height;
}

// Preserve button transitions until the native foreground can sample them.
// Mouse and touch share the primary button without releasing each other.
class DeuterosAtariPointerInput {
public:
    template<class Deliver>
    bool mouse_button(bool primary, bool down,
        std::optional<DeuterosAtariPointerPosition> position, Deliver&& deliver) {
        if (primary) {
            const auto changed = primary_.mouse(down);
            if (!changed) return true;
            down = *changed;
        }
        return submit(primary ? 0 : 1, down, position, deliver);
    }

    template<class Deliver>
    bool touch_button(bool down, std::optional<DeuterosAtariPointerPosition> position, Deliver&& deliver) {
        const auto changed = primary_.touch(down);
        return !changed || submit(0, *changed, position, deliver);
    }

    template<class Deliver>
    void begin_frame(Deliver&& deliver) { latch_.begin_frame(deliver); }
    void reset() noexcept { latch_.reset(); primary_.reset(); }

private:
    template<class Deliver>
    bool submit(std::uint8_t code, bool down, std::optional<DeuterosAtariPointerPosition> position,
        Deliver& deliver) {
        MillenniumInputLatch::Edge edge{code, down};
        if (position) { edge.x = position->x; edge.y = position->y; edge.positioned = true; }
        return latch_.submit(edge, deliver);
    }
    MillenniumInputLatch latch_;
    MillenniumPrimaryButtonSources primary_;
};

} // namespace eon

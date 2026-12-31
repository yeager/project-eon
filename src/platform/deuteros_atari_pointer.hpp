#pragma once

#include "display_geometry.hpp"
#include "millennium_input_latch.hpp"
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

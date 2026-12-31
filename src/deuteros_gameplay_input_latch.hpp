#pragma once

#include "millennium_input_latch.hpp"
#include <cstdint>
#include <utility>

namespace eon {

// Host button levels are updated in event order, including simultaneous
// mouse and touch holds. SDL_GetMouseState may already reflect later events.
[[nodiscard]] inline std::uint16_t deuteros_mouse_qualifier(bool mouse_left,
    bool touch_left, bool mouse_right) noexcept {
    return static_cast<std::uint16_t>(((mouse_left || touch_left) ? 0x4000U : 0U)
        | (mouse_right ? 0x2000U : 0U));
}

// The main-stage CIA/POTINP readers sample levels. Preserve short host
// transitions until a drive frame can see each one. Title and opening input
// continue through their own event/held interfaces.
class DeuterosGameplayInputLatch {
public:
    void update(bool fire, bool right) {
        const auto deliver = [this](const MillenniumInputLatch::Edge edge) {
            sampled_[edge.code] = edge.down;
            return true;
        };
        for (const auto& [code, value] : {std::pair{0U, fire}, std::pair{1U, right}}) {
            if (requested_[code] == value) continue;
            if (!edges_.submit({static_cast<std::uint8_t>(code), value}, deliver)) {
                reset();
                return;
            }
            requested_[code] = value;
        }
    }

    void begin_frame() {
        edges_.begin_frame([this](const MillenniumInputLatch::Edge edge) {
            sampled_[edge.code] = edge.down;
            return true;
        });
    }
    void reset() noexcept { edges_.reset(); requested_ = {}; sampled_ = {}; }
    [[nodiscard]] bool fire() const noexcept { return sampled_[0]; }
    [[nodiscard]] bool right() const noexcept { return sampled_[1]; }

private:
    MillenniumInputLatch edges_;
    std::array<bool, 2> requested_{}, sampled_{};
};

// The title handler starts after SDL may already have delivered the last
// mouse motion. Supply the current host position once when it becomes ready.
class DeuterosInitialPointerSync {
public:
    void reset() noexcept { synchronized_ = false; }
    void observed() noexcept { synchronized_ = true; }
    template<class Submit>
    void synchronize(bool title_ready, Submit&& submit) {
        if (!title_ready) { reset(); return; }
        if (!synchronized_ && std::forward<Submit>(submit)()) observed();
    }
private:
    bool synchronized_ = false;
};

} // namespace eon

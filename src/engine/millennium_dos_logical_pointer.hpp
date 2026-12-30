#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// Models the position set by INT 33h function 4. Button levels continue
// to come from the host. A physical motion releases the logical position.
class MillenniumDosLogicalPointer {
public:
    std::optional<MillenniumDosMouseState> sample(std::optional<MillenniumDosMouseState> host) {
        if (!host || (anchor_ && (host->x != anchor_->x || host->y != anchor_->y))) {
            anchor_.reset();
            position_.reset();
        }
        host_ = host;
        if (host && position_) { host->x = position_->x; host->y = position_->y; }
        return host;
    }
    void set_position(std::uint16_t x, std::uint16_t y) {
        if (!host_) return;
        anchor_ = host_;
        position_ = MillenniumDosMouseState{x, y, 0};
    }
    std::optional<MillenniumDosMouseState> current() const {
        auto value = host_;
        if (value && position_) { value->x = position_->x; value->y = position_->y; }
        return value;
    }
    void reset() { host_.reset(); anchor_.reset(); position_.reset(); }
private:
    std::optional<MillenniumDosMouseState> host_, anchor_, position_;
};

} // namespace eon

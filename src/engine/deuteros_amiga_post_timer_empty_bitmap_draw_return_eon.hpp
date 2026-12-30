#pragma once

#include "engine/deuteros_amiga_post_timer_empty_bitmap_draw_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_ship_timer_resume_eon.hpp"

namespace eon {

// $36494 restores A0 and returns to $38f6c. D2 was saved from the
// mapping word at $38f52 and its low byte selects the continuation.
[[nodiscard]] inline DeuterosPostTimerEon return_deuteros_post_timer_empty_bitmap_draw(
    const DeuterosPostTimerEmptyBitmapDrawEon& draw, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    const auto mapping = draw.index < 9 ? read(memory, 0x1c270U + draw.index * 2U, 2) : std::nullopt;
    if (!draw.accepted || !draw.eon_copied || draw.original_execution_observed
        || draw.stop_before_address != 0x36494 || draw.copied_bytes != 192
        || draw.index >= 9 || read(memory, 0x38cb8, 2) != draw.index
        || !mapping || *mapping >= 160
        || !matches(memory, 0x38f62, 0x1a, "4c13e9c4b5f6c59d952d1c1db3a3ebb8ab542c01a11a46b0dc9d4d5f2017d184")
        || !matches(memory, 0x36494, 4, "7abfb904cbd3af3d8cdf7685cf314e5f92cfb9cd1a9e72899967c7856d866b8f")) {
        out.error = "Post-timer bitmap draw return lacks its owned caller or mapping";
        return out;
    }
    out.accepted = true;
    out.index = draw.index;
    out.stop_before_address = (*mapping & 0xffU) ? 0x38f7a : 0x38062;
    return out;
}

} // namespace eon

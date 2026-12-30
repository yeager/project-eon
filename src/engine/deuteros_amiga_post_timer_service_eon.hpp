#pragma once

#include "engine/deuteros_amiga_turn_post_timer_streams_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_ship_remove_display_eon.hpp"

namespace eon {

// Advance only the source-bound services for each saved timer index.
// Unhandled services retain their exact stopping address.
[[nodiscard]] inline DeuterosPostTimerEon advance_deuteros_post_timer_services(
    DeuterosPostTimerEon timer, const DeuterosAmigaGraphicsEonCheckpoint* display,
    NativeRuntimeMemory& memory) {
    for (unsigned step = 0; step < 9 && timer.accepted
        && (timer.stop_before_address == 0x38d16 || timer.stop_before_address == 0x38e18); ++step) {
        if (timer.stop_before_address == 0x38e18) {
            const auto active = advance_deuteros_post_timer_active(timer, memory);
            if (!active.accepted) return timer;
            timer = active;
            if (timer.stop_before_address == 0x38e20) {
                if (!display) return timer;
                const auto rendered = render_deuteros_post_timer_streams(timer, *display, memory);
                if (!rendered.accepted) return timer;
                timer = resume_deuteros_post_timer_rendered(rendered, memory);
                continue;
            }
        }
        auto expired = timer.stop_before_address == 0x38e4a
            ? advance_deuteros_post_timer_active_empty_expiry(timer, memory)
            : advance_deuteros_post_timer_empty_expiry(timer, memory);
        if (!expired.accepted) expired = advance_deuteros_post_timer_ship_expiry(timer, memory);
        if (!expired.accepted) expired = advance_deuteros_post_timer_ship_gate(timer, memory);
        if (!expired.accepted) return timer;
        if (expired.stop_before_address == 0x3601a) {
            timer = expired;
            const auto prefix = advance_deuteros_post_ship_dispatch_prefix(expired, memory);
            if (!prefix.accepted) return timer;
            timer.stop_before_address = prefix.stop_before_address;
            auto group = advance_deuteros_post_ship_group(prefix, memory);
            if (!group.accepted) return timer;
            timer.stop_before_address = group.stop_before_address;
            if (group.stop_before_address == 0x36064) {
                auto counted = advance_deuteros_post_ship_counter(group, memory);
                if (!counted.accepted) return timer;
                timer.stop_before_address = counted.stop_before_address;
                if (counted.stop_before_address == 0x35c5c) {
                    counted = advance_deuteros_post_ship_group_reset(counted, memory);
                    if (!counted.accepted) return timer;
                    timer.stop_before_address = counted.stop_before_address;
                }
                if (counted.stop_before_address == 0x36078) {
                    const auto mapped = advance_deuteros_post_ship_mapping(counted, memory);
                    if (!mapped.accepted) return timer;
                    timer.stop_before_address = mapped.stop_before_address;
                    if (mapped.stop_before_address == 0x36210) {
                        const auto removed = advance_deuteros_post_ship_remove_prefix(mapped, memory);
                        if (!removed.accepted) return timer;
                        timer.stop_before_address = removed.stop_before_address;
                        const auto queued = advance_deuteros_post_ship_remove_queue(removed, memory);
                        if (queued.accepted) {
                            timer.stop_before_address = queued.stop_before_address;
                            const auto displayed = advance_deuteros_post_ship_remove_display(queued, memory);
                            if (displayed.accepted) timer.stop_before_address = displayed.stop_before_address;
                        }
                    }
                }
            }
            return timer;
        }
        timer = resume_deuteros_post_timer_empty_expiry(expired, memory);
    }
    return timer;
}

} // namespace eon

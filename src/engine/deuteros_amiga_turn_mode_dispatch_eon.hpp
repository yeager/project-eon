#pragma once

#include "engine/deuteros_amiga_turn_post_queue_flags_eon.hpp"

namespace eon {

struct DeuterosTurnModeDispatchEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t mode = 0, target = 0, stop_before_address = 0;
};

// $23e28 selects a mode handler through the longword table. Stop before
// the indirect JSR, or before the separate pause service in mode zero.
[[nodiscard]] inline DeuterosTurnModeDispatchEon advance_deuteros_turn_mode_dispatch(
    const DeuterosTurnPostQueueFlagsEon& flags, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnModeDispatchEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!flags.accepted || flags.original_execution_observed || flags.stop_before_address != 0x23e28
        || !matches(memory, 0x23e28, 0x26, "e81b50ba1a3882427e4aa58d660e351cc750e6a9d7ad434228aaafb9e00ba526"))
        return reject("Deuteros turn mode dispatch lacks its owned caller or source");
    const auto mode = read(memory, 0x22d34, 2);
    if (!mode || *mode >= 20U) return reject("Deuteros turn mode is outside the admitted table");
    result.mode = *mode;
    if (!*mode) {
        result.stop_before_address = 0x23e40;
    } else {
        if (!matches(memory, 0x22d36, 0x50, "dfa2550d47990658c87614507f3b2f7c6835c15e42d8428e54bc256f19de3311"))
            return reject("Deuteros turn mode table differs from the admitted source");
        const auto target = read(memory, 0x22d36U + *mode * 4U, 4);
        if (!target || !*target || (*target & 1U) || !memory.read_linear_range(*target, 2))
            return reject("Deuteros turn mode target is unowned");
        result.target = *target;
        result.stop_before_address = 0x23e3e;
    }
    result.accepted = true;
    return result;
}

} // namespace eon

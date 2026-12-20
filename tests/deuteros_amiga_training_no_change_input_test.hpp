#pragma once

#include "engine/deuteros_amiga_training_no_change_input_eon.hpp"

#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_training_no_change_input(
    const DeuterosAmigaTrainingNoChangeMode& mode, const DeuterosAmigaTrainingNoChangeReturn& returned,
    const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto invalid = mode;
    invalid.cache_updated = true;
    assert(!advance_deuteros_amiga_training_no_change_input(invalid, returned, std::nullopt,
        mode.host_event_count, next).accepted);
    assert(next.checksum() == memory.checksum());
    const auto input = deuteros_action_button_detail::read(memory, 0x1ffd4, 2);
    const auto result = advance_deuteros_amiga_training_no_change_input(mode, returned, std::nullopt,
        mode.host_event_count, next);
    assert(input && result.accepted && result.checkpoint.input_word == *input);
    if (*input & 3U) assert(result.checkpoint.waiting_for_release);
}
} // namespace eon::test

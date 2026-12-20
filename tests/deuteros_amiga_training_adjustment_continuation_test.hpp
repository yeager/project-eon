#pragma once

#include "engine/deuteros_amiga_training_adjustment_changed_mode_eon.hpp"
#include "engine/deuteros_amiga_training_adjustment_graphics_eon.hpp"

#include <cassert>

namespace eon::test {

// Supply the release and live memory at the mode-return boundary. Rendering
// is confined to a private copy. The public checkpoint has no graphics service.
inline void check_deuteros_amiga_training_adjustment_continuation(
    const DeuterosAmigaTrainingAdjustmentReleaseEonResult& release,
    const DeuterosAmigaTrainingAdjustmentResumeEonResult& mode,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto invalid = mode;
    invalid.original_execution_observed = true;
    assert(!advance_deuteros_amiga_training_adjustment_changed_mode(release, invalid,
        graphics, next).accepted);
    assert(next.checksum() == memory.checksum());
    if (mode.cache_updated) {
        const auto rendered = advance_deuteros_amiga_training_adjustment_changed_mode(release, mode,
            graphics, next);
        assert(rendered.accepted == (mode.value == 0x80000000U && rendered.label.accepted));
        if (rendered.accepted) {
            assert(rendered.stream.stop_before_address == 0x1ff08
                && rendered.label.stop_before_address == 0x1f3e0);
            const auto input = advance_deuteros_amiga_training_adjustment_changed_input(rendered,
                std::nullopt, release.host_event_count, next);
            assert(input.accepted);
            assert(input.checkpoint.stop_before_address == 0x20238
                || input.checkpoint.stop_before_address == 0x1f3ea
                || input.checkpoint.stop_before_address == 0x223f0
                || input.checkpoint.stop_before_address == 0x223bc);
        } else assert(next.checksum() == memory.checksum());
    }
}

} // namespace eon::test

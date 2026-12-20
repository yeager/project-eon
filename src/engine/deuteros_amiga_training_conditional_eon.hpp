#pragma once

#include "engine/deuteros_amiga_training_offscreen_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingConditionalEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::array<std::uint16_t, 3> conditions{};
    std::uint32_t stop_before_address = 0, tail_target = 0;
    std::uint32_t skipped_calls = 0;
    bool eon_resolved = false, original_execution_observed = false;
};

// $2e526 tests three words at $19d64, $19d66 and $19d68. Only the
// all-zero path is admitted here. A nonzero word would overwrite a descriptor
// and invoke $41bb4 with $8011; that compositing path needs a separate model.
[[nodiscard]] inline DeuterosAmigaTrainingConditionalEonResult
advance_deuteros_amiga_training_conditional(const DeuterosAmigaTrainingOffscreenEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingConditionalEonResult result;
    if (!previous.accepted || !previous.eon_decoded || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.source != 0x4915e || previous.source_read_end != 0x4a6f3
        || previous.destination != 0x256c0 || previous.output_bytes != 6864
        || previous.stop_before_address != 0x2e526
        || read(memory, 0x410c8, 2) != 0x2c || read(memory, 0x410ca, 2) != 0x804e
        || !matches(memory, 0x2e526, 0x3e, "1b84a1d817c7e061dfde13d930ef636e61d0f916d85d5987a014b9e350ccd8d7")) {
        result.error = "Deuteros Training conditional lacks its owned caller or offscreen result";
        return result;
    }
    for (std::uint32_t i = 0; i < result.conditions.size(); ++i) {
        const auto condition = read(memory, 0x19d64U + i * 2U, 2);
        if (!condition || *condition != 0) {
            result.error = "Deuteros Training conditional requires an unmodeled nonzero descriptor";
            return result;
        }
        result.conditions[i] = static_cast<std::uint16_t>(*condition);
    }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.skipped_calls = 3;
    result.stop_before_address = 0x2e55e;
    result.tail_target = 0x2d580;
    result.eon_resolved = result.accepted = true;
    return result;
}

} // namespace eon

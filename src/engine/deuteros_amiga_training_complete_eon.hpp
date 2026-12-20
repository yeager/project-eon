#pragma once

#include "engine/deuteros_amiga_training_numbers_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingCompleteEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t callback_pointer = 0, stop_before_address = 0;
    bool eon_applied = false, original_execution_observed = false;
};

// Restore the saved address registers, return to $242de, then publish the
// three Training state fields before the dispatcher's $22390 continuation.
[[nodiscard]] inline DeuterosAmigaTrainingCompleteEonResult
advance_deuteros_amiga_training_complete(const DeuterosAmigaTrainingNumbersEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingCompleteEonResult result;
    if (!previous.accepted || !previous.eon_rendered || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x242ca || previous.values != std::array<std::uint32_t, 4>{6000, 0, 0, 0}
        || !matches(memory, 0x242ca, 0x30, "86bdf5a2ce1b690af789e1a9339968150ad1bfad01cf2258907e29aeec458883")
        || !matches(memory, 0x2238e, 2, "6394179f6a118c5882b3d75c31a9fe011a2e8fd637e95802e25d3d782704e068")
        || read(memory, 0x1f974, 4) != previous.cursor_after) {
        result.error = "Deuteros Training completion lacks its owned return or cursor";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-training-complete-" + std::to_string(graphics.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be86},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x22d34},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 1},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222b2},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x215b6}}};
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.callback_pointer = 0x215b6;
    result.stop_before_address = 0x22390;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon

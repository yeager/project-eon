#pragma once

#include "engine/deuteros_amiga_training_complete_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingModeReturnEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t value = 0, detail = 0, stop_before_address = 0;
    bool cache_updated = false, original_execution_observed = false;
};

// $22390 calls $20aa6 when the input gate is clear. Training sets mode 1;
// the displayed value is determined by the live UI bytes, not by its selector.
[[nodiscard]] inline DeuterosAmigaTrainingModeReturnEonResult
advance_deuteros_amiga_training_mode_return(const DeuterosAmigaTrainingCompleteEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingModeReturnEonResult result;
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x22390 || previous.callback_pointer != 0x215b6
        || read(memory, 0x222b2, 4) != previous.callback_pointer || read(memory, 0x1be86, 1) != 1
        || read(memory, 0x222be, 1) != 0 || read(memory, 0x22d34, 2) != 1
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")
        || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
        || !matches(memory, 0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e")) {
        result.error = "Deuteros Training mode lacks its owned return or source";
        return result;
    }
    const auto value = read(memory, 0x19d48, 1), detail = read(memory, 0x19d1a, 1);
    const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
    if (!value || !detail || !cached_value || !cached_detail) {
        result.error = "Deuteros Training mode cache is unowned";
        return result;
    }
    result.value = 0x80000000U | *value;
    result.detail = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
    result.stop_before_address = 0x2239e;
    if (*cached_value != result.value || *cached_detail != result.detail) {
        const auto applied = memory.apply({"deuteros-training-mode-return-"
            + std::to_string(previous.generation) + "-" + std::to_string(previous.selection_sequence), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.detail}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
        result.cache_updated = true;
        result.stop_before_address = 0x20ae2;
    }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.accepted = true;
    return result;
}

} // namespace eon

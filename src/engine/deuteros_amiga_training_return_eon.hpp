#pragma once

#include "engine/deuteros_amiga_training_blit_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingReturnEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t cursor = 0, glyph_index = 0, stop_before_address = 0;
    std::array<std::uint16_t, 3> cursor_words{};
    bool eon_applied = false, original_execution_observed = false;
};

// The $2d580 RTS returns through $2e51c to $2423c. The even-byte
// $2e438 branch returns immediately. The two coordinate lookups also
// take their zero branches before the first glyph call at $24292.
[[nodiscard]] inline DeuterosAmigaTrainingReturnEonResult
advance_deuteros_amiga_training_return(const DeuterosAmigaTrainingBlitEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingReturnEonResult result;
    if (!previous.accepted || !previous.eon_copied || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.source != 0x256c0 || previous.destination != graphics.display_base + 0xe98U
        || previous.copied_bytes != 6864 || previous.stop_before_address != 0x2d5c0
        || !matches(memory, 0x2423c, 0x5c, "a3d30b70af8fe18a1ca0aaad8ec7bd20e453ecce54ea8afb5868eb96e5898407")
        || !matches(memory, 0x2e438, 0x26, "9d3b4a854ab869f19ba03ed423a7df8f33b87e14f026e5fdc8b1f13b4ee47ee0")
        || !matches(memory, 0x2d580, 0x42, "9de158cebcc92555d89d86e05ac3dae9d0396a5f2912df2f1cf11f4edbad0940")) {
        result.error = "Deuteros Training return lacks its owned caller or blit";
        return result;
    }
    const auto flags = memory.read_linear_range(0x2e432, 3);
    if (!flags || (((*flags)[0] | (*flags)[1] | (*flags)[2]) & 1U)) {
        result.error = "Deuteros Training return requires the unmodeled flagged branch";
        return result;
    }
    if (read(memory, 0x19dfc, 2) != 0 || read(memory, 0x19dc6, 2) != 0) {
        result.error = "Deuteros Training return requires an unmodeled coordinate lookup";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-training-return-" + std::to_string(graphics.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x241ce},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0xfb},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x241d0},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0xc9},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x241d2},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x29}}};
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.cursor = 0x241cc;
    result.glyph_index = 0x22;
    result.cursor_words = {0xfb, 0xc9, 0x29};
    result.stop_before_address = 0x24292;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon

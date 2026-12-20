#pragma once

#include "engine/deuteros_amiga_training_slot_six_eon.hpp"
#include "engine/deuteros_amiga_training_input_wait_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingSlotSixReturnEonResult {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    bool cache_updated = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t value = 0, detail = 0, stop_before_address = 0;
};

// $24218 returns to the JSR (A0) caller at $22390. Admit only the
// clear-gate, active Training-mode path into $20aa6. A changed cache stops
// at the separate text service; no rendering or host event is invented.
[[nodiscard]] inline DeuterosAmigaTrainingSlotSixReturnEonResult
advance_deuteros_amiga_training_slot_six_return(
    const DeuterosAmigaTrainingSlotSixEonResult& action,
    const DeuterosAmigaTrainingSlotSixPaletteEonResult& palette,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingSlotSixReturnEonResult result;
    if (!action.accepted || !action.eon_applied || action.original_execution_observed
        || !palette.accepted || !palette.eon_load_rgb4 || palette.original_execution_observed
        || !graphics.generation || action.generation != graphics.generation
        || palette.generation != action.generation || !action.host_event_count
        || palette.host_event_count != action.host_event_count
        || action.return_address != 0x24218 || action.stop_before_address != 0x24214
        || palette.stop_before_address != 0x24218 || palette.viewport != 0x12e12
        || palette.viewport != action.viewport || action.color_count != 5
        || palette.source != action.palette_source || action.toggle_after > 1
        || action.toggle_before != (action.toggle_after ^ 1U)
        || action.palette_source != (action.toggle_after ? 0x1ed4cU : 0x1ed24U)
        || !graphics.library_token || action.library_token != graphics.library_token
        || palette.library_token != graphics.library_token
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x241e8, 1) != action.toggle_after
        || read(memory, 0x222be, 1) != 0 || read(memory, 0x1be86, 1) != 1
        || !matches(memory, 0x241ea, 0x30, "13c5831c218b965601d1e0daceb507255b301315e89da2fd4df320ef844d7a66")
        || !matches(memory, 0x2238e, 0x22, "cc779ea27f0da7ca8aa54e905e36dfa17616eb2efc99560da8f485f48c09d3c3")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")
        || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
        || !matches(memory, 0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e")) {
        result.error = "Training slot six return lacks its owned palette, caller or mode";
        return result;
    }
    const auto value = read(memory, 0x19d48, 1), detail = read(memory, 0x19d1a, 1);
    const auto colors = memory.read_linear_range(palette.source, 10);
    if (!colors) { result.error = "Training slot six palette source is unowned"; return result; }
    for (std::size_t i = 0; i < palette.rgb4.size(); ++i) {
        const auto color = static_cast<std::uint16_t>((std::uint16_t{(*colors)[i * 2U]} << 8U)
            | (*colors)[i * 2U + 1U]);
        if ((color & 0xf000U) || color != palette.rgb4[i]) {
            result.error = "Training slot six palette source changed"; return result;
        }
    }
    const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
    if (!value || !detail || !cached_value || !cached_detail) {
        result.error = "Training slot six mode cache is unowned"; return result;
    }
    result.value = 0x80000000U | *value;
    result.detail = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
    result.stop_before_address = 0x2239e;
    if (*cached_value != result.value || *cached_detail != result.detail) {
        const auto applied = memory.apply({"deuteros-training-slot-six-mode-"
            + std::to_string(action.generation) + "-" + std::to_string(action.host_event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.detail}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
        result.cache_updated = true; result.stop_before_address = 0x20ae2;
    }
    result.generation = action.generation; result.host_event_count = action.host_event_count;
    result.accepted = result.eon_applied = true;
    return result;
}

// The unchanged mode reaches the shared input wait. A changed mode must
// first complete its separate text service; this entry cannot skip it.
[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance_deuteros_amiga_training_slot_six_input(
    const DeuterosAmigaTrainingSlotSixReturnEonResult& mode,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!mode.accepted || !mode.eon_applied || mode.original_execution_observed || mode.cache_updated
        || !mode.generation || !mode.host_event_count || mode.stop_before_address != 0x2239e
        || read(memory, 0x1be86, 1) != 1 || read(memory, 0x1be88, 4) != mode.value
        || read(memory, 0x1be8c, 4) != mode.detail) {
        DeuterosAmigaActionInputReturnEonResult result;
        result.error = "Training slot six input lacks its unchanged mode return"; return result;
    }
    return deuteros_training_input_wait_detail::advance(mode.generation, mode.host_event_count,
        waiting, host_event_count, memory);
}

} // namespace eon

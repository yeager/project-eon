#pragma once

#include "engine/deuteros_amiga_training_control_dispatch_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingSlotSixEonResult {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t palette_source = 0, viewport = 0, library_token = 0;
    std::uint32_t call_address = 0, return_address = 0, stop_before_address = 0;
    std::uint16_t color_count = 0;
    std::uint8_t toggle_before = 0, toggle_after = 0;
};

// The seventh Training rectangle selects index 21 ($241ea). This consumes
// the already admitted dispatch and stops before the graphics.library vector.
// The caller must handle the rectangle selection and pre-dispatch separately.
[[nodiscard]] inline DeuterosAmigaTrainingSlotSixEonResult
advance_deuteros_amiga_training_slot_six(
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingSlotSixEonResult result;
    const auto row = memory.read_linear_range(0x21600, 12);
    const auto toggle = read(memory, 0x241e8, 1);
    if (!button.eon_applied || button.original_execution_observed || !button.generation
        || button.generation != graphics.generation || !button.host_event_count
        || button.stop_before_address != 0x22354 || !(button.input_word & 1U)
        || button.pointer_x < 232 || button.pointer_x >= 246 || button.pointer_y < 128 || button.pointer_y >= 133
        || !row || !toggle || *toggle > 1 || !graphics.library_token
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x22292, 4) != 2 || read(memory, 0x2229e, 2) != 21
        || dispatch.sequence != button.host_event_count || dispatch.selector_identity != 2
        || dispatch.selector_index != 21 || dispatch.action_target != 0x241ea
        || (dispatch.mode_word != 0 && dispatch.mode_word != 1 && dispatch.mode_word != 3)
        || dispatch.selected_row_address != (dispatch.mode_word
            ? 0x3f7faU + (0x13U + dispatch.mode_word) * 14U : 0U)
        || dispatch.stop_before_address != 0x2238e || dispatch.original_action_call_executed
        || read(memory, 0x222be, 1) != 0 || read(memory, 0x3f77c, 2) != dispatch.mode_word
        || read(memory, 0x3f752, 1) != 0 || read(memory, 0x1c396, 1) != 0
        || read(memory, 0x3f7be, 2) != dispatch.flags_after
        || !matches(memory, 0x215b6, 86, "b7ed473eb7e95227099c0232bec2a4e1ab7fcf7707ecdfcc91757af6d80c1834")
        || !matches(memory, 0x21304, 4, "52523b69a3e4b7be28c0bd79f8bb2fe61371d50a9b48669f85aecd58678b0d77")
        || !matches(memory, 0x22354, 60, "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c")
        || !matches(memory, 0x241ea, 0x30, "13c5831c218b965601d1e0daceb507255b301315e89da2fd4df320ef844d7a66")
        || !matches(memory, 0x3f780, 0x2a, "db750d3384eb3c4004750124c026808a0afbcc31d17280dd2fc5aa3b3e698ee5")) {
        result.error = "Training slot six lacks its owned dispatch or palette caller"; return result;
    }
    // The row is source-locked above. Decode its words independently of the
    // host's event coordinates and confirm the selected record.
    const auto word = [&row](std::size_t n) {
        return (std::uint32_t{(*row)[n]} << 8U) | (*row)[n + 1U];
    };
    if (word(0) != 232 || word(2) != 246 || word(4) != 128 || word(6) != 133
        || word(8) != 2 || word(10) != 21) {
        result.error = "Training slot six rectangle differs"; return result;
    }
    const auto after = static_cast<std::uint8_t>(*toggle ^ 1U);
    const auto applied = memory.apply({"deuteros-training-slot-six-"
        + std::to_string(button.generation) + "-" + std::to_string(button.host_event_count), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x241e8}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, after}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = button.generation; result.host_event_count = button.host_event_count;
    result.toggle_before = static_cast<std::uint8_t>(*toggle); result.toggle_after = after;
    result.palette_source = after ? 0x1ed4cU : 0x1ed24U;
    result.viewport = 0x12e12; result.library_token = graphics.library_token;
    result.color_count = 5; result.call_address = 0x24214; result.return_address = 0x24218;
    result.stop_before_address = 0x24214; result.accepted = result.eon_applied = true;
    return result;
}

struct DeuterosAmigaTrainingSlotSixPaletteEonResult {
    bool accepted = false, eon_load_rgb4 = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t viewport = 0, source = 0, library_token = 0, stop_before_address = 0;
    std::array<std::uint16_t, 5> rgb4{};
};

// LoadRGB4 is void. Capture only the five owned words passed by $24214.
// The receipt belongs to this viewport; it says nothing about display DMA.
[[nodiscard]] inline DeuterosAmigaTrainingSlotSixPaletteEonResult
advance_deuteros_amiga_training_slot_six_palette(const DeuterosAmigaTrainingSlotSixEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingSlotSixPaletteEonResult result;
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.host_event_count
        || previous.stop_before_address != 0x24214 || previous.call_address != 0x24214
        || previous.return_address != 0x24218 || previous.viewport != 0x12e12 || previous.color_count != 5
        || previous.toggle_after > 1 || previous.toggle_before != (previous.toggle_after ^ 1U)
        || previous.palette_source != (previous.toggle_after ? 0x1ed4cU : 0x1ed24U)
        || read(memory, 0x241e8, 1) != previous.toggle_after
        || !graphics.library_token || previous.library_token != graphics.library_token
        || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x241ea, 0x30, "13c5831c218b965601d1e0daceb507255b301315e89da2fd4df320ef844d7a66")) {
        result.error = "Training slot six palette lacks its owned caller or library"; return result;
    }
    const auto colors = memory.read_linear_range(previous.palette_source, 10);
    if (!colors) { result.error = "Training slot six palette is unowned"; return result; }
    for (std::size_t i = 0; i < result.rgb4.size(); ++i) {
        const auto color = static_cast<std::uint16_t>((std::uint16_t{(*colors)[i * 2U]} << 8U)
            | (*colors)[i * 2U + 1U]);
        if (color & 0xf000U) { result.error = "Training slot six palette is not RGB4"; return result; }
        result.rgb4[i] = color;
    }
    result.generation = previous.generation; result.host_event_count = previous.host_event_count;
    result.viewport = previous.viewport; result.source = previous.palette_source;
    result.library_token = graphics.library_token; result.stop_before_address = 0x24218;
    result.eon_load_rgb4 = result.accepted = true;
    return result;
}

} // namespace eon

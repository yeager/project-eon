#pragma once

#include "engine/deuteros_amiga_training_adjustment_changed_mode_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaTrainingAdjustmentGraphicsEonResult {
    bool accepted = false, eon_sprite_updated = false, original_graphics_return_observed = false;
    std::string error;
    DeuterosAmigaActionInputReturnEonCheckpoint resumed;
};

namespace deuteros_training_adjustment_graphics_detail {
// The caller validates its own mode/label boundary before entering here.
[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentGraphicsEonResult
advance(const DeuterosAmigaActionInputReturnEonCheckpoint& pending, std::uint64_t generation,
    std::uint64_t release_event, std::uint32_t mode_value, std::uint32_t mode_detail,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingAdjustmentGraphicsEonResult result;
    const auto& g = graphics.checkpoint();
    const auto input = read(memory, 0x1ffd4, 2), value = read(memory, 0x19d48, 1);
    const auto detail = read(memory, 0x19d1a, 1);
    if (!release_event || !g.generation || generation != g.generation
        || !pending.eon_applied || pending.original_execution_observed || pending.waiting_for_release
        || pending.selector_resumed || pending.stop_before_address != 0x20238
        || pending.generation != g.generation || pending.host_event_count < release_event
        || !input || *input != pending.input_word || !value || !detail
        || mode_value != (0x80000000U | *value)
        || mode_detail != 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U)
        || read(memory, 0x1be86, 1) != 1 || read(memory, 0x1be88, 4) != mode_value
        || read(memory, 0x1be8c, 4) != mode_detail || read(memory, 0x222be, 1) != 0
        || read(memory, 0x1ffd8, 1) != 0 || read(memory, 0x12fec, 4) != g.library_token
        || g.title_sprite_descriptor != 0x1ffda || g.title_sprite_image_address != 0x1ffe6
        || !matches(memory, 0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
        || !matches(memory, 0x20238, 0x26, "197bd1cfa04de53069f1521f9cdcedab3f9d35ac9341efb2493f69ecfd84c2fd")
        || !matches(memory, 0x200dc, 0x1e, "6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f")
        || !matches(memory, 0x200fa, 0x1c, "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40")
        || !matches(memory, 0x20118, 0xa8, "9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3")
        || !matches(memory, 0x223aa, 0x10, "a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24")) {
        result.error = "Training adjustment graphics lacks its owned mode or sprite";
        return result;
    }
    auto next = memory;
    auto next_graphics = graphics;
    const auto applied = next.apply({"deuteros-training-adjustment-sprite-" + std::to_string(g.generation)
        + "-" + std::to_string(pending.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2008e}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, 0x1ffe6},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd8}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 1}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    try {
        if (!next_graphics.reenter_title_change_sprite(0x1ffda, 0x1ffe6, g.library_token, next)
            || !next_graphics.reenter_title_move_sprite(0x12e12, 0x1ffda, g.title_sprite_x,
                g.title_sprite_y, g.library_token, next)) {
            result.error = "Training adjustment sprite is outside the owned graphics subset"; return result;
        }
        next_graphics.advance_title_sprite_control_eon(next);
        if (!next_graphics.advance_title_sprite_list_eon(next)) {
            result.error = "Training adjustment sprite list is outside the owned graphics subset"; return result;
        }
    } catch (const std::exception& error) { result.error = error.what(); return result; }
    const auto cleared = next.apply({"deuteros-training-adjustment-graphics-return-" + std::to_string(g.generation)
        + "-" + std::to_string(pending.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!cleared.accepted) { result.error = cleared.error; return result; }
    result.resumed = pending;
    result.resumed.selector_resumed = !(*input & 2U);
    result.resumed.stop_before_address = result.resumed.selector_resumed ? 0x223f0U : 0x223bcU;
    result.eon_sprite_updated = result.accepted = true;
    memory = std::move(next); graphics = std::move(next_graphics);
    return result;
}
} // namespace deuteros_training_adjustment_graphics_detail


// Unchanged cache: the release resumes directly at the input wait.
[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentGraphicsEonResult
advance_deuteros_amiga_training_adjustment_graphics(
    const DeuterosAmigaActionInputReturnEonCheckpoint& pending,
    const DeuterosAmigaTrainingAdjustmentReleaseEonResult& release,
    const DeuterosAmigaTrainingAdjustmentResumeEonResult& mode,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    if (!release.accepted || !release.eon_applied || release.original_execution_observed
        || release.stop_before_address != 0x22390 || !mode.accepted || mode.cache_updated
        || mode.original_execution_observed || mode.stop_before_address != 0x2239e
        || mode.generation != release.generation || mode.host_event_count != release.host_event_count) {
        DeuterosAmigaTrainingAdjustmentGraphicsEonResult result;
        result.error = "Training adjustment graphics lacks its unchanged mode return";
        return result;
    }
    return deuteros_training_adjustment_graphics_detail::advance(pending, release.generation,
        release.host_event_count, mode.value, mode.detail, graphics, memory);
}

// Changed cache: the source-backed label must have completed before the
// input wait can call $20238. No sprite operation occurs at $20ae2.
[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentGraphicsEonResult
advance_deuteros_amiga_training_adjustment_changed_graphics(
    const DeuterosAmigaActionInputReturnEonCheckpoint& pending,
    const DeuterosAmigaTrainingAdjustmentReleaseEonResult& release,
    const DeuterosAmigaTrainingAdjustmentResumeEonResult& mode,
    const DeuterosAmigaTrainingAdjustmentChangedModeEonResult& rendered,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    if (!release.accepted || !release.eon_applied || release.original_execution_observed
        || release.stop_before_address != 0x22390 || !mode.accepted || !mode.cache_updated
        || mode.original_execution_observed || mode.stop_before_address != 0x20ae2
        || mode.generation != release.generation || mode.host_event_count != release.host_event_count
        || !rendered.accepted || rendered.generation != release.generation
        || rendered.host_event_count != release.host_event_count
        || !rendered.stream.accepted || !rendered.stream.eon_rendered
        || rendered.stream.original_execution_observed || rendered.stream.generation != release.generation
        || rendered.stream.stop_before_address != 0x1ff08
        || !rendered.text.accepted || !rendered.text.eon_rendered
        || rendered.text.original_execution_observed || rendered.text.generation != release.generation
        || !rendered.label.accepted || !rendered.label.eon_rendered
        || rendered.label.original_execution_observed || rendered.label.generation != release.generation
        || rendered.label.stop_before_address != 0x1f3e0
        || rendered.label.selection_sequence != rendered.stream.selection_sequence
        || rendered.text.selection_sequence != rendered.stream.selection_sequence
        || deuteros_action_button_detail::read(memory, 0x1f974, 4) != rendered.label.cursor_after) {
        DeuterosAmigaTrainingAdjustmentGraphicsEonResult result;
        result.error = "Training adjustment graphics lacks its completed changed-mode label";
        return result;
    }
    return deuteros_training_adjustment_graphics_detail::advance(pending, release.generation,
        release.host_event_count, mode.value, mode.detail, graphics, memory);
}

} // namespace eon

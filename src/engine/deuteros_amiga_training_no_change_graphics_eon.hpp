#pragma once

#include "engine/deuteros_amiga_training_no_change_input_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaTrainingNoChangeGraphicsReturn {
    bool accepted = false;
    std::string error;
    DeuterosAmigaActionInputReturnEonCheckpoint resumed;
    bool eon_sprite_updated = false, original_graphics_return_observed = false;
};

// $20238 activates the sprite when its flag is clear. Only the existing
// bounded Eon graphics capability supplies the virtual sprite operation.
[[nodiscard]] inline DeuterosAmigaTrainingNoChangeGraphicsReturn
advance_deuteros_amiga_training_no_change_graphics_return(const DeuterosAmigaActionInputReturnEonCheckpoint& pending,
    const DeuterosAmigaTrainingNoChangeReturn& returned,
    const DeuterosAmigaTrainingNoChangeMode& mode,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingNoChangeGraphicsReturn result;
    const auto& g = graphics.checkpoint();
    const auto input = read(memory, 0x1ffd4, 2), value = read(memory, 0x19d48, 1);
    const auto detail = read(memory, 0x19d1a, 1);
    if (!pending.eon_applied || pending.original_execution_observed || pending.waiting_for_release
        || pending.selector_resumed || pending.stop_before_address != 0x20238
        || !returned.accepted || returned.original_execution_observed || returned.stop_before_address != 0x22398
        || returned.next_target != 0x20aa6 || !mode.accepted || mode.cache_updated
        || mode.generation != returned.generation || mode.host_event_count != returned.host_event_count
        || !g.generation || pending.generation != g.generation || mode.generation != g.generation
        || pending.host_event_count < mode.host_event_count
        || !input || *input != pending.input_word || !value || !detail || read(memory, 0x1be86, 1) != 1
        || read(memory, 0x1be88, 4) != (0x80000000U | *value)
        || read(memory, 0x1be8c, 4) != 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U)
        || read(memory, 0x222be, 1) != 0 || read(memory, 0x1ffd8, 1) != 0
        || read(memory, 0x12fec, 4) != g.library_token || g.title_sprite_descriptor != 0x1ffda
        || g.title_sprite_image_address != 0x1ffe6
        || !matches(memory, 0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
        || !matches(memory, 0x20238, 0x26, "197bd1cfa04de53069f1521f9cdcedab3f9d35ac9341efb2493f69ecfd84c2fd")
        || !matches(memory, 0x200dc, 0x1e, "6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f")
        || !matches(memory, 0x200fa, 0x1c, "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40")
        || !matches(memory, 0x20118, 0xa8, "9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3")
        || !matches(memory, 0x223aa, 0x10, "a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24")) {
        result.error = "Deuteros Training graphics return lacks its owned gate, source or sprite";
        return result;
    }
    auto next = memory;
    auto next_graphics = graphics;
    const auto applied = next.apply({"deuteros-training-graphics-activate-" + std::to_string(g.generation)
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
            result.error = "Deuteros Training sprite is outside the owned graphics subset"; return result;
        }
        next_graphics.advance_title_sprite_control_eon(next);
        if (!next_graphics.advance_title_sprite_list_eon(next)) {
            result.error = "Deuteros Training sprite list is outside the owned graphics subset"; return result;
        }
    } catch (const std::exception& error) { result.error = error.what(); return result; }
    const auto cleared = next.apply({"deuteros-training-graphics-return-" + std::to_string(g.generation)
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

} // namespace eon

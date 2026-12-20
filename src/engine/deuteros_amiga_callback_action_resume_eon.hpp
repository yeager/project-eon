#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

struct DeuterosAmigaActionResumeEonCheckpoint {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t pointer_x = 0, pointer_y = 0, sprite_x = 0, sprite_y = 0;
    bool eon_applied = false, original_execution_observed = false;
    bool original_graphics_return_observed = false;
};

struct DeuterosAmigaActionResumeEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaActionResumeEonCheckpoint checkpoint;
};

// $23fc6 restores the window and sprite, then tail-calls $20118.
// The graphics calls use Eon's virtual sprite policy, not an observed ROM return.
[[nodiscard]] inline DeuterosAmigaActionResumeEonResult
advance_deuteros_amiga_action_resume(const DeuterosAmigaActionButtonEonCheckpoint& wait,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionResumeEonResult result;
    const auto& g = graphics.checkpoint();
    const auto x = read(memory, 0x1ffc8, 2), y = read(memory, 0x1ffce, 2);
    const auto dx = read(memory, 0x1ee10, 2), dy = read(memory, 0x1ee12, 2);
    const auto xl = read(memory, 0x1ffca, 2), xu = read(memory, 0x1ffcc, 2);
    const auto yl = read(memory, 0x1ffd0, 2), yu = read(memory, 0x1ffd2, 2);
    const auto window = read(memory, 0x20276, 2);
    if (!wait.eon_applied || wait.phase != DeuterosAmigaActionButtonPhase::restored
        || wait.stop_before_address != 0x23fc6 || !wait.restored_planar
        || !wait.generation || wait.generation != g.generation || !wait.host_event_count
        || read(memory, 0x202bc, 2) != wait.saved_word || !x || !y || !dx || !dy
        || !xl || !xu || !yl || !yu || !window
        || read(memory, 0x1ffd8, 1) != 0 || read(memory, 0x1ffd9, 1) != 1
        || read(memory, 0x12fec, 4) != g.library_token
        || !matches(memory, 0x23fc6, 0x1a, "cce1acc69cbdefba0ed3be6e1610b1fcef93b46093dc04aecf5d22886c3cc9f8")
        || !matches(memory, 0x20510, 0x26, "60ee2fcb4a18f62cd2066aba2429e760a64f14cd3f07f3cfe8467972030008bc")
        || !matches(memory, 0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
        || !matches(memory, 0x20238, 0x26, "197bd1cfa04de53069f1521f9cdcedab3f9d35ac9341efb2493f69ecfd84c2fd")
        || !matches(memory, 0x200dc, 0x1e, "6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f")
        || !matches(memory, 0x20118, 0xa8, "9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3")) {
        result.error = "Deuteros action resume lacks owned caller, pointer or sprite state";
        return result;
    }
    const auto clamp_step = [](std::uint32_t position, std::uint32_t delta,
                                std::uint32_t lower, std::uint32_t upper) {
        const auto next = static_cast<std::uint16_t>(position + delta);
        if (delta & 0x8000U) return (next & 0x8000U) || next < lower
            ? static_cast<std::uint16_t>(lower) : next;
        return next >= upper ? static_cast<std::uint16_t>(upper) : next;
    };
    const auto px = clamp_step(0x4a, *dx, *xl, *xu);
    const auto py = clamp_step(*y, *dy, *yl, *yu);
    const auto sx = static_cast<std::uint16_t>(static_cast<std::uint16_t>(px - 16U) >> 1U);
    const auto sy = static_cast<std::uint16_t>(py - 6U);
    auto next = memory;
    auto next_graphics = graphics;
    const auto applied = next.apply({"deuteros-action-resume-" + std::to_string(wait.generation)
        + "-" + std::to_string(wait.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x4a},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c4}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2027e}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0xf690},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20280}, MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 1},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2027c}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, *window},
        {6, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2008e}, MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1ffe6},
        {7, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd8}, MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
    }});
    if (!applied.accepted) { result.error = applied.error; return result; }
    try {
        if (!next_graphics.reenter_title_change_sprite(0x1ffda, 0x1ffe6, g.library_token, next)) {
            result.error = "Deuteros action ChangeSprite is outside the owned path"; return result;
        }
        const auto positioned = next.apply({"deuteros-action-resume-position-"
            + std::to_string(wait.generation) + "-" + std::to_string(wait.host_event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9}, MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, px},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, py},
        }});
        if (!positioned.accepted) { result.error = positioned.error; return result; }
        if (!next_graphics.reenter_title_move_sprite(0x12e12, 0x1ffda, sx, sy, g.library_token, next)) {
            result.error = "Deuteros action MoveSprite is outside the owned path"; return result;
        }
        next_graphics.advance_title_sprite_control_eon(next);
        if (!next_graphics.advance_title_sprite_list_eon(next)) {
            result.error = "Deuteros action sprite list is outside the owned path"; return result;
        }
    } catch (const std::exception& error) { result.error = error.what(); return result; }
    result.checkpoint = {wait.generation, wait.host_event_count, 0x22390, px, py, sx, sy, true, false, false};
    memory = std::move(next);
    graphics = std::move(next_graphics);
    result.accepted = true;
    return result;
}
} // namespace eon

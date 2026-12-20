#pragma once

#include "engine/millennium_dos_file_panel_entry.hpp"
#include "engine/millennium_dos_file_panel_caller.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

enum class MillenniumDosFilePanelMousePolicy { pending, no_dos_mouse, eon_int33_function_three };

// Eon's native continuation represents the two near returns at $742b and
// $76e9. It does not claim an observed original SS:SP or original CPU stack.
struct MillenniumDosFilePanelInputCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t cs = 0, instruction = 0, target = 0;
    MillenniumDosFilePanelMousePolicy mouse_policy = MillenniumDosFilePanelMousePolicy::pending;
};

namespace detail {
[[nodiscard]] inline bool file_panel_input_code(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    for (const auto& [start, count] : {std::pair{0xca37U, 1U}, {0x741dU, 0x38U},
             {0x76cfU, 0x21U}, {0x09faU, 0x2aU}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return false;
    return true;
}
[[nodiscard]] inline std::optional<std::uint16_t> file_panel_input_word(
    const NativeRuntimeMemory& memory, std::uint16_t seg, unsigned at) {
    if (!seg || at >= 0xffffU) return std::nullopt;
    const auto lo = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    const auto hi = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at + 1U));
    if (!lo || !hi) return std::nullopt;
    return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
}
} // namespace detail

// The owned $7415 dispatcher path calls $c980 at $7428. Its RET at $ca37
// resumes $742b, which saves the hit lists and activates the file panel.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelInputCheckpoint>
finish_millennium_dos_file_panel_list(NativeRuntimeMemory& memory, std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.cx != 0x7415 || prior.next_instruction != 0xca37 || prior.next_target
        || prior.si != 0xc652 || prior.remaining || !detail::file_panel_input_code(memory, prior.game_segment, game)
        || detail::file_panel_input_word(memory, prior.game_segment, 0x75aa) != 0x7415) return std::nullopt;
    const auto step = activate_millennium_dos_file_panel(memory, prior.game_segment, game, true);
    if (!step) return std::nullopt;
    return MillenniumDosFilePanelInputCheckpoint{prior.generation, prior.game_segment, step->instruction, step->target};
}

// Error reentry jumps to $c980 with the $76e9 return still pending.
// $ca37 consumes it directly. The initial $742b activation must not run again.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
finish_millennium_dos_file_error_reinit_list(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || (prior.cx != 0x7511 && prior.cx != 0x7519)
        || !millennium_dos_file_panel_owned_caller(memory, prior.game_segment, game, prior.cx)
        || prior.next_instruction != 0xca37 || prior.next_target || prior.si != 0xc652 || prior.remaining
        || !detail::file_panel_input_code(memory, prior.game_segment, game)
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0) return std::nullopt;
    auto next = prior;
    next.next_instruction = 0x76e9; next.next_target = 0x0b76;
    return next;
}

// $09fa's no-device path returns BX=0 and the stored coordinates. Its
// hardware path accepts an Eon function-3 sample. Keyboard emulation is
// a separate service and remains unadmitted here.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelInputCheckpoint>
poll_millennium_dos_file_panel_mouse(NativeRuntimeMemory& memory, std::span<const std::uint8_t> game,
    const MillenniumDosFilePanelInputCheckpoint& prior, std::optional<MillenniumDosMouseState> mouse) {
    if (!prior.generation || prior.instruction != 0x744d || prior.target != 0x09fa
        || !detail::file_panel_input_code(memory, prior.cs, game)) return std::nullopt;
    const auto enabled = memory.read_dos_owned_byte(prior.cs, 0x07d9);
    if (!enabled) return std::nullopt;
    std::uint16_t buttons = 0;
    auto next = prior;
    if (*enabled) {
        const auto keyboard = memory.read_dos_owned_byte(prior.cs, 0x07f9);
        if (!keyboard || *keyboard == 1 || !mouse || mouse->x > 0x3fc || mouse->y > 255 || mouse->buttons > 7
            || !detail::file_panel_input_word(memory, prior.cs, 0x07de)
            || !detail::file_panel_input_word(memory, prior.cs, 0x07e0)) return std::nullopt;
        NativeRuntimeEffectBatch effects{"file-panel-mouse-" + std::to_string(memory.revision()), true, {}};
        for (const auto& [at, value] : {std::pair{0x07deU, mouse->x}, {0x07e0U, mouse->y}})
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, prior.cs, at}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, value});
        if (!memory.apply(effects).accepted) return std::nullopt;
        buttons = mouse->buttons;
        next.mouse_policy = MillenniumDosFilePanelMousePolicy::eon_int33_function_three;
    } else {
        if (!detail::file_panel_input_word(memory, prior.cs, 0x07da)
            || !detail::file_panel_input_word(memory, prior.cs, 0x07dc)) return std::nullopt;
        next.mouse_policy = MillenniumDosFilePanelMousePolicy::no_dos_mouse;
    }
    const auto step = resume_millennium_dos_file_panel_mouse_wait(static_cast<std::uint8_t>(buttons));
    next.instruction = step.instruction; next.target = step.target;
    return next;
}

// $7454 returns to $76e9, whose cursor-release service remains pending.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelInputCheckpoint>
return_millennium_dos_file_panel_input(const NativeRuntimeMemory& memory, std::span<const std::uint8_t> game,
    const MillenniumDosFilePanelInputCheckpoint& prior) {
    if (!prior.generation || prior.mouse_policy == MillenniumDosFilePanelMousePolicy::pending
        || prior.instruction != 0x7454 || prior.target || !detail::file_panel_input_code(memory, prior.cs, game))
        return std::nullopt;
    auto next = prior; next.instruction = 0x76e9; next.target = 0x0b76;
    return next;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_f4_ega_screen_restore.hpp"
#include "data/sha256.hpp"

namespace eon {

// The busy branch is entered by both F9 and F10 before the ordinary
// button test. The bulletin, cursor and screen operations have separate
// callers and must finish in that order.
enum class MillenniumDosBusyBulletinWait { release_keypad, release_space, press, complete };

struct MillenniumDosBusyBulletinStep {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
    MillenniumDosBusyBulletinWait wait = MillenniumDosBusyBulletinWait::release_keypad;
};

[[nodiscard]] inline bool millennium_dos_busy_bulletin_code_owned(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation
        || sequence.map_function_nine == sequence.map_function_ten
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    for (const auto& [start, count] : {std::pair{0x73d2U, 0x3dU}, {0x4111U, 0x13U},
             {0x4193U, 0x17U}, {0xbe28U, 0x10U}, {0x0b9dU, 0x3aU},
             {0x0ae3U, 0x1aU}, {0x4bf7U, 0x70U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return false;
    return true;
}

// The returned $73f1 call still requires the complete $be28 display.
[[nodiscard]] inline MillenniumDosBusyBulletinStep begin_millennium_dos_busy_bulletin(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosBusyBulletinStep out;
    out.error = "Busy bulletin requires the owned $73d2 pending branch";
    if (!millennium_dos_busy_bulletin_code_owned(game, prior, memory)
        || prior.next_instruction != 0x73d2 || prior.next_target
        || memory.read_dos_owned_byte(prior.game_segment, 0xda41).value_or(0) == 0) return out;
    const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0xa19e);
    const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0xa19f);
    if (!lo || !hi) return out;
    if (!*lo && !*hi) {
        const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
            const auto a = memory.read_dos_owned_byte(prior.game_segment, at);
            const auto b = memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at + 1U));
            if (!a || !b) return std::nullopt;
            return static_cast<std::uint16_t>(*a | (static_cast<unsigned>(*b) << 8U));
        };
        const auto tick = word(0x40f5), a = word(0x40d9), b = word(0x40db);
        if (!tick || !a || !b) return out;
        out.effects = {"millennium-busy-bulletin-reset-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
                width, NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        put(0x4037, W::byte, 0); put(0x40fb, W::byte, 0);
        put(0x40ef, W::word, *tick); put(0x40f1, W::word, *a); put(0x40f3, W::word, *b);
    }
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x73f1;
    out.checkpoint.next_target = 0xbe28;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $0b9d waits for release and a new press. Keyboard mode first drains
// keypad 5 and then Space; mouse mode tests only the left button.
[[nodiscard]] inline MillenniumDosBusyBulletinStep advance_millennium_dos_busy_bulletin_wait(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, MillenniumDosBusyBulletinWait phase,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosBusyBulletinStep out;
    out.error = "Busy bulletin wait requires the owned $73f4 input call";
    if (!millennium_dos_busy_bulletin_code_owned(game, prior, memory)
        || prior.next_instruction != 0x73f4 || prior.next_target != 0x0b9d) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return out;
    out.checkpoint = prior;
    out.wait = phase;
    using P = MillenniumDosBusyBulletinWait;
    if (*keyboard) {
        const auto keypad = byte(0x2f36), space = byte(0x2f23);
        if (!keypad || !space) return out;
        if (phase == P::release_keypad && !*keypad) out.wait = P::release_space;
        else if (phase == P::release_space) out.wait = *space ? P::release_keypad : P::press;
        else if (phase == P::press && (*keypad || *space)) out.wait = P::complete;
        else if (phase == P::complete) return out;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return out;
        if (phase == P::release_keypad && !(mouse->buttons & 1U)) out.wait = P::press;
        else if (phase == P::press && (mouse->buttons & 1U)) out.wait = P::complete;
        else if (phase != P::release_keypad && phase != P::press) return out;
    }
    if (out.wait == P::complete) {
        out.checkpoint.next_instruction = 0x73fe;
        out.checkpoint.next_target = 0x0ae3;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

// $7401 restores the screen saved by the nested bulletin's $be31
// call. The VGA port changes must be committed separately.
[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_busy_bulletin_screen(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    MillenniumDosF4SavedScreen saved) {
    MillenniumDosF4EgaScreenRestore out;
    out.error = "Busy bulletin restore requires the owned $7401 caller and saved EGA buffer";
    if (!millennium_dos_busy_bulletin_code_owned(game, prior, memory)
        || prior.next_instruction != 0x7401 || prior.next_target != 0x4bf7 || !saved.segment
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults)
        return out;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (byte(0xda41).value_or(0) == 0 || byte(0xda05) != 4 || byte(0x07d8) != 0
        || word(0x0107) != 0xa000 || word(0x010a) != saved.offset || word(0x010c) != saved.segment
        || saved.offset > 0x4200U) return out;
    out.effects = {"millennium-busy-bulletin-screen-restore-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    out.effects.effects.reserve(0xbe00);
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned i = 0; i < 0x2f80U; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, saved.segment,
            static_cast<std::uint32_t>(saved.offset) + plane * 0x2f80U + i});
        if (!value) { out.effects = {}; return out; }
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b40U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
    }
    out.next_instruction = 0x7401;
    out.accepted = true;
    out.error.clear();
    return out;
}

// Call only after the owned $4bf7 screen restore has completed.
[[nodiscard]] inline MillenniumDosBusyBulletinStep finish_millennium_dos_busy_bulletin(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, const MillenniumDosF4EgaScreenRestore& restore) {
    MillenniumDosBusyBulletinStep out;
    out.error = "Busy bulletin return requires the owned $7401 screen restore";
    if (!millennium_dos_busy_bulletin_code_owned(game, prior, memory)
        || prior.next_instruction != 0x7401 || prior.next_target != 0x4bf7
        || !restore.accepted || restore.next_instruction != 0x7401
        || memory.read_dos_owned_byte(prior.game_segment, 0xda41).value_or(0) == 0) return out;
    out.effects = {"millennium-busy-bulletin-return-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0xda41U, 0U}, {0xda42U, 0x80U}})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    out.checkpoint = prior;
    out.checkpoint.map_function_nine = out.checkpoint.map_function_ten = false;
    out.checkpoint.busy_bulletin_active = false;
    out.checkpoint.busy_bulletin_wait_phase = 0;
    out.checkpoint.next_instruction = 0x76e9;
    out.checkpoint.next_target = 0x0b76;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"
#include "engine/millennium_dos_f4_ega_screen_restore.hpp"

namespace eon {

// $b839 saves the map hit lists and installs the two-entry target
// callback. The $ef7 call and its return remain separate services.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_target_preview(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target preview requires the owned direction and display return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb839 || prior.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (unsigned i = 0; i < 0x35; ++i)
        if (byte(0xb839U + i) != game[0xb739U + i]) return out;
    const auto count = byte(0x75ae), lo = byte(0x75ac), hi = byte(0x75ad), second = byte(0x75a8);
    if (!count || !lo || !hi || !second) return out;
    out.effects = {"millennium-target-preview-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0x7412, W::byte, *second);
    put(0x740f, W::byte, *count);
    put(0x7410, W::word, static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)));
    put(0x75a8, W::byte, 0); put(0x75ae, W::byte, 3); put(0x75a9, W::byte, 0xdb);
    put(0xda13, W::byte, 1); put(0x75ac, W::word, 0xb86e);
    out.checkpoint = prior;
    out.checkpoint.ax = 0xb86e;
    out.checkpoint.next_instruction = 0xb868;
    out.checkpoint.next_target = 0x0ef7;
    out.accepted = true; out.error.clear(); return out;
}

// $b865 returns from $ef7 before the final mode store and RET.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_target_preview(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, bool service_returned) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target preview requires its owned $ef7 return";
    if (!service_returned || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.next_instruction != 0xb868
        || prior.next_target != 0x0ef7 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at)); };
    for (unsigned i = 0; i < 0x14; ++i)
        if (byte(0xb85aU + i) != game[0xb75aU + i]) return out;
    if (byte(0xda13) != 1 || byte(0x75ac) != 0x6e || byte(0x75ad) != 0xb8
        || byte(0x0eda) != 0 || byte(0x07d9) != 0) return out;
    for (const auto& [start, count] : {std::pair{0xb0bcU, 4U}, {0x0eeaU, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    out.effects = {"millennium-target-preview-return-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xda1e},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0},
            {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x07d9},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    out.checkpoint = prior; out.checkpoint.target_list_active = false;
    out.checkpoint.map_navigation = false;
    out.checkpoint.target_order_map_alias = false;
    out.checkpoint.next_instruction = 0xd3d8; out.checkpoint.next_target = 0x7bcb;
    out.accepted = true; out.error.clear(); return out;
}

// The resumed target order leaves selector 7 installed until the next
// preview. Require the exact owned dispatch entry and executable jump.
[[nodiscard]] inline bool millennium_dos_target_map_alias_owned(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    if (!prior.target_order_map_alias || game.size() != 54391) return false;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    if (byte(0xda1e) != 7 || byte(0x75bd) != 0xdd || byte(0x75be) != 0xaf) return false;
    for (unsigned i = 0; i < 3; ++i)
        if (byte(0xafddU + i) != game[0xaeddU + i]) return false;
    return true;
}

// $7681 copies either preview rectangle's zero context into $da13.
[[nodiscard]] inline bool millennium_dos_target_context_owned(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    if (byte(0xda13) == 1) return true;
    if (byte(0xda13) != 0 || byte(0x75ab) != 0xb8
        || !((byte(0x75a9) == 0xda && byte(0x75aa) == 0x86)
            || (byte(0x75a9) == 0xdb && byte(0x75aa) == 0x8a))) return false;
    if (millennium_dos_target_map_alias_owned(game, prior, memory)) return true;
    if (game.size() != 54391 || byte(0x75ac) != 0x6e || byte(0x75ad) != 0xb8 || byte(0x75ae) != 3)
        return false;
    for (unsigned i = 0; i < 8; ++i)
        if (byte(static_cast<std::uint16_t>(0xb86eU + i)) != game[0xb76eU + i]) return false;
    return true;
}

// Validate the selected callback before its source-defined PUSH AX.
[[nodiscard]] inline bool validate_millennium_dos_target_callback(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76e8
        || (prior.next_target != 0xb886 && prior.next_target != 0xb88a)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at)); };
    for (const auto& [start, count] : {std::pair{0xb86eU, 0x20U}, {0x76d7U, 0x12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return false;
    const bool resumed_target_map = millennium_dos_target_map_alias_owned(game, prior, memory);
    const bool active_preview = byte(0x75ac) == 0x6e && byte(0x75ad) == 0xb8
        && byte(0x75ae) == 3 && byte(0xda1e) == 0
        && ((prior.next_target == 0xb886 && byte(0x75aa) == 0x86 && byte(0x75a9) == 0xda)
            || (prior.next_target == 0xb88a && byte(0x75aa) == 0x8a && byte(0x75a9) == 0xdb));
    // $b894 restores the previous hit list. $76d8 dispatches the selected
    // callback from $75aa, which survives that restoration.
    const bool resumed_selection = resumed_target_map && prior.next_target == 0xb886 && prior.cx == 0xb886
        && byte(0x75aa) == 0x86 && byte(0x75ab) == 0xb8;
    return millennium_dos_target_context_owned(game, prior, memory) && (active_preview || resumed_selection);
}

// $76e5 dispatches the selected callback. The caller must own the real
// stack and hit-dispatch receipt. $b886 pushes zero at $b88d.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult enter_millennium_dos_target_callback(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::uint16_t ss, std::uint16_t sp) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target callback requires its owned dispatch and stack";
    if (!validate_millennium_dos_target_callback(game, prior, memory) || !ss || sp < 2
        || !memory.read_dos_owned_byte(ss, sp - 2U) || !memory.read_dos_owned_byte(ss, sp - 1U))
        return out;
    out.effects = {"millennium-target-callback-frame-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, ss, static_cast<std::uint16_t>(sp - 2U)},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
        static_cast<std::uint16_t>(prior.next_target == 0xb88a)}}};
    out.checkpoint = prior; out.checkpoint.ax = prior.next_target == 0xb88a ? 1 : 0;
    out.checkpoint.next_instruction = 0xb88e; out.checkpoint.next_target = 0x4bf7;
    out.accepted = true; out.error.clear(); return out;
}

// $b886 supplies zero to $b88d, which pushes AX before the $4bf7 call.
// The caller must own the screen saved by the preceding preview and the
// actual callback stack word. Cursor service is still pending.
[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_target_screen(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    MillenniumDosF4SavedScreen saved, std::uint16_t ss, std::uint16_t sp) {
    MillenniumDosF4EgaScreenRestore out;
    out.error = "Target screen requires the owned callback and saved EGA buffer";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb88e || prior.next_target != 0x4bf7
        || !ss || sp == 0xffff || prior.ax > 1 || memory.read_dos_owned_byte(ss, sp) != prior.ax
        || memory.read_dos_owned_byte(ss, static_cast<std::uint16_t>(sp + 1U)) != 0
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.generation != prior.generation || vga.ega_mode_register_profile
            != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb886U, 0x2eU}, {0x4bf7U, 0x70U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (word(0x0107) != 0xa000 || word(0x010a) != saved.offset || word(0x010c) != saved.segment
        || !millennium_dos_target_context_owned(game, prior, memory)
        || byte(0xda1e) != 0 || byte(0x07d8) != 0) return out;
    auto effects = copy_millennium_dos_ega_saved_planes(memory, saved);
    if (!effects) return out;
    out.effects = std::move(*effects); out.next_instruction = 0xb891;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_target_cursor(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target cursor requires the owned screen return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb891 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at)); };
    for (const auto& [start, count] : {std::pair{0xb886U, 0x2eU}, {0xae28U, 0x12U}, {0x0b1bU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (!millennium_dos_target_context_owned(game, prior, memory) || (byte(0xda1e) != 0
        && !millennium_dos_target_map_alias_owned(game, prior, memory)) || byte(0x07d8) != 0) return out;
    out.effects = {"millennium-target-cursor-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0x07e2U, 0U}, {0x07e4U, 0x26eU},
             {0x07e6U, 0x88U}, {0x07e8U, 0xbcU}})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xb894;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

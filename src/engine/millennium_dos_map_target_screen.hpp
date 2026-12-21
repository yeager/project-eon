#pragma once

#include "engine/millennium_dos_map_target_stack.hpp"
#include "engine/millennium_dos_research_screen.hpp"

namespace eon {

// $4bf7 returns to $b891 after restoring the saved EGA planes. The
// symbolic stack keeps the $b88d argument until $b8ab consumes it.
[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_map_target_screen(
    std::span<const std::uint8_t> game, const MillenniumDosMapTargetStack& stack,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    MillenniumDosResearchSavedScreen saved) {
    MillenniumDosF4EgaScreenRestore out;
    out.error = "Target restore requires the owned callback frame and saved EGA screen";
    const auto& prior = stack.checkpoint();
    const auto words = stack.words();
    if (words.size() != 3 || words[0] != 0xd3d8 || words[1] != 0x76e9 || words[2] != 0
        || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb88e || prior.next_target != 0x4bf7
        || saved.generation != prior.generation || !saved.segment || saved.offset > 0x4200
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
        || !millennium_dos_target_context_owned(game, prior, memory) || (byte(0xda1e) != 0
            && !millennium_dos_target_map_alias_owned(game, prior, memory)) || byte(0x07d8) != 0) return out;
    auto planes = copy_millennium_dos_ega_saved_planes(memory, {saved.segment, saved.offset});
    if (!planes) return out;
    out.effects = std::move(*planes);
    out.next_instruction = 0xb891;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

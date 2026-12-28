#pragma once

#include "engine/millennium_dos_research_secondary_input_dispatch.hpp"
#include "engine/millennium_dos_f4_ega_screen_restore.hpp"
#include "engine/millennium_dos_mcga_map_screen.hpp"

namespace eon {

// Issued after the actual $9ebc cursor, bounds and sound calls return.
struct MillenniumDosSecondaryHideReturn {
    std::uint64_t generation = 0;
    std::uint16_t segment = 0, instruction = 0;
    bool eon_owned = false, original_execution_observed = false;
};

// $9f1a and $9fee both call $4bf7. The saved buffer must come from the
// earlier screen save, never from $4d36, which skips the save body.
[[nodiscard]] static inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_secondary_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation, std::uint16_t cs,
    const MillenniumDosSecondaryInputDispatch& input, const MillenniumDosSecondaryHideReturn& hidden,
    MillenniumDosF4SavedScreen saved, std::uint64_t saved_generation) {
    MillenniumDosF4EgaScreenRestore out;
    out.error = "Secondary restore requires the owned $9ebc return and saved display buffer";
    const bool mcga = vga.current_mode == 0x13;
    if (!generation || !cs || !input.accepted || input.target != 0x9ebc
        || (input.return_instruction != 0x9f1a && input.return_instruction != 0x9fee)
        || !hidden.eon_owned || hidden.original_execution_observed || hidden.generation != generation
        || hidden.segment != cs || hidden.instruction != input.return_instruction
        || saved_generation != generation || !saved.segment || saved.offset > 0x4200U
        || !vga.function_zero_complete || vga.original_bios_observed || (!mcga && vga.current_mode != 0x0e)
        || vga.generation != generation
        || (!mcga && vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if (!mcga && ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff)) return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const unsigned caller = input.return_instruction;
    for (const auto& [start, count] : {std::pair{caller, 3U}, {0x9ebcU, 0x12U},
             {0x0b0cU, 0x0fU}, {0x0bd7U, 8U}, {0x4bf7U, 0x70U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (word(0x0107) != 0xa000 || word(0x010a) != saved.offset || word(0x010c) != saved.segment
        || byte(0xda05) != (mcga ? 1 : 4) || byte(0xda1e) != 0 || byte(0x07d8) != 0
        || word(0x07e2) != 0 || word(0x07e4) != 0x270
        || word(0x07e6) != 8 || word(0x07e8) != 0xbc) return out;
    auto planes = mcga
        ? copy_millennium_dos_mcga_map_screen(memory, {generation, saved.segment, saved.offset}, true)
        : copy_millennium_dos_ega_saved_planes(memory, saved);
    if (!planes) return out;
    out.effects = std::move(*planes);
    out.next_instruction = static_cast<std::uint16_t>(caller + 3U);
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

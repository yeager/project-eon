#pragma once

#include "engine/millennium_dos_f4_ega_screen_restore.hpp"
#include "engine/millennium_dos_f4_ega_screen_save.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

struct MillenniumDosResearchSavedScreen {
    std::uint64_t generation = 0;
    std::uint16_t segment = 0, offset = 0;
};

struct MillenniumDosResearchScreenSave {
    MillenniumDosF4EgaScreenSave operation;
    MillenniumDosResearchSavedScreen saved;
};

// $b055 sets mode 5 and calls $4d2c at $b05d. Its $4b70 copy
// precedes the remaining colour and panel work at $4d33.
[[nodiscard]] inline MillenniumDosResearchScreenSave save_millennium_dos_research_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosResearchScreenSave out;
    auto& r = out.operation;
    r.error = "Research screen save requires the owned $b060 call and EGA aperture";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.ax != 5
        || prior.next_instruction != 0xb060 || prior.next_target != 0x4d2c
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed
        || vga.generation != prior.generation || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    if (!(vga.ega_mode_graphics_controller_known_mask & (1U << 5U))
        || (vga.ega_mode_graphics_controller_registers[5] & 8U)) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb055U, 0x16U}, {0x4d2cU, 0x0aU},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto offset = word(0x010a), segment = word(0x010c);
    if (!offset || !segment || !*segment || *offset > 0x4200U || word(0x0107) != 0xa000
        || byte(0xda05) != 4 || byte(0xda13) != 5 || byte(0x07d8) != 0) return out;
    const auto physical = static_cast<std::uint32_t>(*segment) * 16U + *offset;
    const auto code = static_cast<std::uint32_t>(prior.game_segment) * 16U;
    if (physical + 0xbe00U > 0xa0000U || (physical < code + 0x10000U && physical + 0xbe00U > code)) return out;
    r.effects = {"millennium-research-screen-save-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    r.effects.effects.reserve(0xbe00);
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned i = 0; i < 0x2f80U; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
            static_cast<std::uint16_t>(plane), 0x0b40U + i});
        if (!value) { r.effects = {}; return out; }
        r.effects.effects.push_back({r.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, *segment, *offset + plane * 0x2f80U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
    }
    out.saved = {prior.generation, *segment, *offset};
    r.next_instruction = 0x4d33; r.accepted = true; r.error.clear(); return out;
}

// $b88a calls $4bf7. Restore the buffer saved at $b05d before admitting
// $ae28. The caller separately commits the sequencer port writes ending at 8.
[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_research_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosResearchSavedScreen saved) {
    MillenniumDosF4EgaScreenRestore out;
    out.error = "Research screen restore requires the owned $b88a caller and saved EGA buffer";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb0a5 || prior.next_target != 0xb88a
        || saved.generation != prior.generation || !saved.segment || saved.offset > 0x4200U
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.generation != prior.generation
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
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
    for (const auto& [start, count] : {std::pair{0xb075U, 0x33U}, {0xb88aU, 0x29U},
             {0x4bf7U, 0x70U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (word(0x0107) != 0xa000 || word(0x010a) != saved.offset || word(0x010c) != saved.segment
        || byte(0xda05) != 4 || byte(0xda13) != 5 || byte(0xda1e) != 5 || byte(0x07d8) != 0) return out;
    out.effects = {"millennium-research-screen-restore-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    out.effects.effects.reserve(0xbe00);
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned i = 0; i < 0x2f80U; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, saved.segment,
            saved.offset + plane * 0x2f80U + i});
        if (!value) { out.effects = {}; return out; }
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b40U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
    }
    out.next_instruction = 0xb891;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

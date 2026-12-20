#pragma once

#include "engine/millennium_dos_f4_ega_screen_save.hpp"

namespace eon {

struct MillenniumDosF4EgaScreenRestore {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    // $4c48 selects sequencer register 2, then writes these masks.
    std::array<std::uint8_t, 4> plane_masks{1, 2, 4, 8};
    std::uint16_t next_instruction = 0;
};

struct MillenniumDosF4SavedScreen {
    std::uint16_t segment = 0, offset = 0;
};

// Shared $4c48 plane-copy body. Callers must establish the actual $4bf7
// caller, EGA register state and saved-buffer identity before using it.
[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch> copy_millennium_dos_ega_saved_planes(
    const NativeRuntimeMemory& memory, MillenniumDosF4SavedScreen saved) {
    if (!saved.segment || saved.offset > 0x4200U) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-ega-screen-restore-" + std::to_string(memory.revision()), true, {}};
    effects.effects.reserve(0xbe00);
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned i = 0; i < 0x2f80U; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, saved.segment,
            static_cast<std::uint32_t>(saved.offset) + plane * 0x2f80U + i});
        if (!value) return std::nullopt;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b40U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
    }
    return effects;
}

// The $bab4 cancel path restores the exact $4b70 buffer through $4bf7.
// The caller must separately commit the sequencer port writes and the
// preceding $9ebc sound/cursor operations.
[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_f4_ega_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosF4SavedScreen saved,
    std::uint16_t segment, std::uint16_t return_instruction, std::uint16_t target) {
    MillenniumDosF4EgaScreenRestore out;
    out.error = "F4 restore requires the owned $bab7 caller and saved EGA buffer";
    const bool cancel = return_instruction == 0xbaba;
    const bool selected = return_instruction == 0xbaa8;
    const bool bulletin = return_instruction == 0x759f;
    if (!segment || (!cancel && !selected && !bulletin) || target != 0x4bf7 || !saved.segment
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xbab4U, 0x18U}, {0x9ebcU, 0x12U},
             {0x4bf7U, 0x70U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto offset = word(0x010a), source = word(0x010c);
    if (!offset || !source || !*source || word(0x0107) != 0xa000 || byte(0xda05) != 4
        || byte(0x07d8) != 0) return out;
    if (bulletin) {
        const auto active = byte(0xda42);
        if (!active || !(*active & 0x80U)) return out;
        for (unsigned i = 0; i < 15; ++i)
            if (byte(static_cast<std::uint16_t>(0x7597U + i)) != game[0x7497U + i]) return out;
    } else if (byte(0xda13) != 7 || byte(0xda1e) != (selected ? 9 : 0)) return out;
    if (selected) for (unsigned i = 0; i < 15; ++i)
        if (byte(static_cast<std::uint16_t>(0xbaa5U + i)) != game[0xbaa5U - 0x100U + i]) return out;
    if (saved.segment != *source || saved.offset != *offset || *offset > 0x4200U) return out;
    auto planes = copy_millennium_dos_ega_saved_planes(memory, saved);
    if (!planes) return out;
    out.effects = std::move(*planes);
    out.next_instruction = return_instruction;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

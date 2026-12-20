#pragma once

#include "engine/millennium_dos_f5_bulletin_initialization.hpp"
#include "engine/millennium_dos_f4_ega_screen_restore.hpp"

namespace eon {

// The nested $bec7 call uses $4d2c with AX=$14. Its $4b70
// EGA copy has the same aperture and destination as the outer save.
// The inner copy must be restored before the outer $be31 save starts.
[[nodiscard]] inline MillenniumDosF4EgaScreenSave save_millennium_dos_f5_inner_ega_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    MillenniumDosF4EgaScreenSave out;
    out.error = "F5 inner save requires the owned nested EGA caller and buffer";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_function_five
        || !sequence.map_navigation || sequence.next_instruction != 0xbeca
        || sequence.next_target != 0x4d2c || sequence.ax != 0x14
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed
        || !(vga.ega_mode_graphics_controller_known_mask & (1U << 5U))
        || (vga.ega_mode_graphics_controller_registers[5] & 8U)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(sequence.game_segment, at);
    };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xbec7U, 6U}, {0x4d2cU, 10U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return out;
    const auto active = byte(0xda42);
    const auto offset = word(0x010a), destination = word(0x010c);
    if (!active || !(*active & 0x80U) || word(0x0107) != 0xa000 || byte(0xda05) != 4
        || byte(0x07d8) != 0 || !offset || !destination || !*destination || *offset > 0x4200U)
        return out;
    const auto physical = static_cast<std::uint32_t>(*destination) * 16U + *offset;
    const auto code = static_cast<std::uint32_t>(sequence.game_segment) * 16U;
    if (physical + 0xbe00U > 0xa0000U || (physical < code + 0x10000U
        && physical + 0xbe00U > code)) return out;
    out.effects = {"millennium-f5-inner-screen-save-" + std::to_string(memory.revision()), true, {}};
    out.effects.effects.reserve(0xbe00);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 0x2f80U; ++i) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                static_cast<std::uint16_t>(plane), 0x0b40U + i});
            if (!value) { out.effects = {}; return out; }
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, *destination,
                    static_cast<std::uint32_t>(*offset) + plane * 0x2f80U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
        }
    out.next_instruction = 0x4d33;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $bf27 restores the nested copy after its console-space wait. The
// caller owns the wait and must retain the buffer used by the inner save.
[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_f5_inner_ega_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, MillenniumDosF4SavedScreen saved,
    const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    MillenniumDosF4EgaScreenRestore out;
    out.error = "F5 inner restore requires the owned nested EGA buffer";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_function_five
        || !sequence.map_navigation || sequence.next_instruction != 0xbf2a
        || sequence.next_target != 0x4bf7 || !saved.segment
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(sequence.game_segment, at);
    };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xbf19U, 0x12U}, {0x4bf7U, 0x70U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return out;
    const auto active = byte(0xda42);
    if (!active || !(*active & 0x80U) || word(0x0107) != 0xa000 || byte(0xda05) != 4
        || byte(0x07d8) != 0 || word(0x010a) != saved.offset || word(0x010c) != saved.segment
        || saved.offset > 0x4200U) return out;
    out.effects = {"millennium-f5-inner-screen-restore-" + std::to_string(memory.revision()), true, {}};
    out.effects.effects.reserve(0xbe00);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 0x2f80U; ++i) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, saved.segment,
                static_cast<std::uint32_t>(saved.offset) + plane * 0x2f80U + i});
            if (!value) { out.effects = {}; return out; }
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b40U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
        }
    out.next_instruction = 0xbf2a;
    out.accepted = true;
    out.error.clear();
    return out;
}
} // namespace eon

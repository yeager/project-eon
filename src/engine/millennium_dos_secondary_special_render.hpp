#pragma once

#include "engine/millennium_dos_secondary_special_dialog.hpp"
#include "engine/millennium_dos_f4_selected_text.hpp"
#include "engine/millennium_dos_f4_ega_screen_restore.hpp"

namespace eon {

// The screen-copy part of $8315 -> $4d2c. The caller must commit the
// read-map changes and finish $4d2c's remaining operations before printing.
[[nodiscard]] inline MillenniumDosF4EgaScreenSave save_millennium_dos_secondary_special_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t cs,
    const MillenniumDosSecondarySpecialDialog& dialog) {
    MillenniumDosF4EgaScreenSave out;
    if (!cs || !dialog.accepted || dialog.screen_argument != 0x0e || dialog.screen_target != 0x4d2c
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed
        || !(vga.ega_mode_graphics_controller_known_mask & (1U << 5U))
        || (vga.ega_mode_graphics_controller_registers[5] & 8U)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x830fU, 0x0dU}, {0x4d2cU, 10U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto offset = word(0x010a), destination = word(0x010c);
    if (word(0x0107) != 0xa000 || byte(0xda05) != 4 || byte(0x07d8) != 0
        || !offset || !destination || !*destination || *offset > 0x4200U) return out;
    const auto physical = static_cast<std::uint32_t>(*destination) * 16U + *offset;
    const auto code = static_cast<std::uint32_t>(cs) * 16U;
    if (physical + 0xbe00U > 0xa0000U || (physical < code + 0x10000U
        && physical + 0xbe00U > code)) return out;
    out.effects = {"millennium-secondary-special-screen-save-" + std::to_string(memory.revision()), true, {}};
    out.effects.effects.reserve(0xbe00);
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned i = 0; i < 0x2f80U; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
            static_cast<std::uint16_t>(plane), 0x0b40U + i});
        if (!value) { out.effects = {}; return out; }
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, *destination,
                static_cast<std::uint32_t>(*offset) + plane * 0x2f80U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
    }
    out.next_instruction = 0x4d33; out.accepted = true;
    return out;
}

// $0666 enters $05f7 with $05c8=0. This adapter schedules exactly
// one stream after the corresponding CALL, leaving glyph and port effects
// to step_millennium_dos_f4_selected_text.
[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch> begin_millennium_dos_secondary_special_stream(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory, std::uint16_t cs,
    const MillenniumDosSecondarySpecialDialog& dialog, unsigned stream) {
    if (!cs || !dialog.accepted || stream >= 4 || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    constexpr std::array<unsigned, 4> calls{0x8319, 0x831f, 0x8323, 0x8329};
    const auto matches = [&](unsigned at, unsigned count) {
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at + i))
                != game[at - 0x100U + i]) return false;
        return true;
    };
    if (!matches(calls[stream], 3) || !matches(0x0666, 0x1b)) return std::nullopt;
    return NativeRuntimeEffectBatch{"millennium-secondary-special-stream-" + std::to_string(stream)
        + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05c8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
}

// $8335 calls $4bf7 after the input wait. Restore only the saved screen
// belonging to this generation. Cursor show at $8338 remains a separate call.
[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_secondary_special_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation, std::uint16_t cs,
    std::uint16_t instruction, MillenniumDosF4SavedScreen saved, std::uint64_t saved_generation) {
    MillenniumDosF4EgaScreenRestore out;
    if (!generation || !cs || instruction != 0x8335 || saved_generation != generation
        || !saved.segment || saved.offset > 0x4200U || vga.generation != generation
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    constexpr unsigned required = 0x12aU;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8335U, 7U}, {0x4bf7U, 0x70U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (word(0x0107) != 0xa000 || word(0x010a) != saved.offset || word(0x010c) != saved.segment
        || byte(0xda05) != 4 || byte(0x07d8) != 0) return out;
    auto effects = copy_millennium_dos_ega_saved_planes(memory, saved);
    if (!effects) return out;
    out.effects = std::move(*effects); out.next_instruction = 0x8338; out.accepted = true;
    return out;
}

} // namespace eon

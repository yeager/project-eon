#pragma once

#include "engine/millennium_dos_f4_ega_screen_save.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $7425 enters the same $4d2c -> $0bd7/$4b70 prefix used by other
// panels. Stop at $4d33: the remainder of $4d2c still needs service.
[[nodiscard]] inline MillenniumDosF4EgaScreenSave save_millennium_dos_file_panel_ega_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    MillenniumDosF4EgaScreenSave out;
    out.error = "File panel screen save requires owned caller, EGA aperture and buffer";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation || sequence.cx != 0x7415
        || sequence.next_instruction != 0x7425 || sequence.next_target != 0x4d2c || sequence.ax != 0x22
        || vga.generation != sequence.generation || !vga.function_zero_complete || vga.current_mode != 0x0e
        || vga.original_bios_observed || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    constexpr unsigned read_mode_mask = 1U << 5U;
    if (!(vga.ega_mode_graphics_controller_known_mask & read_mode_mask)
        || (vga.ega_mode_graphics_controller_registers[5] & 8U)) return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(sequence.game_segment, at);
    };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x7422U, 9U}, {0x4d2cU, 10U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return out;
    const auto offset = word(0x010a), destination = word(0x010c);
    if (word(0x0107) != 0xa000 || byte(0xda05) != 4 || byte(0x07d8) != 0
        || !offset || !destination || !*destination || *offset > 0x4200U) return out;
    const auto physical = static_cast<std::uint32_t>(*destination) * 16U + *offset;
    const auto code = static_cast<std::uint32_t>(sequence.game_segment) * 16U;
    if (physical + 0xbe00U > 0xa0000U || (physical < code + 0x10000U
        && physical + 0xbe00U > code)) return out;
    out.effects = {"millennium-file-panel-screen-save-" + std::to_string(memory.revision()), true, {}};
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

} // namespace eon

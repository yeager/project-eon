#pragma once

#include "engine/millennium_dos_f4_list_prefix.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

namespace eon {

struct MillenniumDosF4EgaScreenSave {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    // The source selects GC register 4, then reads planes 0 through 3.
    // The caller must commit these port effects to its VGA state as well.
    std::array<std::uint8_t, 4> read_maps{0, 1, 2, 3};
    std::uint16_t next_instruction = 0;
    bool bulletin_panel = false;
    bool industry_panel = false;
    bool colony_panel = false;
    bool queue_panel = false, queue_body = false;
};

// Only the screen-save portion of $4d2c → $0bd7/$4b70 is admitted here.
// The remaining colour, mouse and rectangle calls require separate handling.
[[nodiscard]] inline MillenniumDosF4EgaScreenSave save_millennium_dos_f4_ega_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t segment,
    std::uint16_t instruction, std::uint16_t target, std::uint16_t ax) {
    MillenniumDosF4EgaScreenSave out;
    out.error = "F4 EGA screen save requires owned caller, aperture and buffer";
    const bool bulletin = instruction == 0xbe31 && ax == 0x15;
    const bool research = instruction == 0x8032 && ax == 0x13;
    const bool completed = instruction == 0x9d22 && ax == 0x11;
    const bool industry = instruction == 0x752e && ax == 0x1d;
    const bool colony = instruction == 0x71ef && ax == 0x18;
    const bool queue = instruction == 0x6fd7 && ax == 0x16;
    if (!segment || (!bulletin && !research && !completed && !industry && !colony && !queue && (instruction != 0xba61 || ax != 5)) || target != 0x4d2c
        || !vga.function_zero_complete || vga.current_mode != 0x0e
        || vga.original_bios_observed || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    constexpr unsigned read_mode_mask = 1U << 5U;
    if (!(vga.ega_mode_graphics_controller_known_mask & read_mode_mask)
        || (vga.ega_mode_graphics_controller_registers[5] & 8U)) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const unsigned caller = queue ? 0x6fd4U : colony ? 0x71ecU : industry ? 0x7529U : bulletin ? 0xbe2eU : research ? 0x802fU : completed ? 0x9d1cU : 0xba5eU;
    for (const auto& [start, count] : {std::pair{caller, 6U}, {0x4d2cU, 10U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return out;
    const auto offset = word(0x010a), destination = word(0x010c);
    if (word(0x0107) != 0xa000 || byte(0xda05) != 4 || byte(0x07d8) != 0
        || !offset || !destination || !*destination || *offset > 0x4200U) return out;
    const auto physical = static_cast<std::uint32_t>(*destination) * 16U + *offset;
    const auto code = static_cast<std::uint32_t>(segment) * 16U;
    if (physical + 0xbe00U > 0xa0000U || (physical < code + 0x10000U
        && physical + 0xbe00U > code)) return out;
    out.effects = {"millennium-dos-f4-screen-save-" + std::to_string(memory.revision()), true, {}};
    out.effects.effects.reserve(0xbe00);
    for (unsigned plane = 0; plane < 4; ++plane) {
        for (unsigned i = 0; i < 0x2f80U; ++i) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                static_cast<std::uint16_t>(plane), 0x0b40U + i});
            if (!value) {
                out.effects = {};
                return out;
            }
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, *destination,
                    static_cast<std::uint32_t>(*offset) + plane * 0x2f80U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
        }
    }
    out.next_instruction = 0x4d33; // return from the complete $4d2c is still pending
    out.bulletin_panel = bulletin;
    out.industry_panel = industry;
    out.colony_panel = colony;
    out.queue_panel = queue;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

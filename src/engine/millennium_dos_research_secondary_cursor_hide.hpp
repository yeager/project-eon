#pragma once

#include "engine/millennium_dos_research_secondary_hide.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

namespace eon {

struct MillenniumDosSecondaryCursorHide {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    bool requires_vga_port_commit = false;
    std::uint16_t next_instruction = 0, target = 0;
};

// $9ebc calls $0bd7 first. Restore the saved EGA cursor bytes before
// beginning the bounds and sound stages. The caller commits VGA ports too.
[[nodiscard]] static inline MillenniumDosSecondaryCursorHide hide_millennium_dos_secondary_cursor(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation, std::uint16_t cs,
    const MillenniumDosSecondaryInputDispatch& input) {
    MillenniumDosSecondaryCursorHide out;
    out.error = "Secondary cursor hide requires the owned $9ebc caller and display cursor";
    const bool mcga = vga.current_mode == 0x13;
    if (!generation || !cs || !input.accepted || input.target != 0x9ebc
        || (input.return_instruction != 0x9f1a && input.return_instruction != 0x9fee)
        || !vga.function_zero_complete || vga.original_bios_observed || vga.generation != generation
        || (!mcga && (vga.current_mode != 0x0e
            || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    constexpr unsigned required = 0x12aU;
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
    for (const auto& [start, count] : {std::pair{0x9ebcU, 0x12U}, {0x0bd7U, 8U},
             {0x0bdfU, 0x72U}, {0x09faU, 0x12U}, {0x0a0cU, 0xd7U},
             {0x04efU, 0x2aU}, {0x0caaU, 10U}, {0x0d68U, 0xc1U},
             {static_cast<unsigned>(input.return_instruction), 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto visible = byte(0x07d8), keyboard = byte(0x07f9);
    if (!visible || *visible > 1 || !keyboard || *keyboard > 1 || byte(0x07d9) != 1
        || !millennium_dos_secondary_hide_state_owned(memory, cs)
        || byte(0xda05) != (mcga ? 1 : 4) || word(0x0107) != 0xa000 || word(0x07d6) != 0x08ea) return out;
    if (*visible) {
        const auto x = word(0x07da), y = word(0x07dc);
        if (mcga) {
            if (!x || !y || *x >= 320 || *y >= 200) return out;
            const unsigned dest = *y * 320U + *x;
            if (dest + 15U * 320U + 7U > 0xffffU) return out;
            out.effects = {"millennium-mcga-secondary-cursor-hide-" + std::to_string(generation)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
                out.effects.effects.push_back({out.effects.effects.size() + 1U, at,
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
            };
            for (unsigned row = 0; row < 16; ++row) for (unsigned col = 0; col < 8; ++col) {
                const auto saved = byte(0x07faU + row * 8U + col);
                if (!saved) { out.effects = {}; return out; }
                put({NativeRuntimeAddressSpace::dos_segmented, 0xa000, dest + row * 320U + col}, *saved);
            }
            put({NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d8}, 0);
        } else {
        if (!x || !y || *x >= 1280 || *y >= 200) return out;
        const unsigned dest = *y * 80U + (*x >> 2U);
        if (dest + 15U * 80U + 2U >= 0x10000U) return out;
        out.effects = {"millennium-secondary-cursor-hide-" + std::to_string(generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (unsigned plane = 0; plane < 4; ++plane) for (unsigned row = 0; row < 16; ++row)
            for (unsigned col = 0; col < 3; ++col) {
                const auto saved = byte(0x07faU + plane * 48U + row * 3U + col);
                if (!saved) { out.effects = {}; return out; }
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                    dest + row * 80U + col}, *saved);
            }
        put({NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d8}, 0);
        out.requires_vga_port_commit = true;
        }
    }
    out.next_instruction = 0x9ebf; out.target = 0x0b0c;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

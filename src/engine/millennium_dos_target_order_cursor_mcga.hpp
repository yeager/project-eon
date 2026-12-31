#pragma once

#include "engine/millennium_dos_target_order_cursor_destination.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

namespace eon {

// Mode 1's $c51 save/draw loop. Stop before the register pops at $c86.
// The background buffer is the original $7fa area and the ink comes from $8ea.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_target_order_cursor_mcga(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order MCGA cursor requires the owned mode-one destination";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xc3c || prior.next_target
        || prior.helper_segment || prior.helper_offset || prior.remaining || prior.stream_call_depth
        || !prior.target_order_cursor_destination || prior.ax != *prior.target_order_cursor_destination
        || prior.cx != 16 || prior.dx != 1 || !vga.function_zero_complete || vga.original_bios_observed
        || vga.generation != prior.generation || vga.current_mode != 0x13
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto keyboard = byte(0x7f9);
    if (!keyboard || *keyboard > 1 || byte(0xda05) != 1 || byte(0x7d8) != 1 || byte(0x7d9) != 1
        || byte(0x107) != 0 || byte(0x108) != 0xa0
        || static_cast<unsigned>(prior.ax) + 15U * 320U + 7U > 0xffffU) return out;
    for (unsigned i = 0; i < 0x6eU; ++i)
        if (byte(0xc3cU + i) != game[0xb3cU + i]) return out;
    out.effects = {"millennium-target-order-mcga-cursor-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto store = [&](std::uint16_t segment, unsigned offset, std::uint8_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    std::uint8_t last_background = 0, last_ink = 0;
    for (unsigned row = 0; row < 16; ++row) for (unsigned col = 0; col < 8; ++col) {
        const auto offset = static_cast<unsigned>(prior.ax) + row * 320U + col;
        const auto background = memory.read_dos_owned_byte(0xa000, static_cast<std::uint16_t>(offset));
        const auto ink = byte(0x8eaU + row * 8U + col);
        if (!background || !ink) { out.effects = {}; return out; }
        store(prior.game_segment, 0x7faU + row * 8U + col, *background);
        store(0xa000, offset, *ink ? *ink : *background);
        last_background = *background;
        last_ink = *ink ? *ink : *background;
    }
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xc86;
    out.checkpoint.ax = static_cast<std::uint16_t>((static_cast<unsigned>(last_background) << 8U) | last_ink);
    out.checkpoint.si = 0x96a;
    out.checkpoint.cx = 0;
    out.checkpoint.dx = 0;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

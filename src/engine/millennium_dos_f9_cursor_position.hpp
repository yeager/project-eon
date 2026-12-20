#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

struct MillenniumDosF9CursorPosition {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t cx = 0, dx = 0, ax = 0, interrupt_address = 0, return_address = 0;
};

// The shared $73fe calls $0ae3 with CX=[07da], DX=$22. Stop immediately
// before INT 33h; its return and device state belong to the caller.
[[nodiscard]] inline MillenniumDosF9CursorPosition prepare_millennium_dos_busy_cursor_position(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosF9CursorPosition out;
    out.error = "Busy cursor position requires the owned caller and coordinates";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.map_function_nine == prior.map_function_ten
        || prior.next_instruction != 0x73fe || prior.next_target != 0x0ae3
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x73ccU, 0x43U}, {0x0ae3U, 0x1aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return out;
    const auto lo = byte(0x07da), hi = byte(0x07db);
    if (!lo || !hi) return out;
    const auto cx = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    out.effects = {"millennium-f9-cursor-position-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x07de, cx);
    put(0x07e0, 0x22);
    put(0x07da, static_cast<std::uint16_t>(cx >> 1U));
    put(0x07dc, 0x22);
    out.cx = static_cast<std::uint16_t>(cx >> 1U);
    out.dx = 0x22;
    out.ax = 4;
    out.interrupt_address = 0x0afa;
    out.return_address = 0x0afc;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

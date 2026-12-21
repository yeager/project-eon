#pragma once

#include "engine/millennium_dos_command_home_order.hpp"

namespace eon {

// $b269 calls $ae89 before returning to the map. Stop at its first
// $0666 text call. Cursor restoration and subsequent drawing are pending.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
begin_millennium_dos_home_order_redraw(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosCommandHomeOrder& order) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Home redraw requires the owned new-destination order";
    const auto& prior = order.checkpoint;
    if (!order.accepted || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.next_instruction != 0xb269
        || prior.next_target || !order.object || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xb269U, 0x0fU}, {0xae89U, 0x37U}, {0x0666U, 0x1cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto pool = word(cs, 0x0114);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || word(cs, 0xda2a) != order.object
        || order.object < 4 || (order.object - 4U) % 0x50U || (order.object - 4U) / 0x50U >= 32
        || word(*pool, order.object + 0x1aU) != 14 || word(*pool, order.object + 0x10U) != 45
        || word(*pool, order.object + 0x12U) != 0 || !byte(cs, 0xda39)) return out;
    const auto category = byte(*pool, order.object + 0x0eU);
    const auto project = word(*pool, order.object + 0x1cU);
    if (!category || !project) return out;
    const auto destination = resolve_millennium_dos_colony_destination(game, memory, cs, *category, *project);
    if (!destination.accepted) return out;
    out.effects = {"millennium-home-order-redraw-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda39}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, *category}}};
    out.checkpoint = prior;
    out.checkpoint.si = order.object;
    out.checkpoint.cx = static_cast<std::uint16_t>(0x0e00U | *category);
    out.checkpoint.ax = 0x3b;
    out.checkpoint.next_instruction = 0xaebd;
    out.checkpoint.next_target = 0x0666;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

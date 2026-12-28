#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $b22b calls $894a with BX the occupied colony record.
// The helper probes eight words, wrapping its offset within the slot table.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
probe_millennium_dos_home_order_slot(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Home order slot search requires the owned colony call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb22e || prior.next_target != 0x894a
        || game.size() != 54391 || to_hex(sha256(game))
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
    for (const auto& [start, count] : {std::pair{0xb22bU, 0x35U}, {0x894aU, 0x26U}, {0x4241U, 0x14U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto record = word(cs, 0xda20), counter = word(cs, 0x40ed),
        table = word(cs, 0x1046), table_seg = word(cs, 0x1048);
    if (!record || !*record || !counter || !table || !table_seg || !*table_seg) return out;
    const auto lookup = word(*table_seg, static_cast<std::uint16_t>(*table + (*counter & 0x3ffU)));
    if (!lookup) return out;
    const auto base = static_cast<std::uint16_t>(*record + 0x88U);
    for (unsigned i = 0; i < 8; ++i) {
        const auto offset = static_cast<std::uint16_t>(base + ((*lookup + 4U * i) & 0x1cU));
        const auto occupied = word(cs, offset);
        if (!occupied) return out;
        if (!*occupied) {
            out.checkpoint = prior;
            out.checkpoint.next_instruction = 0xb23b;
            out.checkpoint.next_target = 0;
            out.checkpoint.ax = static_cast<std::uint16_t>((*lookup + 4U * i) & 0x1cU);
            out.checkpoint.dx = offset;
            out.accepted = true;
            out.error.clear();
            return out;
        }
    }
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xb234;
    out.checkpoint.next_target = 0xae25;
    out.checkpoint.ax = 0x10b;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

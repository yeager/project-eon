#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $a319 tail-jumps to $415c; $4193 returns to the $73cf caller.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_map_refresh_timer(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map timer reset requires owned $a319 and map caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.map_function_nine == prior.map_function_ten
        || prior.status_update_dispatch || prior.next_instruction != 0xa319 || prior.next_target
        || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xa319U, 3U}, {0x415cU, 0x25U},
             {0x4193U, 0x17U}, {0x73cfU, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto tick = word(0x40ef), first = word(0x40e9), second = word(0x40eb);
    if (!tick || !first || !second) return out;
    out.effects = {"millennium-map-refresh-timer-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x4037, W::byte, 0); put(0x40f5, W::word, *tick);
    put(0x40f9, W::word, 0); put(0xda1b, W::byte, 0); put(0x40fb, W::byte, 1);
    put(0x40ef, W::word, 2); put(0x40f1, W::word, *first); put(0x40f3, W::word, *second);
    out.checkpoint = prior; out.checkpoint.ax = 2;
    out.checkpoint.next_instruction = 0x73d2; out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

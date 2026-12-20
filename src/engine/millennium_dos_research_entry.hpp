#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $b075 hides the cursor. On return at $b078, $b089 compares the
// selected record's low byte at +2 with the current object's byte at +$0e.
// Equality calls $b88a. Other branches remain separate boundaries.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_research_entry(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research entry requires the owned selected object and matching source type";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb078 || prior.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        if (at >= 0xffffU) return std::nullopt;
        const auto lo = byte(static_cast<std::uint16_t>(at));
        const auto hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb075U, 0x33U}, {0xb88aU, 0x29U},
             {0xb85aU, 0x14U}, {0xb055U, 0x16U}, {0x2810U, 4U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto ordinal = word(0x9726), list = word(0x972a), count = word(0x972e);
    const auto selected = word(0x972c), object = word(0xda2a), segment = word(0x0114);
    if (byte(0xda13) != 5 || byte(0xda1e) != 5 || byte(0x07d8) != 0
        || word(0x2810) != 0x2aa6 || word(0x2812) != 39
        || !ordinal || !*ordinal || !list || *list != 0x2aa6 || !count || *count != 39
        || *ordinal > *count || !selected || *selected != *list + (*ordinal - 1U) * 0x1cU
        || *selected > 0xfffcU || !object || *object > 0xfff1U || !segment || !*segment) return out;
    const auto type = byte(static_cast<std::uint16_t>(*selected + 2U));
    const auto object_type = memory.read_dos_owned_byte(*segment, static_cast<std::uint16_t>(*object + 0x0eU));
    if (!type || !object_type || *type != *object_type) return out;
    out.checkpoint = prior;
    out.checkpoint.ax = *object;
    out.checkpoint.next_instruction = 0xb0a5;
    out.checkpoint.next_target = 0xb88a;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

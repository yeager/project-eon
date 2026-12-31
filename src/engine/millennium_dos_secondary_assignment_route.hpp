#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $9ff1 dispatches after cursor hide and screen restore. This describes the
// next branch only. Dialog services and the success stores remain separate.
struct MillenniumDosSecondaryAssignmentRoute {
    bool accepted = false;
    std::string error;
    std::uint16_t next_instruction = 0, message = 0;
    NativeRuntimeEffectBatch effects;
};

[[nodiscard]] inline MillenniumDosSecondaryAssignmentRoute route_millennium_dos_secondary_assignment(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory);

// $9ff8 jumps directly to $a06c when the selection ordinal is zero.
// Clear the second slot exactly as $a075..$a07d before returning to the panel.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
clear_millennium_dos_secondary_assignment(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Secondary clear requires the owned empty selection";
    const auto route = route_millennium_dos_secondary_assignment(game, prior, memory);
    if (!route.accepted || route.next_instruction != 0xa06c) return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    if (byte(0xda20) != 0xcc || byte(0xda21) != 0x12) return out;
    for (unsigned at : {0x1300U, 0x1301U, 0x1302U, 0x1303U, 0x1306U, 0x1308U, 0x1309U})
        if (!byte(at)) return out;
    out.effects = {"millennium-secondary-clear-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, width] : {
             std::pair{0x1300U, MemoryTransferElementWidth::word},
             {0x1302U, MemoryTransferElementWidth::word},
             {0x1306U, MemoryTransferElementWidth::byte},
             {0x1308U, MemoryTransferElementWidth::word}})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, 0});
    out.checkpoint = prior;
    out.checkpoint.secondary_list_active = false;
    out.checkpoint.secondary_assignment_return_active = true;
    out.checkpoint.map_research_panel = true;
    out.checkpoint.ax = 0;
    out.checkpoint.next_instruction = 0x7fd0;
    out.checkpoint.next_target = 0x0bd7;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosSecondaryAssignmentRoute route_millennium_dos_secondary_assignment(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosSecondaryAssignmentRoute out;
    out.error = "Secondary assignment caller differs";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.secondary_list_active || prior.next_instruction != 0x9ff1 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9ff1U, 0x93U}, {0x9750U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) {
                out.error = "Secondary assignment source differs at " + std::to_string(start + i); return out;
            }
    const auto ordinal = word(0x9726), row = word(0x972c), count = word(0x972e);
    out.error = "Secondary assignment layout differs";
    if (byte(0xda1e) != 0 || byte(0xda13) != 6 || word(0xda20) != 0x12cc
        || word(0x972a) != 0x2aa6 || !count || *count > 38 || !ordinal || *ordinal > *count) return out;
    if (!*ordinal) {
        out.accepted = true; out.next_instruction = 0xa06c;
        return out;
    }
    if (!row || *row != 0x2aa6U + (*ordinal - 1U) * 0x1cU) return out;
    const auto category = word(*row + 2U);
    const auto progress = byte(*row + 7U), kind = byte(*row + 1U);
    if (!category || *category < 8 || *category >= 46 || !progress) return out;
    if (*progress < 100) out.next_instruction = 0xa04e;
    else {
        const auto busy = byte(0xdad8U + *category - 8U);
        if (!busy) return out;
        if (*busy) out.next_instruction = 0xa053;
        else if (!kind) return out;
        else if (*kind & 0x80U) out.next_instruction = 0xa058;
        else out.next_instruction = 0xa025; // $a023 normalizes a zero kind to one.
    }
    if (out.next_instruction == 0xa04e) out.message = 0x16b;
    if (out.next_instruction == 0xa053) out.message = 0x16d;
    if (out.next_instruction == 0xa058) out.message = 0x16f;
    out.accepted = true;
    return out;
}

// $a025 uses the fixed destination record $288c, even when the selected
// category differs. $a023 normalizes a zero kind before constructing CX.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult store_millennium_dos_secondary_assignment(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Secondary assignment requires the owned success branch";
    const auto route = route_millennium_dos_secondary_assignment(game, prior, memory);
    if (!route.accepted || route.next_instruction != 0xa025) return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto row = word(0x972c);
    if (!row) return out;
    const auto category = word(*row + 2U);
    const auto kind = byte(*row + 1U), subtype = byte(*row + 4U), flags = byte(0x2894);
    if (!category || !kind || (*kind & 0x80U) || !subtype || *subtype > 7 || !flags
        || !byte(0x289c) || !word(0xdb00) || !word(0xdb02)) return out;
    const auto selection = static_cast<std::uint8_t>(*subtype ? *subtype : 2);
    const auto mapped = byte(0x9750U + selection);
    if (!mapped) return out;
    const auto cx = static_cast<std::uint16_t>((static_cast<unsigned>(selection) << 8U) | (*kind ? *kind : 1U));
    out.effects = {"millennium-secondary-assignment-store-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0x2894, W::byte, static_cast<std::uint16_t>(*mapped | (*flags & 3U)));
    put(0xdb02, W::word, cx); put(0xdb00, W::word, *category);
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x7fcd;
    out.checkpoint.next_target = 0; out.checkpoint.ax = *category;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

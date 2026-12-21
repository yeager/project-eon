#pragma once

#include "engine/millennium_dos_resource_assignment_status.hpp"

namespace eon {

struct MillenniumDosResourceStatusPrefix {
    bool accepted = false, drawing_required = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
};

// $a144 calculates the status display position. When the second display
// flag is set, control tail-jumps to $d451 for real drawing. The caller must
// complete that service before $7b92. The first flag only affects position.
[[nodiscard]] inline MillenniumDosResourceStatusPrefix
advance_millennium_dos_resource_status_position(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosResourceStatusPrefix out;
    out.error = "Status position requires the owned selector-three $a144 call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_update_selector_one
        || prior.next_instruction != 0x7b8f || prior.next_target != 0xa144
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x7b8fU, 3U}, {0xa144U, 0x5aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto completed = word(0x2aa0), items = word(0xdb08);
    const auto allocated = byte(0xda26), count = byte(0xda29);
    const auto first = byte(0x5dfe), second = byte(0x5df2);
    if (byte(0xda1d) != 3 || !completed || !items || !allocated || !count || !first || !second)
        return out;
    std::uint16_t position = static_cast<std::uint16_t>(*completed + *items + *count);
    position = static_cast<std::uint16_t>(position * 3U + *allocated * 0x15U);
    if (*first && !(*first & 0xc0U)) position = static_cast<std::uint16_t>(position + 0xa0U);
    const bool draw = *second && !(*second & 0xc0U);
    if (draw) position = static_cast<std::uint16_t>(position + 0x96U);
    if (position / 10U > 255U || !word(0xda37)) return out; // $a190 DIV byte overflow.
    const auto packed = static_cast<std::uint16_t>(((position % 10U) << 8U) | (position / 10U));
    out.effects = {"millennium-resource-position-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda37}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, packed}}};
    out.checkpoint = prior; out.checkpoint.ax = packed;
    out.drawing_required = draw;
    out.checkpoint.next_instruction = draw ? 0xa19a : 0x7b92;
    out.checkpoint.next_target = draw ? 0xd451 : 0xb29f;
    out.accepted = true; out.error.clear(); return out;
}

// $b29f initializes the object scan. A nonempty pool enters $b2b4,
// which must finish before the resource-assignment call at $7b95.
[[nodiscard]] inline MillenniumDosResourceStatusPrefix
begin_millennium_dos_resource_status_object_scan(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosResourceStatusPrefix out;
    out.error = "Resource scan requires the owned selector-three $b29f call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_update_selector_one
        || prior.next_instruction != 0x7b92 || prior.next_target != 0xb29f
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0x7b92U, 3U}, {0xb29fU, 0x15U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0xda27), hi = byte(0xda28);
    if (byte(0xda1d) != 3 || !lo || !hi) return out;
    const auto count = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    for (unsigned at : {0xb28cU, 0xb28dU, 0xb28eU, 0xb28fU})
        if (!byte(static_cast<std::uint16_t>(at))) return out;
    out.effects = {"millennium-resource-scan-start-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xb28c}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 1},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xb28e}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0}}};
    out.checkpoint = prior; out.checkpoint.cx = count;
    out.checkpoint.next_instruction = count ? 0xb2b4 : 0x7b95;
    out.checkpoint.next_target = count ? 0 : 0xc3f7;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

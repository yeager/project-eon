#pragma once

#include "engine/millennium_dos_base_occupied_slot_render.hpp"
#include "engine/millennium_dos_post_gx_record_render_eon.hpp"

namespace eon {

// $5b04 returns from $44a6 and copies the decoded dimensions before
// calling $47c6. Coordinate conversion must complete before display.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult prepare_millennium_dos_base_occupied_conversion(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxRecordRenderCheckpoint& render) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base occupied conversion requires its owned GX render";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x8528 || prior.base_occupied_phase != 1
        || prior.next_instruction != 0x5b05 || prior.next_target != 0x44a6
        || !render.base_direct || render.energy_direct || !render.eon_owned || render.original_execution_observed
        || render.generation != prior.generation || render.game_segment != prior.game_segment
        || render.index != prior.ax || render.next_address != 0x5b08 || render.mcga
        || !render.width || !render.height || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x5b04U, 0x0bU}, {0x5b4eU, 0x26U}, {0x47c6U, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0x55ae) != 1 || word(0x4362) != render.width || word(0x4364) != render.height
        || prior.si < 0x594c || prior.si > 0x59a6 || (prior.si - 0x594cU) % 6U
        || !word(prior.si) || !word(prior.si + 2U)) return out;
    for (unsigned i = 0; i < 4; ++i)
        if (byte(prior.si + i) != game[prior.si - 0x100U + i]) return out;
    out.effects = {"millennium-base-occupied-conversion-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x4348}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, render.width},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x434a}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, render.height}}};
    out.checkpoint = prior; out.checkpoint.base_occupied_phase = 2;
    out.checkpoint.next_instruction = 0x5b6c; out.checkpoint.next_target = 0x47c6;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_base_probe_selection.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"

namespace eon {

// $8528 is reached from the map's $a7 hit, with $da20 already
// identifying the selected base. The icon draw is an external service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_base_view(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base view requires the owned map action and ordinary base";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.map_navigation
        || prior.next_instruction != 0x76e8 || prior.next_target != 0x8528
        || prior.cx != 0x8528 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8528U, 0x86U}, {0x302fU, 8U},
             {0x3067U, 8U}, {0x317fU, 0x40U}, {0x76cfU, 0x1aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto table = word(0x75a6), base = word(0xda20);
    if (word(0x0112) != 4 || !base || *base != 0x12cc || byte(*base + 0x1cU) != 0
        || byte(0xda3a) != 0 || byte(0x07d8) != 0 || byte(0x75a9) != 0xa7
        || !table || (*table != 0x300f && *table != 0x3047)
        || byte(0x75a8) != (*table == 0x300f ? 7 : 5)) return out;
    out.checkpoint = prior;
    out.checkpoint.map_navigation = true;
    out.checkpoint.ax = 0x0f;
    out.checkpoint.next_instruction = 0x852e;
    out.checkpoint.next_target = 0x5b1f;
    out.accepted = true; out.error.clear(); return out;
}

// The first icon must be drawn by the host before installing the hit
// records. $8562 is the next drawing boundary, including the first slot.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_base_view_icon(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceResult& begun,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base view requires the owned icon return";
    const auto& prior = begun.checkpoint;
    if (!begun.accepted || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.next_instruction != 0x852e
        || prior.next_target != 0x5b1f || prior.ax != 0x0f
        || returned.generation != prior.generation || returned.game_segment != prior.game_segment
        || !returned.eon_owned || returned.original_execution_observed
        || (returned.value_changed ? (returned.next_instruction != 0xd52c || returned.ax != 1
                || returned.previous_value != 3 || !video || !video->eon_owned
                || video->original_interrupt_observed || video->generation != prior.generation
                || video->game_segment != prior.game_segment || video->driver_boundary
                || video->returned_ax != 0x34 || video->next_address != 0xd52b)
            : (returned.next_instruction != 0x5b94 || returned.ax != 3
                || returned.previous_value != 3 || video != nullptr))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    for (unsigned i = 0; i < 0x86; ++i)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x8528U + i))
            != game[0x8428U + i]) return out;
    if (memory.read_dos_owned_byte(cs, 0x12e8) != 0) return out;
    out.effects = {"millennium-base-view-hit-list-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75a6}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0x317f},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75a8}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 9}}};
    out.checkpoint = prior;
    out.checkpoint.ax = 0xa8;
    out.checkpoint.next_instruction = 0x8562;
    out.checkpoint.next_target = 0x068a;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

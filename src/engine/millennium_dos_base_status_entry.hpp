#pragma once

#include "engine/millennium_dos_base_view_entry.hpp"

namespace eon {

// $85d4 requests the icon before installing the status hit table.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_base_status(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base status requires the owned Moon Base map action";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.map_navigation
        || prior.next_instruction != 0x76e8 || prior.next_target != 0x85d4
        || prior.cx != 0x85d4 || game.size() != 54391 || to_hex(sha256(game))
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
    for (const auto& [start, count] : {std::pair{0x85d4U, 0x5fU}, {0x301fU, 8U},
             {0x30cfU, 0x18U}, {0x76cfU, 0x1aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (word(0x0112) != 4 || word(0xda20) != 0x12cc || byte(0xda3a) != 0
        || word(0x75a6) != 0x300f || byte(0x75a8) != 7 || byte(0x75a9) != 0xa3
        || word(0x75aa) != 0x85d4 || byte(0x07d8) != 0) return out;
    out.checkpoint = prior;
    out.checkpoint.map_navigation = true;
    out.checkpoint.ax = 0x72;
    out.checkpoint.next_instruction = 0x85da;
    out.checkpoint.next_target = 0x5b1f;
    out.accepted = true;
    out.error.clear();
    return out;
}

// The icon service must return before $85da installs $30cf.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_base_status_icon(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceResult& begun,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base status requires the owned icon return";
    const auto& prior = begun.checkpoint;
    if (!begun.accepted || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0x85da || prior.next_target != 0x5b1f || prior.ax != 0x72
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
    for (unsigned i = 0; i < 0x5f; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x85d4U + i))
            != game[0x84d4U + i]) return out;
    using W = MemoryTransferElementWidth;
    out.effects = {"millennium-base-status-table-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a8}, W::byte,
            NativeRuntimeByteOrder::little_endian, 3},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a6}, W::word,
            NativeRuntimeByteOrder::little_endian, 0x30cf}}};
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x85e8;
    out.checkpoint.next_target = 0;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// The callback's display/sound and menu restoration must have returned
// before this boundary. The caller owns the selected command segment.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_target_confirmation(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::uint16_t command_segment) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target confirmation requires the owned callback return";
    if (!prior.generation || !prior.game_segment || !command_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.next_instruction != 0xb8ac
        || prior.next_target || prior.ax > 1 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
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
    for (const auto& [start, end] : {std::pair{0xb886U, 0xb8b4U}, {0xb0c0U, 0xb0feU}})
        for (unsigned at = start; at < end; ++at)
            if (byte(cs, at) != game[at - 0x100U]) return out;
    if (word(cs, 0x0114) != command_segment || byte(cs, 0xda1e) != 7
        || byte(cs, 0x75ae) != byte(cs, 0x740f) || word(cs, 0x75ac) != word(cs, 0x7410)
        || byte(cs, 0x75a8) != byte(cs, 0x7412) || !word(cs, 0x75ac)
        || !byte(cs, 0x75ae) || !byte(cs, 0x75a8)) return out;
    out.checkpoint = prior;
    out.checkpoint.target_order_map_alias = false;
    if (prior.ax) {
        out.checkpoint.next_instruction = 0xb8b3;
        out.accepted = true; out.error.clear(); return out;
    }
    const auto selected = word(cs, 0xda2a), target = word(cs, 0xada8),
        distance = word(cs, 0xadaa), index = word(cs, 0xada6);
    if (!selected || !target || !distance || !index || *index > 255U || *selected > 0xffe4U)
        return out;
    const auto state = byte(command_segment, *selected + 0x1aU);
    const auto destination = byte(command_segment, *selected + 0x0eU);
    if (!state || !destination) return out;
    out.effects = {"colony-target-confirm-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(command_segment, *selected + 0x10U, W::word, *target);
    put(command_segment, *selected + 0x12U, W::word, *distance);
    put(command_segment, *selected + 0x1aU, W::word, 3);
    put(command_segment, *selected + 0x0fU, W::byte, *index);
    if (*state != 3) {
        const unsigned kind = *destination & 0x3fU;
        const auto active = kind >= 8 ? byte(cs, 0xdb1cU + kind - 8U) : std::nullopt;
        if (!active || !*active) return out;
        put(cs, 0xdb1cU + kind - 8U, W::byte, static_cast<std::uint16_t>(*active - 1U));
    }
    out.checkpoint.next_instruction = 0xb0fe;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

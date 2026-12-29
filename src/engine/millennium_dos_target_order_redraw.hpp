#pragma once

#include "engine/millennium_dos_target_confirmation.hpp"

namespace eon {

// $b0fe jumps to $b269, which calls $ae89. Unlike the home-order
// icon, target confirmation has just stored state 3 and the target
// index in the command. Stop at the first $0666 call at $aebd.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
begin_millennium_dos_target_order_redraw(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order redraw requires the owned confirmed command";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb0fe || prior.next_target
        || prior.helper_segment || prior.helper_offset || prior.remaining || prior.stream_call_depth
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
    for (const auto& [start, count] : {std::pair{0xb0c0U, 0x41U}, {0xb269U, 0x0fU},
             {0xae89U, 0x37U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto pool = word(cs, 0x0114), selected = word(cs, 0xda2a);
    const auto target = word(cs, 0xada6), x = word(cs, 0xada8), y = word(cs, 0xadaa);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || !selected || *selected < 4
        || (*selected - 4U) % 0x50U || (*selected - 4U) / 0x50U >= 32
        || !target || *target < 8 || *target >= 46 || !x || !y || !byte(cs, 0xda39)
        || (byte(*pool, *selected) != 1 && byte(*pool, *selected) != 6)
        || word(*pool, *selected + 0x1aU) != 3
        || word(*pool, *selected + 0x10U) != x || word(*pool, *selected + 0x12U) != y
        || byte(*pool, *selected + 0x0fU) != *target) return out;
    const auto category = byte(*pool, *selected + 0x0eU);
    if (!category || *category < 8 || *category >= 46) return out;
    out.effects = {"millennium-target-order-redraw-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda39}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, *category}}};
    out.checkpoint = prior;
    out.checkpoint.si = *selected;
    // State 3 is odd, so $aea9 exchanges CH and CL before
    // $aeab replaces CH with the state.
    out.checkpoint.cx = static_cast<std::uint16_t>(0x0300U | *target);
    out.checkpoint.ax = 0x3b;
    out.checkpoint.next_instruction = 0xaebd;
    out.checkpoint.next_target = 0x0666;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

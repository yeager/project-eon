#pragma once

#include "engine/millennium_dos_map_target_stack.hpp"

namespace eon {

// $b894 restores the map hit lists, then $b8ab pops the zero argument.
// The cursor call at $b891 must have returned before this boundary.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_map_target_return(
    std::span<const std::uint8_t> game, const MillenniumDosMapTargetStack& stack,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target map return requires its owned cursor return and callback frame";
    const auto words = stack.words();
    const auto& callback = stack.checkpoint();
    if (words.size() != 3 || words[0] != 0xd3d8 || words[1] != 0x76e9 || words[2] > 1
        || callback.next_instruction != 0xb88e || callback.next_target != 0x4bf7
        || !prior.generation || prior.generation != callback.generation
        || prior.game_segment != callback.game_segment || !prior.game_segment
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb894 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0xb886U, 0x2eU}, {0xae28U, 0x12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (!millennium_dos_target_context_owned(game, prior, memory) || (byte(0xda1e) != 0
        && !millennium_dos_target_map_alias_owned(game, prior, memory)) || byte(0x07d8) != 0
        || byte(0x07e2) != 0 || byte(0x07e3) != 0 || byte(0x07e4) != 0x6e
        || byte(0x07e5) != 2 || byte(0x07e6) != 0x88 || byte(0x07e7) != 0
        || byte(0x07e8) != 0xbc || byte(0x07e9) != 0) return out;
    const auto count = byte(0x740f), lo = byte(0x7410), hi = byte(0x7411), second = byte(0x7412);
    if (!count || !lo || !hi || !second) return out;
    out.effects = {"millennium-symbolic-target-return-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0x75ae, W::byte, *count);
    put(0x75ac, W::word, static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)));
    put(0x75a8, W::byte, *second);
    put(0xda1e, W::byte, 7);
    out.checkpoint = prior;
    out.checkpoint.ax = words[2];
    out.checkpoint.next_instruction = 0xb8ac;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $ae40 resumes after the $71 icon. $ae72 saves the category selector
// across the $65 graphic call. Keep that saved value in the receipt.
struct MillenniumDosCommandIconContinuation {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::uint16_t object = 0, selector = 0;
};

[[nodiscard]] inline bool millennium_dos_command_icon_code_owned(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory, std::uint16_t cs) {
    if (game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    for (const auto& [start, count] : {std::pair{0xae3aU, 0x4dU}, {0xaf71U, 0x15U},
             {0x5b0fU, 0x10U}, {0x5b94U, 1U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return false;
    return true;
}

[[nodiscard]] inline std::optional<std::pair<std::uint16_t, std::uint16_t>>
millennium_dos_command_icon_selector(const NativeRuntimeMemory& memory, std::uint16_t cs, bool direct_name=false) {
    const auto byte = [&](std::uint16_t seg, std::uint16_t at) {
        return memory.read_dos_owned_byte(seg, at);
    };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(cs, at), hi = byte(cs, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto object = word(0xda2a), pool = word(0x0114);
    if (word(0x0112) != 4 || !object || *object < 4 || (*object - 4U) % 0x50U
        || (*object - 4U) / 0x50U >= 32 || !pool || !*pool
        || byte(*pool, *object) != (direct_name ? 1 : 6))
        return std::nullopt;
    const auto state = byte(*pool, static_cast<std::uint16_t>(*object + 0x1aU));
    const auto category = byte(*pool, static_cast<std::uint16_t>(*object + 0x0eU));
    if ((state != 6 && state != 14) || !category || *category < 8 || *category >= 0x40)
        return std::nullopt;
    return std::pair{*object, static_cast<std::uint16_t>(*category - 8U)};
}

[[nodiscard]] inline MillenniumDosCommandIconContinuation
begin_millennium_dos_command_icon_continuation(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned, const NativeRuntimeMemory& memory) {
    MillenniumDosCommandIconContinuation out;
    out.error = "Command icon continuation requires the owned unchanged EGA return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || (prior.cx != 0xaf50 && prior.cx != 0x6faa) || prior.next_instruction != 0xae40
        || prior.next_target != 0x5b1f || prior.ax != 0x71 || prior.remaining
        || returned.generation != prior.generation || returned.game_segment != prior.game_segment
        || !returned.eon_owned || returned.original_execution_observed || returned.value_changed
        || returned.next_instruction != 0x5b94
        || returned.ax != (prior.cx==0x6faa ? 1 : 3) || returned.previous_value != returned.ax
        || !millennium_dos_command_icon_code_owned(game, memory, prior.game_segment)) return out;
    const auto selected = millennium_dos_command_icon_selector(memory, prior.game_segment,prior.cx==0x6faa);
    if (!selected) return out;
    out.object = selected->first;
    out.selector = selected->second;
    out.checkpoint = prior;
    out.checkpoint.ax = 0x65;
    out.checkpoint.command_icon_phase = 1;
    out.checkpoint.command_icon_object = out.object;
    out.checkpoint.command_icon_selector = out.selector;
    out.checkpoint.next_instruction = 0xae75;
    out.checkpoint.next_target = 0x5b1f;
    out.accepted = true;
    out.error.clear();
    return out;
}

[[nodiscard]] inline MillenniumDosCommandIconContinuation
finish_millennium_dos_command_icon_category_base(std::span<const std::uint8_t> game,
    const MillenniumDosCommandIconContinuation& prior,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned, const NativeRuntimeMemory& memory) {
    MillenniumDosCommandIconContinuation out;
    out.error = "Command category base requires its saved selector and owned EGA return";
    const auto& s = prior.checkpoint;
    if (!prior.accepted || !s.generation || !s.game_segment || !s.eon_owned || s.original_execution_observed
        || !s.map_navigation || (s.cx != 0xaf50 && s.cx != 0x6faa) || s.next_instruction != 0xae75
        || s.next_target != 0x5b1f || s.ax != 0x65 || s.remaining || s.command_icon_phase != 1
        || s.command_icon_object != prior.object || s.command_icon_selector != prior.selector
        || returned.generation != s.generation || returned.game_segment != s.game_segment
        || !returned.eon_owned || returned.original_execution_observed || returned.value_changed
        || returned.next_instruction != 0x5b94 || returned.ax != (s.cx==0x6faa ? 1 : 3)
        || returned.previous_value != returned.ax
        || !millennium_dos_command_icon_code_owned(game, memory, s.game_segment)) return out;
    const auto selected = millennium_dos_command_icon_selector(memory, s.game_segment,s.cx==0x6faa);
    if (!selected || selected->first != prior.object || selected->second != prior.selector) return out;
    out = prior;
    // $ae78 restores AX, $ae79 clamps it to nine, $ae81 adds $5a.
    // $ae84 calls $5b0f, which owns the flag around its nested $5b1f.
    out.checkpoint.ax = static_cast<std::uint16_t>(0x5aU + (prior.selector < 9 ? prior.selector : 9U));
    out.checkpoint.next_instruction = 0xae84;
    out.checkpoint.next_target = 0x5b0f;
    out.checkpoint.command_icon_phase = 2;
    return out;
}

} // namespace eon

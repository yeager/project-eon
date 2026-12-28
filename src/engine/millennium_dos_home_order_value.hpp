#pragma once

#include "engine/millennium_dos_home_order_category.hpp"

namespace eon {

struct MillenniumDosHomeOrderValueResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
};

// $af0e restores BX to AX ($6c after the $6b call), then advances SI
// to the object's value fields. The low-byte addition at $af17 wraps
// before the word addition at $af1a. A type-six order takes $af28.
[[nodiscard]] inline MillenniumDosHomeOrderValueResult
advance_millennium_dos_home_order_value(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& caller) {
    MillenniumDosHomeOrderValueResult out;
    out.error = "Home order value requires its owned category return";
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || !caller.map_navigation || caller.next_instruction != 0xaf0e || caller.next_target
        || caller.helper_segment || caller.helper_offset || caller.remaining || caller.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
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
    const auto cs = caller.game_segment;
    for (unsigned i = 0; i < 0x1aU; ++i)
        if (byte(cs, 0xaf0eU + i) != game[0xae0eU + i]) return out;
    const auto pool = word(cs, 0x0114);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || word(cs, 0xda2a) != caller.si
        || caller.si < 4 || (caller.si - 4U) % 0x50U || (caller.si - 4U) / 0x50U >= 32
        || (byte(*pool, caller.si) != 6 && byte(*pool, caller.si) != 1) || word(*pool, caller.si + 0x1aU) != 14
        || word(*pool, caller.si + 0x10U) != 45 || word(*pool, caller.si + 0x12U) != 0)
        return out;
    const auto category = byte(*pool, caller.si + 0x0eU);
    if (!category || *category < 8 || *category >= 46 || caller.cx != (0x0e00U | *category)
        || caller.ax != *category) return out;
    const auto lo = byte(*pool, caller.si + 0x10U), hi = byte(*pool, caller.si + 0x11U);
    const auto upper = word(*pool, caller.si + 0x12U);
    if (!lo || !hi || !upper) return out;
    const auto sum = static_cast<std::uint16_t>(static_cast<std::uint8_t>(*lo + *hi) + *upper);
    if (!sum) return out;
    out.checkpoint = caller;
    out.checkpoint.next_instruction = 0xaf28;
    out.checkpoint.ax = 0x6c;
    out.checkpoint.si = static_cast<std::uint16_t>(caller.si + 0x10U);
    out.checkpoint.dx = sum;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

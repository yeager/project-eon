#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $73e3 calls $4111 after the pointer is released. The timer reset
// restores the saved source words and RET exits the function-key loop.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_map_loop_release(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse, std::optional<bool> keyboard_held) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map loop release requires owned code and a released input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.map_function_nine == prior.map_function_ten
        || prior.status_update_dispatch || prior.next_instruction != 0x73d2 || prior.next_target
        || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x73d2U, 0x15U}, {0x09faU, 0x51U},
             {0x4111U, 0x13U}, {0x4193U, 0x17U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto keyboard = byte(0x07f9), enabled = byte(0x07d9);
    if (byte(0xda41) != 0 || byte(0x07d8) != 0 || !keyboard || *keyboard > 1 || !enabled) return out;
    if (*keyboard) {
        const auto first = byte(0x2f23), last = byte(0x2f36);
        if (!first || !last || *first || *last || !keyboard_held || *keyboard_held) return out;
    } else if (*enabled != 1 || !mouse || mouse->buttons > 3 || (mouse->buttons & 1U)) return out;
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto tick = word(0x40f5), first = word(0x40d9), second = word(0x40db);
    if (!tick || !first || !second) return out;
    out.effects = {"millennium-map-loop-release-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (!*keyboard) { put(0x07de, W::word, mouse->x); put(0x07e0, W::word, mouse->y); }
    put(0x4037, W::byte, 0); put(0x40fb, W::byte, 0);
    put(0x40ef, W::word, *tick); put(0x40f1, W::word, *first); put(0x40f3, W::word, *second);
    out.checkpoint = prior; out.checkpoint.map_function_nine = false; out.checkpoint.map_function_ten = false;
    out.checkpoint.next_instruction = 0x76e9; out.checkpoint.next_target = 0x0b76;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

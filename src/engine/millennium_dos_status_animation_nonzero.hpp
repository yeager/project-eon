#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosStatusAnimationSoundEntry {
    MillenniumDosPostGxSequenceResult result;
    // $a3d7 pushes the increment before the sound call. The continuation
    // must retain it until $a3f2 pops it.
    std::uint16_t saved_increment = 0;
};

// Enter the first service of the nonzero $a3b7 branch. No sound result,
// text rendering, duration subtraction or screen update is assumed.
[[nodiscard]] inline MillenniumDosStatusAnimationSoundEntry
begin_millennium_dos_status_animation_sound(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosStatusAnimationSoundEntry out;
    auto& r = out.result;
    r.error = "Status animation sound requires owned nonzero $a3b7 state";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.next_instruction != 0xa3b7 || prior.next_target || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        if (at == 0xffff) return std::nullopt;
        const auto l = byte(at), h = byte(static_cast<std::uint16_t>(at + 1U));
        if (!l || !h) return std::nullopt;
        return static_cast<std::uint16_t>(*l | (static_cast<unsigned>(*h) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xa3b7U, 0x35U}, {0x4111U, 0x13U},
             {0x4193U, 0x17U}, {0x4241U, 0x14U}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto duration = word(0xa19e), tick = word(0x40f5), first = word(0x40d9), second = word(0x40db);
    const auto lookup = word(0x40ed), table = word(0x1046), segment = word(0x1048);
    if (byte(0xa1a1) != 5 || byte(0xa1a0) != 1 || byte(0xda30) != 1
        || !duration || !tick || !first || !second || !lookup || !table || !segment) return out;
    const auto pos = static_cast<std::uint16_t>(*table + (*lookup & 0x3ffU));
    const auto lo = memory.read_dos_owned_byte(*segment, pos);
    const auto hi = memory.read_dos_owned_byte(*segment, static_cast<std::uint16_t>(pos + 1U));
    if (!lo || !hi || *duration <= (*lo & 7U) + 3U) return out;
    out.saved_increment = static_cast<std::uint16_t>((*lo & 7U) + 3U);
    r.effects = {"millennium-status-animation-sound-entry-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x4037, W::byte, 0); put(0x40fb, W::byte, 0);
    put(0x40ef, W::word, *tick); put(0x40f1, W::word, *first); put(0x40f3, W::word, *second);
    put(0xa1a1, W::byte, 0);
    r.checkpoint = prior; r.checkpoint.ax = 0x0b;
    r.checkpoint.next_instruction = 0xa3de; r.checkpoint.next_target = 0xd0c9;
    r.accepted = true; r.error.clear(); return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $a3b7 resets the timer, samples $4241 and subtracts a bounded
// increment. Admit the zero-remainder branch only. The nonzero branch
// has sound, text and display services which must be handled separately.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult reset_millennium_dos_status_animation(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status animation reset requires owned $a3b7 zero-remainder state";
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
    for (const auto& [start, count] : {std::pair{0xa3b7U, 0x20U}, {0xa3f3U, 0x0fU},
             {0xa347U, 8U}, {0x4111U, 0x13U}, {0x4193U, 0x17U}, {0x4241U, 0x14U},
             {0xa553U, 0x47U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto duration = word(0xa19e), tick = word(0x40f5), first = word(0x40d9), second = word(0x40db);
    const auto lookup = word(0x40ed), table = word(0x1046), segment = word(0x1048);
    const auto index = word(0xda31);
    const auto month = byte(0xda16), day = byte(0xda17);
    if (byte(0xa1a1) != 5 || byte(0xa1a0) != 1 || byte(0xda30) != 1
        || !duration || !tick || !first || !second || !lookup || !table || !segment
        || !index || *index > 1 || !month || !day) return out;
    const auto pos = static_cast<std::uint16_t>(*table + (*lookup & 0x3ffU));
    const auto l = memory.read_dos_owned_byte(*segment, pos);
    const auto h = memory.read_dos_owned_byte(*segment, static_cast<std::uint16_t>(pos + 1U));
    if (!l || !h) return out;
    const unsigned step = (*l & 7U) + 3U;
    if (*duration > step) return out;
    const auto record = word(static_cast<std::uint16_t>(0x27c4U + *index * 2U));
    if (!record || !*record || *record > 0xff50U) return out;
    out.effects = {"millennium-status-animation-reset-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x4037, W::byte, 0); put(0x40fb, W::byte, 0);
    put(0x40ef, W::word, *tick); put(0x40f1, W::word, *first); put(0x40f3, W::word, *second);
    put(0xa1a1, W::byte, 0); put(0xa19e, W::word, 0); put(0xa1a0, W::byte, 0);
    put(*record + 0x1aU, W::byte, 3);
    put(*record + 0xa8U, W::byte, *month); put(*record + 0xa9U, W::byte, *day);
    for (unsigned i = 0; i < 3; ++i) put(*record + 0xaaU + 2U * i, W::word, 0);
    out.checkpoint = prior; out.checkpoint.ax = 0;
    out.checkpoint.next_instruction = 0xa352; out.checkpoint.next_target = 0x0bd7;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

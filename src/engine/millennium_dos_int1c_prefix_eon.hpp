#pragma once

#include "engine/millennium_dos_calendar_callback_eon.hpp"
#include "engine/millennium_dos_post_gx_video_dispatch_eon.hpp"

namespace eon {

// Host delivery is explicit. No wall clock, BIOS input or previous handler is
// emulated here. The host owns the interrupt frame and serializes delivery.
struct MillenniumDosInt1cDelivery {
    std::uint64_t generation = 0, sequence = 0;
    bool host_owned_frame = false;
};

struct MillenniumDosInt1cPrefixResult {
    bool accepted = false;
    std::string error;
    // $4213 restores the host-owned frame; $421c is the alternate local
    // branch; any other callback is an explicit external boundary.
    std::uint16_t next_instruction = 0, callback = 0;
    std::uint16_t prior_offset = 0, prior_segment = 0;
    bool prior_vector_initialized = false;
    std::uint64_t generation = 0, delivery_sequence = 0;
    std::uint16_t game_segment = 0;
    NativeRuntimeEffectBatch effects;
};

// $73cc calls the status updater, $73cf calls $a2a0, and $73d2
// tests the held button before looping. These are owned interrupt points
// in the same F9/F10 wait, with the caller checkpoint left intact.
[[nodiscard]] inline bool millennium_dos_int1c_function_wait_checkpoint(
    const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation
        || sequence.map_function_nine == sequence.map_function_ten
        || !((sequence.next_instruction == 0x73cc && sequence.next_target == 0x7bcb)
            || (sequence.next_instruction == 0x73cf && sequence.next_target == 0xa2a0)
            || (sequence.next_instruction == 0x73d2 && !sequence.next_target))) return false;
    return true;
}

[[nodiscard]] inline bool millennium_dos_int1c_function_wait(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    if (!millennium_dos_int1c_function_wait_checkpoint(sequence) || game.size() != 54391) return false;
    for (unsigned i = 0; i < 0x1bU; ++i)
        if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x73ccU + i))
            != game[0x72ccU + i]) return false;
    return true;
}

[[nodiscard]] inline MillenniumDosInt1cPrefixResult advance_millennium_dos_int1c_prefix(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTimerHookEonCheckpoint& hook,
    const NativeRuntimeMemory& memory, const MillenniumDosInt1cDelivery& delivery) {
    MillenniumDosInt1cPrefixResult out;
    out.error = "INT 1Ch requires a live owned delivery, vector and BIOS state";
    if (!hook.generation || !hook.game_segment || !hook.eon_owned || hook.original_bios_observed
        || (!hook.prior_vector_initialized && (hook.prior_offset || hook.prior_segment))
        || delivery.generation != hook.generation || !delivery.sequence || !delivery.host_owned_frame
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
    const auto cs = hook.game_segment;
    for (const auto& [start, count] : {std::pair{0x41acU, 0x94U}, {0x430eU, 1U}, {0x40afU, 42U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto vector_off = word(0, 0x70), vector_seg = word(0, 0x72);
    const auto prior_off = word(cs, 0x4038), prior_seg = word(cs, 0x403a);
    const auto shift = byte(0, 0x417), keyboard_mode = byte(cs, 0x4037);
    const auto tick = word(cs, 0x40ed), counter = word(cs, 0x40ef), limit = word(cs, 0x40f1);
    if (vector_off != 0x41ac || vector_seg != cs || byte(cs, 0x4088) != 1
        || !prior_off || !prior_seg || *prior_off != hook.prior_offset || *prior_seg != hook.prior_segment
        || !shift || !keyboard_mode || !tick || !counter || !limit) return out;
    // $41c9 reads the BIOS tail, subtracts two, and writes the head when
    // $4037 == 1. No keyboard events or buffer contents are synthesized.
    std::optional<std::uint16_t> tail;
    if (*keyboard_mode == 1) {
        tail = word(0, 0x41c);
        if (!tail || !word(0, 0x41a)) return out;
    }
    const auto next = static_cast<std::uint16_t>(*counter + 1U);
    const bool due = next >= *limit;
    const auto busy = due ? byte(cs, 0x40fb) : std::optional<std::uint8_t>{};
    const auto pending = due && busy == 0 ? byte(cs, 0xda1b) : std::optional<std::uint8_t>{};
    if ((due && !busy) || (due && busy == 0 && !pending)) return out;
    const bool invoke = due && busy == 0 && pending == 0;
    const auto target = invoke ? word(cs, 0x40f3) : std::optional<std::uint16_t>{};
    if (invoke && (!target || !*target)) return out;

    out.effects = {"millennium-int1c-prefix-" + std::to_string(hook.generation) + "-"
        + std::to_string(delivery.sequence) + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto b = MemoryTransferElementWidth::byte, w = MemoryTransferElementWidth::word;
    put(cs, 0x41aa, b, *shift);
    if (tail) put(0, 0x41a, w, static_cast<std::uint16_t>(*tail - 2U));
    put(cs, 0x40ed, w, static_cast<std::uint16_t>(*tick + 1U));
    out.prior_offset = *prior_off; out.prior_segment = *prior_seg;
    out.prior_vector_initialized = hook.prior_vector_initialized;
    out.generation = hook.generation; out.delivery_sequence = delivery.sequence;
    out.game_segment = cs;
    if (invoke) {
        put(cs, 0x40ef, w, 0);
        out.next_instruction = *target;
        out.callback = *target;
    } else if (due && busy != 0) {
        // The alternate path begins at $421c and is not executed here.
        out.next_instruction = 0x421c;
    } else {
        put(cs, 0x40ef, w, next);
        put(cs, 0xda03, b, 1);
        out.next_instruction = 0x4213;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

// Compose only the source-proven calendar callback. Both planners inspect
// the same pre-interrupt memory. Their shared tick and counter writes are
// emitted once, in prefix order, in a single atomic batch.
[[nodiscard]] inline MillenniumDosInt1cPrefixResult advance_millennium_dos_int1c_calendar(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTimerHookEonCheckpoint& hook,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory,
    const MillenniumDosInt1cDelivery& delivery) {
    auto prefix = advance_millennium_dos_int1c_prefix(game, hook, memory, delivery);
    if (!prefix.accepted || prefix.callback != 0x4fbb || sequence.generation != hook.generation
        || sequence.game_segment != hook.game_segment) {
        prefix.accepted = false;
        prefix.effects = {};
        prefix.error = "INT 1Ch calendar callback is not the owned dispatch";
        return prefix;
    }
    auto calendar = advance_millennium_dos_calendar_callback(game, sequence, memory,
        MillenniumDosCalendarDelivery::eon_timer_irq);
    if (!calendar.accepted) {
        prefix.accepted = false;
        prefix.effects = {};
        prefix.error = calendar.error;
        return prefix;
    }
    for (auto effect : calendar.effects.effects) {
        if (effect.location.segment == hook.game_segment
            && (effect.location.offset == 0x40ed || effect.location.offset == 0x40ef)) continue;
        effect.order = prefix.effects.effects.size() + 1U;
        prefix.effects.effects.push_back(effect);
    }
    prefix.next_instruction = 0x4213;
    return prefix;
}

} // namespace eon

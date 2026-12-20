#pragma once

#include "engine/millennium_dos_int1c_prefix_eon.hpp"

namespace eon {

// F9's $4124 schedule selects $4fc4. The caller owns delivery and the
// frame. Midnight is a separate entry point so callers must select the
// appropriate bounded branch explicitly.
[[nodiscard]] inline MillenniumDosInt1cPrefixResult advance_millennium_dos_int1c_hour_bounded(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTimerHookEonCheckpoint& hook,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory,
    const MillenniumDosInt1cDelivery& delivery, bool midnight) {
    MillenniumDosInt1cPrefixResult out;
    out.error = "Hour callback requires the owned F9 schedule and matching hour branch";
    if (!sequence.generation || sequence.generation != hook.generation
        || sequence.game_segment != hook.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation || !sequence.map_function_nine
        || sequence.map_function_ten
        || sequence.next_instruction != 0x73cc || sequence.next_target != 0x7bcb) return out;
    auto prefix = advance_millennium_dos_int1c_prefix(game, hook, memory, delivery);
    if (!prefix.accepted || prefix.callback != 0x4fc4) return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x4fc4U, 9U}, {0x4f5fU, 0x65U},
             {0x4124U, 0x1cU}, {0x737eU, 6U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto hour = byte(0xda14);
    if (!hour || (midnight ? *hour != 23 : *hour >= 23) || byte(0x40f1) != 6 || byte(0x40f2) != 0
        || byte(0x40fb) != 0 || byte(0xda1b) != 0) return out;
    // $4fc4 calls $4f5f, which sets the pending flag and increments
    // $da14, then sets status selector 1. Prefix already increments
    // the tick and clears the counter exactly once.
    const auto put = [&](unsigned at, std::uint8_t value) {
        prefix.effects.effects.push_back({prefix.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    if (midnight) {
        const auto day = byte(0xda16), month = byte(0xda17), limit = byte(0xda1c);
        const auto year_lo = byte(0xda18), year_hi = byte(0xda19);
        if (!day || !month || !limit || !year_lo || !year_hi
            || *month < 1 || *month > 12 || *day < 1
            || *limit != game[0x4ef3U - 0x100U + *month] || *day > *limit) return out;
        const bool next_month = *day == *limit;
        const bool next_year = next_month && *month == 12;
        const auto new_month = static_cast<std::uint8_t>(next_year ? 1 : *month + 1U);
        put(0xda1b, 1); put(0xda14, 0);
        put(0xda16, next_month ? 1 : static_cast<std::uint8_t>(*day + 1U));
        if (next_month) {
            put(0xda17, new_month);
            put(0xda1c, game[0x4ef3U - 0x100U + new_month]);
            if (next_year) {
                const auto year = static_cast<std::uint16_t>(
                    (static_cast<unsigned>(*year_hi) << 8U) | *year_lo);
                const auto incremented = static_cast<std::uint16_t>(year + 1U);
                put(0xda18, static_cast<std::uint8_t>(incremented));
                put(0xda19, static_cast<std::uint8_t>(incremented >> 8U));
            }
        }
    } else {
        put(0xda1b, 1); put(0xda14, static_cast<std::uint8_t>(*hour + 1U));
    }
    // $4fc7 overwrites the day callback's selector after $4f74 returns.
    put(0xda1d, 1);
    prefix.next_instruction = 0x4213;
    prefix.accepted = true;
    prefix.error.clear();
    return prefix;
}

[[nodiscard]] inline MillenniumDosInt1cPrefixResult advance_millennium_dos_int1c_hour(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTimerHookEonCheckpoint& hook,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory,
    const MillenniumDosInt1cDelivery& delivery) {
    return advance_millennium_dos_int1c_hour_bounded(game, hook, sequence, memory, delivery, false);
}

[[nodiscard]] inline MillenniumDosInt1cPrefixResult advance_millennium_dos_int1c_hour_midnight(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTimerHookEonCheckpoint& hook,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory,
    const MillenniumDosInt1cDelivery& delivery) {
    return advance_millennium_dos_int1c_hour_bounded(game, hook, sequence, memory, delivery, true);
}

} // namespace eon

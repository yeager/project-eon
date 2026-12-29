#pragma once

#include "engine/millennium_dos_int1c_prefix_eon.hpp"

namespace eon {

// Default $4f45 callback. The host supplies the interrupt frame and delivery
// identity. This models only an idle map caller and valid calendar state.
[[nodiscard]] inline MillenniumDosInt1cPrefixResult advance_millennium_dos_int1c_minute(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTimerHookEonCheckpoint& hook,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory,
    const MillenniumDosInt1cDelivery& delivery) {
    MillenniumDosInt1cPrefixResult rejected;
    rejected.error = "Minute callback requires the owned idle map timer and valid clock state";
    const bool cursor_wait = sequence.map_navigation && sequence.next_instruction == 0x76e9
        && sequence.next_target == 0x0b76;
    const bool idle_map = (!sequence.map_navigation || sequence.target_order_map_alias)
        && sequence.next_instruction == 0x760f && sequence.next_target == 0x7610;
    if (!sequence.generation || sequence.generation != hook.generation
        || sequence.game_segment != hook.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || (!cursor_wait && !idle_map)
        || sequence.map_function_nine || sequence.map_function_ten) return rejected;
    auto prefix = advance_millennium_dos_int1c_prefix(game, hook, memory, delivery);
    if (!prefix.accepted || prefix.callback != 0x4f45) return rejected;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x4f45U, 0x7fU}, {0x4ef3U, 14U},
             {0x40d9U, 4U}, {0x76e9U, 7U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return rejected;
    if (idle_map)
        for (unsigned i = 0; i < 0x19U; ++i)
            if (byte(0x7601U + i) != game[0x7501U + i]) return rejected;
    if (idle_map && sequence.map_navigation)
        for (unsigned i = 0; i < 3; ++i)
            if (byte(0xafddU + i) != game[0xaeddU + i]) return rejected;
    const auto counter_lo = byte(0x40ef), counter_hi = byte(0x40f0);
    const auto second = byte(0xda15);
    if (byte(0x40f1) != 0x44 || byte(0x40f2) != 4
        || counter_lo != 0x43 || counter_hi != 4
        || !second || *second >= 60 || byte(0x40fb) != 0 || byte(0xda1b) != 0)
        return rejected;
    const auto put = [&](unsigned at, std::uint8_t value) {
        prefix.effects.effects.push_back({prefix.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0xda1d, 0);
    put(0xda1b, 1);
    const bool hour_roll = *second == 59;
    put(0xda15, hour_roll ? 0 : static_cast<std::uint8_t>(*second + 1U));
    if (hour_roll) {
        const auto hour = byte(0xda14);
        if (!hour || *hour >= 24) return rejected;
        const bool day_roll = *hour == 23;
        put(0xda14, day_roll ? 0 : static_cast<std::uint8_t>(*hour + 1U));
        if (day_roll) {
            const auto day = byte(0xda16), month = byte(0xda17), limit = byte(0xda1c);
            const auto lo = byte(0xda18), hi = byte(0xda19);
            if (!day || !month || !limit || !lo || !hi || *month < 1 || *month > 12
                || *day < 1 || *day > *limit
                || *limit != game[0x4ef3U - 0x100U + *month]) return rejected;
            const bool month_roll = *day == *limit;
            put(0xda16, month_roll ? 1 : static_cast<std::uint8_t>(*day + 1U));
            if (month_roll) {
                const bool year_roll = *month == 12;
                const auto next_month = static_cast<std::uint8_t>(year_roll ? 1 : *month + 1U);
                put(0xda17, next_month);
                put(0xda1c, game[0x4ef3U - 0x100U + next_month]);
                if (year_roll) {
                    const auto year = static_cast<std::uint16_t>((static_cast<unsigned>(*hi) << 8U) | *lo);
                    const auto next_year = static_cast<std::uint16_t>(year + 1U);
                    put(0xda18, static_cast<std::uint8_t>(next_year));
                    put(0xda19, static_cast<std::uint8_t>(next_year >> 8U));
                }
            }
        }
    }
    prefix.next_instruction = 0x4213;
    return prefix;
}

} // namespace eon

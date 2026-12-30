#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

enum class MillenniumDosCalendarDelivery { unconfirmed, eon_timer_irq };

// Local $4fbb callback only. Delivery by the timer IRQ is a separate boundary.
// The caller must own the scheduled dispatch and its timer state.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_calendar_callback(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const MillenniumDosCalendarDelivery delivery) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Calendar callback requires the owned scheduled day transition";
    if (delivery != MillenniumDosCalendarDelivery::eon_timer_irq
        || !sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || !sequence.map_function_ten || sequence.map_function_nine || !sequence.map_navigation
        || !((sequence.next_instruction == 0x73cc && sequence.next_target == 0x7bcb)
            || (sequence.next_instruction == 0x73cf && sequence.next_target == 0xa2a0)
            || (sequence.next_instruction == 0x73d2 && !sequence.next_target))) return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x41acU, 0x90U}, {0x4f74U, 0x52U},
             {0x4ef3U, 14U}, {0x7384U, 0x8bU}, {0x73ccU, 0x1bU}, {0x4140U, 0x1cU}}) {
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    }
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto counter = word(0x40ef), limit = word(0x40f1), target = word(0x40f3);
    const auto ticks = word(0x40ed);
    const auto month = byte(0xda17), day = byte(0xda16);
    const auto year = word(0xda18);
    const auto month_limit = byte(0xda1c), pending = byte(0xda1b);
    if (!counter || !limit || !target || !ticks || !month || !day || !year
        || !month_limit || !pending || *target != 0x4fbb || *limit != 6
        || static_cast<std::uint16_t>(*counter + 1U) < *limit
        || byte(0x40fb) != 0 || *pending != 0
        || *month < 1 || *month > 12 || *day < 1
        || *month_limit != game[0x4ef3U - 0x100U + *month]
        || *day > *month_limit) return out;
    // $41e5 increments AX and $41e8 uses an unsigned below branch.
    // F10 initializes the counter to $17. A pending day may let subsequent
    // interrupts increment it further before the callback is admitted.
    // $4f74 uses the original month-length table, with a fixed February.
    const bool new_month = *day == *month_limit;
    const bool new_year = new_month && *month == 12;
    const auto next_month = static_cast<std::uint8_t>(new_year ? 1 : *month + 1U);
    out.effects = {"millennium-calendar-callback-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, at},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto b = MemoryTransferElementWidth::byte, w = MemoryTransferElementWidth::word;
    put(0xda16, b, new_month ? 1 : static_cast<std::uint16_t>(*day + 1U));
    put(0xda1b, b, 1);
    if (new_month) {
        put(0xda17, b, next_month);
        put(0xda1c, b, game[0x4ef3U - 0x100U + next_month]);
        if (new_year) put(0xda18, w, static_cast<std::uint16_t>(*year + 1U));
    }
    put(0xda1d, b, 3);
    put(0x40ed, w, static_cast<std::uint16_t>(*ticks + 1U));
    put(0x40ef, w, 0);
    // The $4221 increment belongs to the nonzero $40fb branch, which
    // bypasses the callback. This route leaves $40f7 unchanged.
    out.checkpoint = sequence;
    // The local callback returns through $4213. Leave IRQ delivery and
    // subsequent status drawing to their own owners.
    out.checkpoint.next_instruction = 0x4213;
    out.checkpoint.next_target = 0;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

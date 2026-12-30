#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $7bee calls $4f26 only while $da03 is set. A pending calendar
// change then calls the common status renderer at $52f9. The renderer
// and its return are separate services.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_calendar_display(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Calendar display requires the owned pending status caller";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.status_update_dispatch || sequence.calendar_display_active
        || sequence.next_instruction != 0x7be2 || sequence.next_target
        || game.size() != 54391 || to_hex(sha256(game)) !=
            "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x7be2U, 0x18U}, {0x4f26U, 0x1fU},
             {0x52f9U, 0x1aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto month = byte(0xda17), day = byte(0xda16), limit = byte(0xda1c);
    if (byte(0xda03) != 1 || byte(0xda1b) != 1 || !month || !day || !limit
        || *month < 1 || *month > 12 || *day < 1 || *day > *limit
        || *limit != game[0x4ef3U - 0x100U + *month]) return out;
    for (unsigned i = 0; i < 2; ++i) if (!byte(0xda18U + i)) return out;
    // $7be4 clears the selector before the calendar call. The date
    // acknowledgement at $4f3b follows the renderer return.
    out.effects = {"millennium-calendar-selector-clear-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda1d},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    out.checkpoint = sequence;
    out.checkpoint.calendar_display_active = true;
    out.checkpoint.next_instruction = 0x4f3b;
    out.checkpoint.next_target = 0x52f9;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

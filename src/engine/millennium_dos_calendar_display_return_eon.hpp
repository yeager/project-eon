#pragma once

#include "engine/millennium_dos_calendar_display_prefix_eon.hpp"

namespace eon {

// The common renderer has returned to $4f3b. Acknowledge the calendar
// change and the enclosing $7bee caller before the separate $a337 call.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_calendar_display(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& rendered,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Calendar display return requires the owned renderer return";
    if (!rendered.generation || !rendered.game_segment || !rendered.eon_owned
        || rendered.original_execution_observed || !rendered.calendar_display_active
        || !rendered.status_update_dispatch || rendered.next_instruction != 0x4f3b
        || rendered.next_target || game.size() != 54391 || to_hex(sha256(game)) !=
            "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(rendered.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x4f3bU, 0x0aU}, {0x7beeU, 0x0cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0xda1b) != 1 || byte(0xda03) != 1 || byte(0x4f07) != 1) return out;
    out.effects = {"millennium-calendar-display-return-" + std::to_string(rendered.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto at : {0xda1bU, 0xda03U})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, rendered.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    out.checkpoint = rendered;
    out.checkpoint.calendar_display_active = false;
    out.checkpoint.next_instruction = 0x7bf6;
    out.checkpoint.next_target = 0xa337;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

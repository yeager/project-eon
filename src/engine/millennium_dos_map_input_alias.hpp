#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $afdd jumps to the shared map-input handler without modifying registers.
// AX retains the original dispatch-table entry.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_map_input_alias(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map alias requires the owned $afdd dispatch";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.next_instruction != 0x760f || prior.next_target != 0xafdd || prior.ax != 0xafdd
        || prior.helper_segment || prior.helper_offset || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0xafddU, 3U}, {0x7610U, 10U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    if (game[0xaedd] != 0xe9 || static_cast<std::uint16_t>(0xafe0U + static_cast<std::uint16_t>(
        game[0xaede] | (static_cast<unsigned>(game[0xaedf]) << 8U))) != 0x7610) return out;
    out.checkpoint = prior;
    out.checkpoint.next_target = 0x7610;
    out.checkpoint.map_navigation = true;
    out.checkpoint.target_order_map_alias = true;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

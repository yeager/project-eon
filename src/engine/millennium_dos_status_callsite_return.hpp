#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $a367 returns from $a337 to $7bf9. The latter returns to the
// original $7bcb caller, which must have been saved before dispatch.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_status_callsite(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status return requires the owned saved callsite";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch
        || !((prior.next_instruction == 0xa367
                && prior.status_animation_stage == MillenniumDosStatusAnimationStage::none)
            || (prior.next_instruction == 0x7bf9
                && prior.status_animation_stage == MillenniumDosStatusAnimationStage::table_timer_returned))
        || prior.next_target
        || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    unsigned caller;
    switch (prior.status_callsite) {
    case MillenniumDosStatusCallsite::main_loop: caller = 0xd3d8; break;
    case MillenniumDosStatusCallsite::map_loop: caller = 0x73cc; break;
    default: return out;
    }
    for (const auto& [start, count] : {std::pair{0xa367U, 1U}, {0x7bf6U, 4U}, {caller, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.status_callsite = MillenniumDosStatusCallsite::none;
    out.checkpoint.status_animation_stage = MillenniumDosStatusAnimationStage::none;
    out.checkpoint.status_animation_saved_increment = 0;
    out.checkpoint.status_update_dispatch = false;
    out.checkpoint.status_update_selector_one = false;
    out.checkpoint.next_instruction = caller == 0x73cc ? 0x73cf : 0xd3db;
    out.checkpoint.next_target = caller == 0x73cc ? 0xa2a0 : 0x0f05;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

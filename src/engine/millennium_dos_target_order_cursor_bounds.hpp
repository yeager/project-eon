#pragma once

#include "engine/millennium_dos_target_order_release_wait.hpp"

namespace eon {

// $b271 calls $ae28. The two mouse-limit services save their
// coordinates before INT 33h. Stop before the separate $b274 call.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_target_order_cursor_bounds(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order cursor bounds require the owned release return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb271 || prior.next_target
        || prior.helper_segment || prior.helper_offset || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xb271U, 7U}, {0xae28U, 0x12U},
             {0x0b1bU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    out.effects = {"millennium-target-order-cursor-bounds-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0x07e2U, 0U}, {0x07e4U, 0x26eU},
             {0x07e6U, 0x88U}, {0x07e8U, 0xbcU}})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xb274;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

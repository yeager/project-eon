#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $a2a0 can enter the map refresh when both flags are clear. Compute
// the bounded source loop and stop before the $bcf4 drawing service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_map_status_refresh(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map refresh requires owned $a2a0 and clear status flags";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.map_function_nine == prior.map_function_ten
        || prior.next_instruction != 0x73cf || prior.next_target != 0xa2a0
        || prior.status_update_dispatch || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x73cfU, 0x0bU}, {0xa2a0U, 0x47U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto length = byte(0xda26), tick = byte(0x40f5);
    if (byte(0xdb14) != 0 || byte(0xdb12) != 0 || !length || !tick) return out;
    const unsigned original = *tick & 31U;
    unsigned index = original;
    const auto limit = static_cast<std::uint8_t>(*length - 1U);
    // Subtracting three visits all 32 residues. The source compares the
    // unsigned byte CL with the five-bit index.
    unsigned iterations = 0;
    while (index > limit && iterations++ < 32U) index = (index - 3U) & 31U;
    if (index > limit) return out;
    const auto column = static_cast<std::uint8_t>(
        ((static_cast<std::uint8_t>(0x1aU - *length)) >> 2U) + (original & 3U) + 1U);
    out.effects = {"millennium-map-refresh-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    out.effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xda31},
        W::word, NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(index)});
    out.effects.effects.push_back({2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xdb12},
        W::byte, NativeRuntimeByteOrder::little_endian, column});
    out.checkpoint = prior; out.checkpoint.ax = 4;
    out.checkpoint.next_instruction = 0xa2e7; out.checkpoint.next_target = 0xbcf4;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

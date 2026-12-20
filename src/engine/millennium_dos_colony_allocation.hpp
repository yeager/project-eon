#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $b529 increments the colony count after the caller has selected and
// initialized its production entry. The subsequent record initialization
// remains a separate boundary.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_colony_allocation_count(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::uint16_t owned_bx) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Colony count requires the owned allocation entry";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.next_instruction != 0xb529 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (unsigned at = 0xb509; at < 0xb536; ++at)
        if (byte(at) != game[at - 0x100U]) return out;
    if (owned_bx < 0x2aa6 || (owned_bx - 0x2aa6U) % 0x1cU
        || (owned_bx - 0x2aa6U) / 0x1cU >= 38U) return out;
    const auto category = byte(owned_bx + 9U);
    if (!category || *category >= 38 || byte(0x2aa6U + 0x1cU * *category + 7U) != 0x65) return out;
    const auto count = byte(0xda26);
    if (!count || !*count || *count >= 28 || !byte(0xda3b) || !byte(0xda3c)) return out;
    out.effects = {"colony-allocation-count-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xda3b},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, *count},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xda26},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(*count + 1U)}}};
    out.checkpoint = prior;
    out.checkpoint.ax = static_cast<std::uint16_t>(*count + 1U);
    out.checkpoint.next_instruction = 0xb536;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

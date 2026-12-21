#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_colony_destination.hpp"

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
    const auto seg_lo = byte(0x0114), seg_hi = byte(0x0115);
    if (!seg_lo || !seg_hi || !(*seg_lo | *seg_hi) || prior.si < 4
        || (prior.si - 4U) % 0x50U || (prior.si - 4U) / 0x50U >= 32) return out;
    const auto pool = static_cast<std::uint16_t>(*seg_lo | (static_cast<unsigned>(*seg_hi) << 8U));
    const auto kind = memory.read_dos_owned_byte(pool, static_cast<std::uint16_t>(prior.si + 0x0eU));
    const auto lo = memory.read_dos_owned_byte(pool, static_cast<std::uint16_t>(prior.si + 0x1cU));
    const auto hi = memory.read_dos_owned_byte(pool, static_cast<std::uint16_t>(prior.si + 0x1dU));
    if (!kind || !lo || !hi || memory.read_dos_owned_byte(pool, prior.si) != 0) return out;
    const auto destination = resolve_millennium_dos_colony_destination(game, memory, prior.game_segment,
        *kind, static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)));
    if (!destination.accepted || destination.row != owned_bx || byte(destination.flag_row + 7U) != 0x65)
        return out;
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

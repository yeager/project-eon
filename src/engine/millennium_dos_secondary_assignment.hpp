#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $9ff1 is the return from the second list's screen restore. The success
// branch assigns an available production row to the S.I.O.S. base. Error
// messages at $a04e/$a053/$a058 require a separate display service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult assign_millennium_dos_secondary_production(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Production assignment requires the owned $9ff1 selection";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.secondary_list_active || prior.next_instruction != 0x9ff1 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9ff1U, 0x93U}, {0x9750U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto ordinal = word(0x9726), row = word(0x972c);
    if (byte(0xda1e) != 0 || byte(0xda13) != 6 || word(0xda20) != 0x12cc
        || word(0x972a) != 0x2aa6 || word(0x972e) != 38 || !ordinal || !*ordinal || *ordinal > 38
        || !row || *row != 0x2aa6U + (*ordinal - 1U) * 0x1cU
        || byte(0x288c) != 5 || word(0x288e) != 0x47) return out;
    const auto progress = byte(*row + 7U);
    const auto category = word(*row + 2U);
    const auto kind = byte(*row + 1U), subtype = byte(*row + 4U), flags = byte(0x2894);
    if (!progress || *progress < 100 || !category || *category < 8 || *category >= 46
        || !kind || (*kind & 0x80U) || !subtype || *subtype > 7 || !flags
        || byte(0xdad8U + *category - 8U) != 0) return out;
    const auto selection = static_cast<std::uint8_t>(*subtype ? *subtype : 2);
    const auto mapped = byte(0x9750U + selection);
    if (!mapped) return out;
    const auto cx = static_cast<std::uint16_t>((static_cast<unsigned>(selection) << 8U) | (*kind ? *kind : 1U));
    out.effects = {"millennium-secondary-assignment-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x2894},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(*mapped | (*flags & 3U))},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xdb02},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, cx},
        {3, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xdb00},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, *category}}};
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x7fcd;
    out.checkpoint.next_target = 0;
    out.checkpoint.ax = *category;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

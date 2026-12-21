#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_secondary_special_branch.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosSecondaryAssignmentWarning {
    MillenniumDosSecondarySpecialBranch call;
    std::uint16_t saved_dx = 0;
};

// $a053 announces an occupied category. $a05b saves $da2e before
// calling $830f, and $a067 restores it before clearing the secondary slot.
[[nodiscard]] inline MillenniumDosSecondaryAssignmentWarning
prepare_millennium_dos_secondary_assignment_warning(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosSecondaryAssignmentWarning out;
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
    for (unsigned i = 0; i < 0x93; ++i)
        if (byte(0x9ff1U + i) != game[0x9ef1U + i]) return out;
    const auto ordinal = word(0x9726), row = word(0x972c), saved = word(0xda2e);
    if (byte(0xda1e) != 0 || byte(0xda13) != 6 || word(0xda20) != 0x12cc
        || word(0x972a) != 0x2aa6 || word(0x972e) != 38 || !ordinal || !*ordinal || *ordinal > 38
        || !row || *row != 0x2aa6U + (*ordinal - 1U) * 0x1cU || !saved) return out;
    const auto progress = byte(*row + 7U);
    const auto category = word(*row + 2U);
    // Only the Moon category currently has a complete localized warning view.
    if (!progress || *progress < 100 || category != 0x11
        || !byte(0xdad8U + *category - 8U) || byte(0xdad8U + *category - 8U) == 0) return out;
    out.saved_dx = *saved;
    out.call.accepted = true; out.call.ax = 0x16d; out.call.dx = *category;
    out.call.next_instruction = 0xa067; out.call.target = 0x830f;
    out.call.effects = {"millennium-secondary-busy-warning-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xda2e},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, *category}}};
    return out;
}

[[nodiscard]] inline MillenniumDosSecondarySpecialBranch finish_millennium_dos_secondary_assignment_warning(
    const NativeRuntimeMemory& memory, std::uint64_t generation, std::uint16_t cs, std::uint16_t saved_dx) {
    MillenniumDosSecondarySpecialBranch out;
    if (!generation || !cs) return out;
    const auto lo = memory.read_dos_owned_byte(cs, 0xda20), hi = memory.read_dos_owned_byte(cs, 0xda21);
    if (!lo || !hi) return out;
    const unsigned base = *lo | (static_cast<unsigned>(*hi) << 8U);
    if (!base || base > 0xffc7U) return out;
    for (unsigned at : {0xda2eU, 0xda2fU, base + 0x34U, base + 0x35U, base + 0x36U,
             base + 0x37U, base + 0x3aU, base + 0x3cU, base + 0x3dU})
        if (!memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at))) return out;
    out.effects = {"millennium-secondary-busy-return-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0xda2e, MemoryTransferElementWidth::word, saved_dx);
    for (unsigned offset : {0x34U, 0x36U, 0x3aU, 0x3cU})
        put(base + offset, offset == 0x3a ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, 0);
    out.accepted = true; out.next_instruction = 0x7fcd;
    return out;
}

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

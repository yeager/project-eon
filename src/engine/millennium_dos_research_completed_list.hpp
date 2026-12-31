#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

#include <array>

namespace eon {

struct MillenniumDosCompletedListStep {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0, next_target = 0;
};

[[nodiscard]] inline MillenniumDosCompletedListStep begin_millennium_dos_completed_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t entry, std::uint16_t caller_return);

// A click on the Research panel's first secondary rectangle dispatches
// $9d19 with the map's $76e9 return still saved. The old panel is no
// longer the owner of the subsequent cursor wait and redraw.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult enter_millennium_dos_completed_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Completed Research list requires the owned map callback";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0x76e8 || prior.next_target != 0x9d19
        || prior.cx != 0x9d19 || prior.secondary_assignment_return_active
        || prior.secondary_list_active || prior.completed_draw_phase) return out;
    const auto begin = begin_millennium_dos_completed_list(
        game, memory, prior.generation, prior.game_segment, 0x9d19, 0x76e9);
    if (!begin.accepted) return out;
    out.effects = begin.effects;
    out.checkpoint = prior;
    out.checkpoint.map_research_panel = false;
    out.checkpoint.ax = 0x11;
    out.checkpoint.next_instruction = begin.next_instruction;
    out.checkpoint.next_target = begin.next_target;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $9d19 first counts completed projects and builds the bit mask at $2aa2.
// The outline call at $9d1f is still outstanding on return.
[[nodiscard]] inline MillenniumDosCompletedListStep begin_millennium_dos_completed_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t entry, std::uint16_t caller_return) {
    MillenniumDosCompletedListStep out;
    if (!generation || !cs || entry != 0x9d19 || caller_return != 0x76e9
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0x9cddU, 0xeeU}, {0x76d7U, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0x75a9) != 0x40 || byte(0x75aa) != 0x19 || byte(0x75ab) != 0x9d
        || byte(0xda13) != 0 || byte(0xda1e) != 0 || byte(0x07d8) != 0) return out;
    std::array<std::uint8_t, 3> mask{};
    std::uint16_t count = 0;
    for (unsigned i = 0; i < 23; ++i) {
        const auto progress = byte(static_cast<std::uint16_t>(0x2823U + i * 0x1cU));
        if (!progress) return out;
        if (*progress >= 100) {
            mask[i / 8U] |= static_cast<std::uint8_t>(0x80U >> (i % 8U));
            ++count;
        }
    }
    // The source's list-copy loop assumes at least one completed project.
    if (!count) return out;
    out.effects = {"millennium-completed-list-mask-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (unsigned i = 0; i < mask.size(); ++i)
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x2aa2U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, mask[i]});
    out.effects.effects.push_back({out.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x2aa0},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, count});
    out.next_instruction = 0x9d22; out.next_target = 0x4d2c; out.accepted = true;
    return out;
}

// After the independently serviced $4d2c outline call, $9d22 copies only
// the fields used by the completed list. Drawing starts at $9d71.
[[nodiscard]] inline MillenniumDosCompletedListStep prepare_millennium_dos_completed_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, const MillenniumDosCompletedListStep& returned) {
    MillenniumDosCompletedListStep out;
    if (!returned.accepted || returned.next_instruction != 0x9d22 || returned.next_target != 0x4d2c
        || !generation || !cs || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0xeeU; ++i)
        if (byte(0x9cddU + i) != game[0x9bddU + i]) return out;
    if (byte(0x75a9) != 0x40 || byte(0x75aa) != 0x19 || byte(0x75ab) != 0x9d
        || byte(0xda13) != 0 || byte(0xda1e) != 0 || byte(0x07d8) != 0) return out;
    const auto count = word(0x2aa0);
    if (!count || !*count || *count > 23) return out;
    out.effects = {"millennium-completed-list-records-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    for (unsigned i = 0; i < 5; ++i) {
        const auto value = word(0x9cd1U + 2U * i);
        if (!value) return {};
        put(0x9758U + 2U * i, W::word, *value);
    }
    put(0x972a, W::word, 0x9a22); put(0x972e, W::word, *count);
    unsigned copied = 0;
    for (unsigned i = 0; i < 23; ++i) {
        const auto mask = byte(0x2aa2U + i / 8U), completed = byte(0x2823U + i * 0x1cU);
        if (!mask || !completed || ((*mask & (0x80U >> (i % 8U))) != 0) != (*completed >= 100)) return {};
        if (!(*mask & (0x80U >> (i % 8U)))) continue;
        const unsigned source = 0x281cU + i * 0x1cU, dest = 0x9a22U + copied * 0x1cU;
        const auto kind = byte(source), progress = byte(source + 6U);
        const auto graphics = word(source + 2U);
        if (!kind || !graphics || !progress) return {};
        put(dest, W::byte, *kind); put(dest + 2U, W::word, *graphics); put(dest + 6U, W::byte, *progress);
        ++copied;
    }
    if (copied != *count) return {};
    out.next_instruction = 0x9d71; out.accepted = true; return out;
}

} // namespace eon

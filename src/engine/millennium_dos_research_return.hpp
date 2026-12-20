#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $b891 calls $ae28 after the separately owned $4bf7 screen restore.
// $ae28 sets mouse limits through $0b1b/$0b2b. Its INT 33h calls do
// not draw a screen. The host must use the resulting limits on input.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_research_cursor_bounds(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research cursor bounds require the owned $b891 call after screen restore";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb894 || prior.next_target != 0xae28
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0xb88aU, 0x29U}, {0xae28U, 0x12U},
             {0x0b1bU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0xda13) != 5 || byte(0xda1e) != 5 || byte(0x07d8) != 0) return out;
    out.effects = {"millennium-research-cursor-bounds-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0x07e2U, 0U}, {0x07e4U, 0x26eU},
             {0x07e6U, 0x88U}, {0x07e8U, 0xbcU}})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    out.checkpoint = prior;
    out.checkpoint.next_target = 0;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $b894 restores the map hit lists saved by $b839 before $b85a.
// The saved AX was 1 at $b88a, so $b8b0's zero branch is not taken.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_research_map_restore(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research map restore requires the owned $ae28 return and saved map list";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb894 || prior.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0xb839U, 0x35U}, {0xb894U, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto count = byte(0x740f), second = byte(0x7412);
    const auto lo = byte(0x7410), hi = byte(0x7411);
    if (!count || !second || !lo || !hi || byte(0xda1e) != 5 || byte(0xda13) != 5
        || byte(0x07d8) != 0) return out;
    out.effects = {"millennium-research-map-restore-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x75ae, MemoryTransferElementWidth::byte, *count);
    put(0x75ac, MemoryTransferElementWidth::word, static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)));
    put(0x75a8, MemoryTransferElementWidth::byte, *second);
    put(0xda1e, MemoryTransferElementWidth::byte, 7);
    out.checkpoint = prior;
    out.checkpoint.ax = 1;
    out.checkpoint.next_instruction = 0xb0a5;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

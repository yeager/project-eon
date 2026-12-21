#pragma once

#include "engine/millennium_dos_target_confirmation.hpp"

namespace eon {

// After the screen and cursor calls have returned, $b894 restores the
// saved map list and pops the callback's zero into AX. The caller must
// establish those service returns and retain the actual stack frame.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult restore_millennium_dos_target_map(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::uint16_t ss, std::uint16_t sp,
    bool screen_and_cursor_returned) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target map restore requires owned returned services and zero callback frame";
    if (!screen_and_cursor_returned || !ss || sp == 0xffff || !prior.generation
        || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb891 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0xb839U, 0x35U}, {0xb886U, 0x2eU}, {0xae28U, 0x12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (memory.read_dos_owned_byte(ss, sp) != 0
        || memory.read_dos_owned_byte(ss, static_cast<std::uint16_t>(sp + 1U)) != 0
        || byte(0xda13) != 1 || byte(0xda1e) != 0 || byte(0x07d8) != 0) return out;
    const auto count = byte(0x740f), lo = byte(0x7410), hi = byte(0x7411), second = byte(0x7412);
    if (!count || !lo || !hi || !second) return out;
    out.effects = {"millennium-target-map-restore-" + std::to_string(prior.generation)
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
    out.checkpoint.ax = 0;
    out.checkpoint.next_instruction = 0xb8ac;
    out.accepted = true; out.error.clear();
    return out;
}

} // namespace eon

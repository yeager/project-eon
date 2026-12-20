#pragma once

#include "engine/millennium_dos_planet_info_gx.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"

namespace eon {

// $5b94 returns to $843f after the ordinary EGA path. A changed
// mode must first finish the two video calls and return through $d52b.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult return_millennium_dos_planet_gx(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxEgaReturnCheckpoint& ega, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Planet GX return requires the owned $843f caller and EGA/video return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_planet_panel || prior.next_instruction != 0x843f
        || prior.next_target != 0x5b1f || prior.ax != 0x0c
        || ega.generation != prior.generation || ega.game_segment != prior.game_segment
        || !ega.eon_owned || ega.original_execution_observed || ega.ax != 1
        || ega.value_changed != (ega.ax != ega.previous_value)
        || (ega.value_changed ? (ega.next_instruction != 0xd52c || !video || !video->eon_owned
                || video->original_interrupt_observed || video->generation != prior.generation
                || video->game_segment != prior.game_segment || !video->driver_segment
                || video->returned_ax != 0x34 || video->next_address != 0xd52b || video->driver_boundary)
            : (ega.next_instruction != 0x5b94 || video != nullptr))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0x843cU, 0x4aU}, {0x5b82U, 0x13U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x8471; out.checkpoint.next_target = 0x0bd7;
    out.effects = {"millennium-planet-gx-return-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a6},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x306f}}};
    out.accepted = true; out.error.clear(); return out;
}

// $0bd7 immediately returns when the cursor is already hidden. A visible
// cursor requires the separate cursor renderer and is not admitted here.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_planet_cursor_return(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Planet cursor return requires the owned hidden-cursor branch";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_planet_panel || prior.next_instruction != 0x8471
        || prior.next_target != 0x0bd7 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0) return out;
    for (const auto& [start, count] : {std::pair{0x8471U, 9U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x8474; out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_planet_text(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Planet text requires the owned $8474 return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_planet_panel || prior.next_instruction != 0x8474
        || prior.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 6; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x8474U + i))
            != game[0x8374U + i]) return out;
    out.checkpoint = prior; out.checkpoint.ax = 0xd0;
    out.checkpoint.next_instruction = 0x8477; out.checkpoint.next_target = 0x068a;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

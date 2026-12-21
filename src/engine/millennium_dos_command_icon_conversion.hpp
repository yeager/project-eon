#pragma once

#include "engine/millennium_dos_command_icon_continuation.hpp"
#include "engine/millennium_dos_post_gx_record_render_eon.hpp"

namespace eon {

struct MillenniumDosCommandIconConversion {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// $5b0f enables conversion before calling $5b1f.
[[nodiscard]] inline MillenniumDosCommandIconConversion
begin_millennium_dos_command_icon_conversion(std::span<const std::uint8_t> game,
    const MillenniumDosCommandIconContinuation& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosCommandIconConversion out;
    out.error = "Command conversion requires the owned category call and clear flag";
    const auto& s = prior.checkpoint;
    if (!prior.accepted || !s.generation || !s.game_segment || !s.eon_owned || s.original_execution_observed
        || !s.map_navigation || s.cx != 0xaf50 || s.next_instruction != 0xae84 || s.next_target != 0x5b0f
        || s.ax != 0x5aU + (prior.selector < 9 ? prior.selector : 9U) || s.remaining
        || s.command_icon_phase != 2 || s.command_icon_object != prior.object
        || s.command_icon_selector != prior.selector
        || !millennium_dos_command_icon_code_owned(game, memory, s.game_segment)
        || memory.read_dos_owned_byte(s.game_segment, 0x55ae) != 0) return out;
    const auto selected = millennium_dos_command_icon_selector(memory, s.game_segment);
    if (!selected || selected->first != prior.object || selected->second != prior.selector) return out;
    out.effects = {"millennium-command-conversion-" + std::to_string(s.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, s.game_segment, 0x55ae},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    out.checkpoint = s;
    out.checkpoint.next_instruction = 0x5b15;
    out.checkpoint.next_target = 0x5b1f;
    out.checkpoint.command_icon_phase = 3;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $5b3a prepares the descriptor before calling the conversion routine.
[[nodiscard]] inline MillenniumDosCommandIconConversion
prepare_millennium_dos_command_icon_conversion(std::span<const std::uint8_t> game,
    const MillenniumDosCommandIconConversion& prior,
    const MillenniumDosPostGxRecordRenderCheckpoint& render, const NativeRuntimeMemory& memory) {
    MillenniumDosCommandIconConversion out;
    out.error = "Command conversion preparation requires the owned rendered graphic";
    const auto& s = prior.checkpoint;
    if (!prior.accepted || !s.generation || !s.game_segment || !s.eon_owned || s.original_execution_observed
        || !s.map_navigation || s.cx != 0xaf50 || s.next_instruction != 0x5b15 || s.next_target != 0x5b1f
        || s.ax < 0x5a || s.ax > 0x63 || s.remaining || s.command_icon_phase != 3 || render.generation != s.generation
        || render.game_segment != s.game_segment || render.index != s.ax || !render.eon_owned
        || render.original_execution_observed || render.mcga || render.energy_direct
        || render.next_address != 0x5b3a || !render.width || !render.height
        || !render.decoded_segment || !render.planar_segment || render.decoded_segment == render.planar_segment
        || !millennium_dos_command_icon_code_owned(game, memory, s.game_segment)) return out;
    const auto cs = s.game_segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x4b; ++i)
        if (byte(static_cast<std::uint16_t>(0x5b3aU + i)) != game[0x5a3aU + i]) return out;
    const auto descriptor = static_cast<std::uint16_t>(0x55b0U + 6U * s.ax);
    for (unsigned i = 0; i < 6; ++i)
        if (byte(static_cast<std::uint16_t>(descriptor + i)) != game[descriptor - 0x100U + i]) return out;
    const auto mode = word(descriptor + 4U);
    if (byte(0x55ae) != 1 || word(0x010a) != 0 || word(0x010c) != render.decoded_segment
        || word(0x010e) != 0 || word(0x0110) != render.planar_segment
        || word(0x4362) != render.width || word(0x4364) != render.height || !mode || !*mode)
        return out;
    out.effects = {"millennium-command-conversion-prepare-" + std::to_string(s.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x4109, *mode);
    put(0x4348, render.width);
    put(0x434a, render.height);
    out.checkpoint = s;
    out.checkpoint.next_instruction = 0x5b6c;
    out.checkpoint.next_target = 0x47c6;
    out.checkpoint.command_icon_phase = 4;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

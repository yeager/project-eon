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
        || !s.map_navigation || (s.cx != 0xaf50 && s.cx != 0x6faa) || s.next_instruction != 0xae84 || s.next_target != 0x5b0f
        || s.ax != 0x5aU + (prior.selector < 9 ? prior.selector : 9U) || s.remaining
        || s.command_icon_phase != 2 || s.command_icon_object != prior.object
        || s.command_icon_selector != prior.selector
        || !millennium_dos_command_icon_code_owned(game, memory, s.game_segment)
        || memory.read_dos_owned_byte(s.game_segment, 0x55ae) != 0) return out;
    const auto selected = millennium_dos_command_icon_selector(memory, s.game_segment,s.cx==0x6faa);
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
        || !s.map_navigation || (s.cx != 0xaf50 && s.cx != 0x6faa) || s.next_instruction != 0x5b15 || s.next_target != 0x5b1f
        || s.ax < 0x5a || s.ax > 0x63 || s.remaining || s.command_icon_phase != 3 || render.generation != s.generation
        || render.game_segment != s.game_segment || render.index != s.ax || !render.eon_owned
        || render.original_execution_observed || render.energy_direct || render.base_direct
        || render.mcga != (s.cx==0x6faa) || render.next_address != 0x5b3a || !render.width || !render.height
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

// $47c6 takes the immediate $48e9 return for MCGA mode 1. The
// descriptor is then consumed by $5b76 before the video interrupt.
[[nodiscard]] inline MillenniumDosCommandIconConversion
finish_millennium_dos_command_icon_mcga_conversion(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& s,
    const MillenniumDosPostGxRecordRenderCheckpoint& render, const NativeRuntimeMemory& memory) {
    MillenniumDosCommandIconConversion out;
    out.error = "Command MCGA conversion requires the owned mode-one descriptor";
    if (!s.generation || !s.game_segment || !s.eon_owned || s.original_execution_observed
        || !s.map_navigation || s.cx != 0x6faa || s.command_icon_phase != 4
        || s.next_instruction != 0x5b6c || s.next_target != 0x47c6 || s.remaining
        || !render.mcga || !render.eon_owned || render.original_execution_observed
        || render.energy_direct || render.base_direct || render.generation != s.generation
        || render.game_segment != s.game_segment || render.index != s.ax || render.next_address != 0x5b3a
        || s.ax < 0x5a || s.ax > 0x63 || !millennium_dos_command_icon_code_owned(game, memory, s.game_segment))
        return out;
    const auto cs = s.game_segment;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x47c6U, 0x1aU}, {0x48e9U, 0xcU}, {0x5b6cU, 0x1aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto descriptor = 0x55b0U + 6U * s.ax;
    for (unsigned i = 0; i < 6; ++i)
        if (byte(descriptor + i) != game[descriptor - 0x100U + i]) return out;
    const auto x = word(descriptor), y = word(descriptor + 2U);
    if (!x || !y || byte(0x4368) != 1 || byte(0xda05) != 1 || byte(0x55ae) != 1
        || word(0x4348) != render.width || word(0x434a) != render.height
        || word(0x010a) != 0 || word(0x010c) != render.decoded_segment
        || word(0x010e) != 0 || word(0x0110) != render.planar_segment) return out;
    out.effects = {"millennium-command-mcga-convert-" + std::to_string(s.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x4350, MemoryTransferElementWidth::byte, 0);
    put(0x435c, MemoryTransferElementWidth::word, *x);
    put(0x435a, MemoryTransferElementWidth::word, *y);
    out.checkpoint = s;
    out.checkpoint.command_icon_phase = 5;
    out.checkpoint.next_instruction = 0x5b82;
    out.checkpoint.next_target = 0x0124;
    out.checkpoint.ax = 0x1b;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

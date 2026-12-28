#pragma once

#include "engine/millennium_dos_energy_sound_return_eon.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"

namespace eon {

// $7f5e calls $5abb, which selects GX $4a+(AX & $3f).
// $5b1f loads the record when the signed index is <= the directory count.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult prepare_millennium_dos_research_post_draw(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research sound requires the owned post-draw return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_analysis_panel || !prior.analysis_research
        || prior.analysis_phase != 8 || prior.next_instruction != 0x7f5e || prior.next_target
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
    for (const auto& [start, count] : {std::pair{0x7f5eU, 0x11U}, {0x5abbU, 9U},
             {0x5b1fU, 13U}, {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto index = word(0x7bfa), high_water = word(0x105c);
    const auto record_lo = byte(0x12fa), record_hi = byte(0x12fb);
    if (!index || !high_water || !record_lo || !record_hi || byte(0x07d8) != 0
        || !byte(0xd0c7) || !byte(0xd0c8)) return out;
    const unsigned record = *record_lo | (static_cast<unsigned>(*record_hi) << 8U);
    if (!record) return out;
    const auto progress = byte(0x281cU + record - 1U + 7U);
    const auto expected = record >= 8 && record <= 45 ? std::optional<std::uint16_t>{0x0d}
        : word(0x281cU + record - 1U + 4U);
    if (!progress || *progress < 100 || !expected || index != expected) return out;
    const auto gx = static_cast<std::uint16_t>(0x4aU + (*index & 0x3fU));
    if (*high_water != 180 || (gx != 0x4a && gx != 0x55 && gx != 0x57)
        || (*index != 0 && *index != 0x0b && *index != 0x0d)) {
        out.error = "Research return requires an unadmitted GX descriptor index=" + std::to_string(*index)
            + " gx=" + std::to_string(gx) + " high_water=" + std::to_string(*high_water)
            + " record=" + std::to_string(record);
        return out;
    }
    // The CALL to $5abb tail-jumps to $5b1f. The saved return address is
    // $7f64. No sound request occurs until the GX call actually returns.
    out.checkpoint = prior;
    out.checkpoint.ax = gx;
    out.checkpoint.next_instruction = 0x5ac1;
    out.checkpoint.next_target = 0x5b1f;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $5ac1 is a tail jump. The ordinary GX loader receives the same
// six-byte directory stride as $5b2c..$5b37.
[[nodiscard]] inline MillenniumDosPostGxIndexSetupResult prepare_millennium_dos_research_gx_index(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxIndexSetupResult r;
    r.error = "Research GX index requires the owned $5ac1 tail call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_analysis_panel
        || !prior.analysis_research || prior.analysis_phase != 8 || prior.next_instruction != 0x5ac1
        || prior.next_target != 0x5b1f || (prior.ax != 0x4a && prior.ax != 0x55 && prior.ax != 0x57) || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return r;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x5abbU, 9U}, {0x5b1fU, 0x1bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    if (byte(0x105c) != 180 || byte(0x105d) != 0
        || byte(0x7bfa) != static_cast<std::uint8_t>(prior.ax - 0x4aU)
        || byte(0x7bfb) != 0) return r;
    r.checkpoint.generation = prior.generation;
    r.checkpoint.game_segment = prior.game_segment;
    r.checkpoint.index = prior.ax;
    r.checkpoint.count = 180;
    r.checkpoint.scaled_offset = static_cast<std::uint16_t>(prior.ax * 6U);
    r.accepted = true;
    r.error.clear();
    return r;
}

// Resume only after the normal GX render, video return and game comparison
// have completed. The saved CALL return address is $7f64.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_research_gx(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Research GX return requires the owned comparison and video";
    const auto index = prepare_millennium_dos_research_gx_index(game, prior, memory);
    if (!index.accepted || returned.generation != prior.generation
        || returned.game_segment != prior.game_segment || !returned.eon_owned
        || returned.original_execution_observed
        || ((!returned.value_changed && returned.next_instruction != 0x5b94)
            || (returned.value_changed && (returned.next_instruction != 0xd52c || !video
                || !video->eon_owned || video->original_interrupt_observed
                || video->generation != prior.generation || video->game_segment != prior.game_segment
                || video->driver_boundary || video->returned_ax != 0x34 || video->next_address != 0xd52b))))
        return r;
    for (unsigned i = 0; i < 0x13; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x5b82U + i))
            != game[0x5a82U + i]) return r;
    r.checkpoint = prior;
    r.checkpoint.next_instruction = 0x7f64;
    r.checkpoint.next_target = 0;
    r.accepted = true;
    r.error.clear();
    return r;
}

// $7f64 loads AX=$010a and calls $d0c9 only after the GX returns.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult prepare_millennium_dos_research_sound(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Research sound requires the owned GX return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_analysis_panel
        || !prior.analysis_research || prior.analysis_phase != 8 || prior.next_instruction != 0x7f64
        || prior.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return r;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x7f5eU, 0x11U}, {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    const auto enabled = byte(0x0121);
    if (!enabled || byte(0x07d8) != 0 || !byte(0xd0c7) || !byte(0xd0c8)) return r;
    r.effects = {"millennium-research-sound-save-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xd0c7},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x010a}}};
    r.checkpoint = prior;
    r.checkpoint.ax = *enabled ? 0x010a : 0x13;
    r.checkpoint.next_instruction = *enabled ? 0x7f6a : 0x0129;
    r.checkpoint.next_target = *enabled ? 0 : 0x91;
    r.accepted = true;
    r.error.clear();
    return r;
}

} // namespace eon

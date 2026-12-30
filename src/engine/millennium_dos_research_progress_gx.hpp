#pragma once

#include "engine/millennium_dos_research_panel_coordinator.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"

namespace eon {

// $8137 calls the ordinary GX loader for index $6f when an unassigned
// second slot retains a nonzero, incomplete progress value.
[[nodiscard]] inline MillenniumDosPostGxIndexSetupResult prepare_millennium_dos_research_progress_gx(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchPanelCheckpoint& panel) {
    MillenniumDosPostGxIndexSetupResult out;
    out.error = "Research progress GX requires the owned incomplete slot";
    const auto& q = panel.request;
    if (!millennium_dos_research_panel_receipt_matches(panel, q, memory)
        || memory.revision() != q.memory_revision || panel.phase != MillenniumDosResearchPanelPhase::body
        || q.target != 0x5b1f || q.argument != 0x6f || q.return_instruction != 0x813d
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(panel.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x811fU, 0x1eU}, {0x5b1fU, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto progress = byte(0x1306);
    if (byte(0x1300) != 0 || !progress || !*progress || *progress >= 100
        || byte(0x105c) != 180 || byte(0x105d) != 0) return out;
    out.checkpoint.generation = panel.generation;
    out.checkpoint.game_segment = panel.game_segment;
    out.checkpoint.index = q.argument;
    out.checkpoint.count = 180;
    out.checkpoint.scaled_offset = q.argument * 6U;
    out.accepted = true; out.error.clear(); return out;
}

// The same GX/video return contract applies to the second call. Reuse
// the normal body transition only after the actual GX return is admitted.
[[nodiscard]] inline MillenniumDosResearchPanelTransition finish_millennium_dos_research_progress_gx(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchPanelCheckpoint& panel,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosResearchPanelTransition out;
    out.error = "Research progress GX return is detached";
    if (!prepare_millennium_dos_research_progress_gx(game, memory, panel).accepted
        || returned.generation != panel.generation || returned.game_segment != panel.game_segment
        || !returned.eon_owned || returned.original_execution_observed
        || (!returned.value_changed && returned.next_instruction != 0x5b94)
        || (returned.value_changed && (returned.next_instruction != 0xd52c || !video
            || !video->eon_owned || video->original_interrupt_observed
            || video->generation != panel.generation || video->game_segment != panel.game_segment
            || video->driver_boundary || video->returned_ax != 0x34 || video->next_address != 0xd52b)))
        return out;
    for (unsigned i = 0; i < 0x13; ++i)
        if (memory.read_dos_owned_byte(panel.game_segment, static_cast<std::uint16_t>(0x5b82U + i))
            != game[0x5a82U + i]) return out;
    return advance_millennium_dos_research_panel_sequence(game, memory, panel, panel.request);
}

} // namespace eon

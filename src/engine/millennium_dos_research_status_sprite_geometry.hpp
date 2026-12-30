#pragma once

#include "engine/millennium_dos_research_status_sprite.hpp"
#include "engine/millennium_dos_post_gx_caller_preparation_eon.hpp"
#include "engine/millennium_dos_map_high_gx_geometry.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_video_workspace_eon.hpp"

namespace eon {

// Four-byte $5916 entries and the corresponding type-2 GX headers.
// These dimensions follow the decoder's row/column order.
[[nodiscard]] inline std::optional<MillenniumDosMapHighGxGeometry>
millennium_dos_research_status_sprite_geometry(std::uint16_t index) {
    constexpr std::array<MillenniumDosMapHighGxGeometry, 13> entries{{
        {176,115,40,107}, {176,101,34,87}, {176,107,36,118},
        {176,105,47,128}, {176,94,57,96}, {224,84,59,135},
        {168,82,57,154}, {166,84,69,154}, {166,72,86,158},
        {162,55,92,83}, {224,49,55,71}, {192,86,67,60}, {208,74,8,112}
    }};
    if (index < 0x7d || index > 0x89) return std::nullopt;
    return entries[index - 0x7dU];
}

// $5b08 restores SI and jumps to $5b4e. With $55ae clear, the two
// words at SI become the display descriptor's X and Y. The mode word
// at $4109 is unchanged. The ordinary $0124 call follows this preparation.
[[nodiscard]] inline MillenniumDosPostGxCallerPreparationResult
prepare_millennium_dos_research_status_display(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosResearchStatusSprite& plan,
    const MillenniumDosPostGxRecordRenderCheckpoint& render) {
    MillenniumDosPostGxCallerPreparationResult out;
    out.error = "Research status display requires its owned sprite render";
    const auto geometry = millennium_dos_research_status_sprite_geometry(plan.index.index);
    if (!geometry || !render.research_status || !plan.index.research_status
        || !admit_millennium_dos_research_status_sprite_render(plan, render)
        || render.width != geometry->rows || render.height != geometry->columns
        || !render.decoded_segment || (!render.mcga && (!render.planar_segment
            || render.plane_stride != geometry->plane_stride()))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = plan.index.game_segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        if (at == 0xffffU) return std::nullopt;
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x5b08U, 7U}, {0x5b4eU, 0x4bU},
             {static_cast<unsigned>(plan.table_offset), 4U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0x55ae) != 0 || byte(0xda05) != (render.mcga ? 1 : 4)
        || word(0x7bfa) != plan.selector || word(plan.table_offset) != geometry->x
        || word(static_cast<std::uint16_t>(plan.table_offset + 2U)) != geometry->y
        || word(0x4362) != render.width || word(0x4364) != render.height
        || word(0x434c) != 0 || word(0x434e) != (render.mcga ? render.decoded_segment : render.planar_segment))
        return out;
    out.checkpoint.generation = plan.index.generation;
    out.checkpoint.game_segment = cs;
    out.checkpoint.index = plan.index.index;
    out.checkpoint.ax = 6;
    out.checkpoint.research_status = true;
    out.effects = {"millennium-research-status-display-" + std::to_string(plan.index.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x4348, render.width); put(0x434a, render.height);
    put(0x435c, geometry->x); put(0x435a, geometry->y);
    out.accepted = true; out.error.clear(); return out;
}

// $5b82 returns through the normal video wrapper. Only an owned comparison
// and, when needed, the final video return can resume the saved $810b caller.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_research_status_display(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxRecordRenderCheckpoint& render,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr,
    const MillenniumDosPostGxMcgaCopy* mcga_copy = nullptr,
    const MillenniumDosPostGxMcgaVideoWorkspace* mcga_return = nullptr) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research status display return is detached";
    if (!sequence.map_research_panel || !sequence.map_navigation || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x810b
        || sequence.next_target != 0x5a9c || !render.research_status) return out;
    const auto plan = plan_millennium_dos_research_status_sprite(game, memory,
        {MillenniumDosResearchPanelPhase::body, sequence.game_segment, sequence.generation,
         {sequence.next_target, sequence.ax, sequence.next_instruction, 0, 0,
          sequence.generation, memory.revision()}});
    const auto g = millennium_dos_research_status_sprite_geometry(plan.index.index);
    if (!plan.accepted || !g || !admit_millennium_dos_research_status_sprite_render(plan, render)
        || render.width != g->rows || render.height != g->columns
        || returned.generation != sequence.generation || returned.game_segment != sequence.game_segment
        || !returned.eon_owned || returned.original_execution_observed
        || returned.value_changed != (returned.ax != returned.previous_value)
        || !memory.read_dos_owned_byte(sequence.game_segment, 0x4109)
        || !memory.read_dos_owned_byte(sequence.game_segment, 0x410a)
        || returned.ax != (memory.read_dos_owned_byte(sequence.game_segment, 0x4109).value()
            | (static_cast<unsigned>(memory.read_dos_owned_byte(sequence.game_segment, 0x410a).value()) << 8U))
        || memory.read_dos_owned_byte(sequence.game_segment, 0x55ac) != (returned.ax & 0xffU)
        || memory.read_dos_owned_byte(sequence.game_segment, 0x55ad) != (returned.ax >> 8U)
        || (render.mcga && (!mcga_copy || mcga_copy->generation != sequence.generation
            || mcga_copy->game_segment != sequence.game_segment || mcga_copy->return_ip != 0x5b85
            || !mcga_copy->driver_segment || (returned.value_changed && (!mcga_return || !video
                || mcga_return->generation != sequence.generation || mcga_return->game_segment != sequence.game_segment
                || mcga_return->driver_segment != mcga_copy->driver_segment || mcga_return->next_address != 0xd52b
                || video->driver_segment != mcga_copy->driver_segment)) || (!returned.value_changed && mcga_return)))
        || (!render.mcga && (mcga_copy || mcga_return))
        || (returned.value_changed ? (returned.next_instruction != 0xd52c || !video
            || !video->eon_owned || video->original_interrupt_observed || video->generation != sequence.generation
            || video->game_segment != sequence.game_segment || video->driver_boundary
            || video->returned_ax != (render.mcga ? 0x100 : 0x34) || video->next_address != 0xd52b)
            : returned.next_instruction != 0x5b94 || video != nullptr)) return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(at)); };
    for (unsigned i = 0; i < 0x13; ++i)
        if (byte(0x5b82U + i) != game[0x5a82U + i]) return out;
    const auto progress = byte(0x1306), slot = byte(0x1300);
    if (!progress || !slot || *slot) return out;
    out.checkpoint = sequence;
    out.checkpoint.next_instruction = *progress && *progress < 100 ? 0x813d : 0x8142;
    out.checkpoint.next_target = *progress && *progress < 100 ? 0x5b1f : 0x0b76;
    out.checkpoint.ax = *progress && *progress < 100 ? 0x6f : 3;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_research_panel_coordinator.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"
#include "engine/millennium_dos_research_progress_gx.hpp"

namespace eon {

[[nodiscard]] inline MillenniumDosResearchPanelCheckpoint
millennium_dos_research_panel_gx_request(const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    return {sequence.next_instruction == 0x813d ? MillenniumDosResearchPanelPhase::body
                                               : MillenniumDosResearchPanelPhase::prefix,
        sequence.game_segment, sequence.generation,
        {sequence.next_target, sequence.ax, sequence.next_instruction, 0, 0,
         sequence.generation, memory.revision()}};
}

// The base map dispatches the selected callback after cursor hide.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult enter_millennium_dos_research_panel(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research panel requires the owned base-map callback";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || (prior.map_navigation && !prior.map_research_panel) || prior.next_instruction != 0x76e8
        || prior.next_target != 0x7fb0 || prior.cx != 0x7fb0 || prior.status_action_video)
        return out;
    const auto entry = begin_millennium_dos_research_panel(game, memory, prior.game_segment, 0x7fb0, 0x76e9);
    if (!entry.accepted) return out;
    out.checkpoint = prior;
    out.checkpoint.map_navigation = true;
    out.checkpoint.map_research_panel = true;
    out.checkpoint.ax = entry.argument;
    out.checkpoint.next_instruction = entry.return_instruction;
    out.checkpoint.next_target = entry.target;
    out.checkpoint.remaining = 1;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $7fb3 calls $5b1f directly. Return the ordinary loader's input, without
// claiming that the graphics or video calls have completed.
[[nodiscard]] inline MillenniumDosPostGxIndexSetupResult
prepare_millennium_dos_research_panel_gx(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosResearchPanelCheckpoint& panel) {
    MillenniumDosPostGxIndexSetupResult out;
    out.error = "Research panel GX requires the owned $7fb3 call";
    const auto& q = panel.request;
    if (q.return_instruction == 0x813d)
        return prepare_millennium_dos_research_progress_gx(game, memory, panel);
    if (!millennium_dos_research_panel_receipt_matches(panel, q, memory)
        || memory.revision() != q.memory_revision || panel.phase != MillenniumDosResearchPanelPhase::prefix
        || q.target != 0x5b1f || q.argument != 0x6e || q.return_instruction != 0x7fb6
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(panel.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x7fb0U, 6U}, {0x5b1fU, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0x105c) != 180 || byte(0x105d) != 0 || (byte(0xda05) != 1 && byte(0xda05) != 4))
        return out;
    out.checkpoint.generation = panel.generation;
    out.checkpoint.game_segment = panel.game_segment;
    out.checkpoint.index = q.argument;
    out.checkpoint.count = 180;
    out.checkpoint.scaled_offset = q.argument * 6U;
    out.accepted = true;
    out.error.clear();
    return out;
}

// The ordinary GX renderer and comparison must return first. A changed video
// value additionally requires the real final-video return.
[[nodiscard]] inline MillenniumDosResearchPanelTransition
finish_millennium_dos_research_panel_gx(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosResearchPanelCheckpoint& panel,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosResearchPanelTransition out;
    out.error = "Research panel GX return is detached";
    if (!prepare_millennium_dos_research_panel_gx(game, memory, panel).accepted
        || returned.generation != panel.generation || returned.game_segment != panel.game_segment
        || !returned.eon_owned || returned.original_execution_observed
        || (!returned.value_changed && returned.next_instruction != 0x5b94)
        || (returned.value_changed && (returned.next_instruction != 0xd52c || !video
            || !video->eon_owned || video->original_interrupt_observed
            || video->generation != panel.generation || video->game_segment != panel.game_segment
            || video->driver_boundary || (video->returned_ax != 0x34
                && !(video->returned_ax == 0x100
                    && memory.read_dos_owned_byte(panel.game_segment, 0xda05) == 1))
            || video->next_address != 0xd52b)))
        return out;
    for (unsigned i = 0; i < 0x13; ++i)
        if (memory.read_dos_owned_byte(panel.game_segment, static_cast<std::uint16_t>(0x5b82U + i))
            != game[0x5a82U + i]) return out;
    return advance_millennium_dos_research_panel_sequence(game, memory, panel, panel.request);
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_research_panel_live_gx(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr,
    std::span<const std::uint8_t> ega_driver = {}) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research panel live GX return is detached";
    if (!sequence.map_research_panel || !sequence.map_navigation || !sequence.eon_owned
        || sequence.original_execution_observed) return out;
    // AX=2 takes the indexed branch at $d535. The $d52b return above
    // belongs to the nested $d515 call. The table copy and $20 interrupt
    // at $d56c still precede the return to $7fb6.
    std::vector<std::pair<std::uint16_t, std::uint16_t>> table_writes;
    if (returned.value_changed && returned.ax == 1) {
        // $d52c masks and decrements AX. Mode one returns directly through
        // $d515, without the $d535 indexed EGA table copy.
        if (!video || !video->driver_segment || ega_driver.size() != 4366
            || to_hex(sha256(ega_driver))
                != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
            return out;
        const auto cs = sequence.game_segment;
        for (const auto& [start, count] : {std::pair{0xd515U, 0x5bU}, {0x0124U, 13U}})
            for (unsigned i = 0; i < count; ++i)
                if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                    != game[start - 0x100U + i]) return out;
        const auto lo = memory.read_dos_owned_byte(0, 0x246);
        const auto hi = memory.read_dos_owned_byte(0, 0x247);
        if (memory.read_dos_owned_byte(0, 0x244) != 0 || memory.read_dos_owned_byte(0, 0x245) != 0
            || !lo || !hi || static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U))
                != video->driver_segment) return out;
    } else if (returned.value_changed) {
        out.error = "Research panel changed GX requires the owned AX=2 video table path";
        const bool mcga = ega_driver.size() == 4366 && to_hex(sha256(ega_driver))
            == "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228";
        out.error = "Research panel indexed return lacks the owned video or driver";
        if (returned.ax != 2 || !video || !video->driver_segment
            || (!mcga && (ega_driver.size() != 4632 || to_hex(sha256(ega_driver))
                != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"))) return out;
        const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
            return memory.read_dos_owned_byte(segment, offset);
        };
        const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
            const auto lo = read(segment, offset), hi = read(segment, static_cast<std::uint16_t>(offset + 1U));
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        const auto cs = sequence.game_segment;
        out.error = "Research panel indexed return code is not owned";
        for (const auto& [start, count] : {std::pair{0xd535U, 0x3bU}, {0xd4ffU, 6U}, {0x0124U, 13U}})
            for (unsigned i = 0; i < count; ++i)
                if (read(cs, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
        out.error = "Research panel indexed return state is not owned";
        if (word(cs, 0x4109) != 2 || word(cs, 0x55ac) != 2 || word(cs, 0xd513) != cs
            || word(0, 0x244) != 0 || word(0, 0x246) != video->driver_segment
            || (mcga ? word(video->driver_segment, 0x66) != 0xb67
                : word(video->driver_segment, 0x60) != 0x234 || read(video->driver_segment, 0x234) != 0xc3))
            return out;
        out.error = "Research panel indexed return geometry is not owned";
        const auto a = word(cs, 0xd4ff), b = word(cs, 0xd501), c = word(cs, 0xd503);
        if (a != 2 || b != 240 || c != 1) return out;
        table_writes = {{0xd4f1, cs}, {0xd4ef, static_cast<std::uint16_t>(*b * 3U + 0x14eU)},
            {0xd4f3, *a}, {0xd4f5, *b}, {0xd4f7, *c}};
    }
    const auto panel = millennium_dos_research_panel_gx_request(sequence, memory);
    auto finished = finish_millennium_dos_research_panel_gx(game, memory, panel, returned, video);
    if (!finished.accepted) { out.error = finished.error; return out; }
    out.checkpoint = sequence;
    if (sequence.next_instruction == 0x813d) {
        const auto call = advance_millennium_dos_research_panel_body(game, memory, sequence.game_segment,
            0x5b1f, 0x813d, sequence.ax);
        if (!call.accepted) return {};
        out.checkpoint.next_instruction = call.return_instruction;
        out.checkpoint.next_target = call.target;
        out.checkpoint.ax = call.argument;
        out.effects = call.effects;
    } else {
        MillenniumDosResearchPanelCall previous;
        previous.accepted = true; previous.target = 0x5b1f; previous.argument = 0x6e;
        previous.return_instruction = 0x7fb6;
        const auto call = advance_millennium_dos_research_panel(game, memory, sequence.game_segment,
            previous, 0x5b1f, 0x7fb6);
        if (!call.accepted) return {};
        out.checkpoint.next_instruction = call.return_instruction;
        out.checkpoint.next_target = call.target;
        out.checkpoint.ax = call.argument;
        out.effects = call.effects;
    }
    out.checkpoint.remaining = 0;
    if (!table_writes.empty()) {
        for (const auto& [offset, value] : table_writes)
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
        out.effects.id = "millennium-research-panel-index-table-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision());
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

// $7fc7 loads $0106. $d0c9 stores it before checking the sound enable byte.
// The enabled branch remains at the retrace boundary until the video and
// SIBM services complete.
[[nodiscard]] inline MillenniumDosResearchPanelTransition
prepare_millennium_dos_research_panel_sound(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& initial, const MillenniumDosResearchPanelCheckpoint& panel) {
    MillenniumDosResearchPanelTransition out;
    out.error = "Research panel sound requires the owned $7fca call";
    const auto& q = panel.request;
    if (!millennium_dos_research_panel_receipt_matches(panel, q, initial)
        || initial.revision() != q.memory_revision || q.target != 0xd0c9 || q.argument != 0x106
        || q.return_instruction != 0x7fcd || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return initial.read_dos_owned_byte(panel.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x7fc7U, 6U}, {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto enabled = byte(0x0121);
    if (!enabled || byte(0x07d8) != 0 || !byte(0xd0c7) || !byte(0xd0c8)) return out;
    auto memory = initial;
    NativeRuntimeEffectBatch effects{"research-panel-sound-" + std::to_string(initial.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, panel.game_segment, 0xd0c7},
          MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x106}}};
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    if (!*enabled) return advance_millennium_dos_research_panel_sequence(game, memory, panel, q);
    // The enabled call is deliberately not acknowledged to the panel.
    // The host must service retrace and SIBM before advancing its request.
    out.accepted = true;
    out.error.clear();
    out.memory = std::move(memory);
    out.checkpoint = panel;
    return out;
}

} // namespace eon

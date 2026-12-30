#pragma once

#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_record_render_eon.hpp"
#include "engine/millennium_dos_research_panel_coordinator.hpp"

namespace eon {

// $8103 saves DX from $7bfa; $8107 restores it into AX. The
// nonzero $5a9c branch uses a four-byte selector table, then enters
// $5b04. Keep this plan separate from an actual GX service receipt.
struct MillenniumDosResearchStatusSprite {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxIndexSetupCheckpoint index;
    std::uint16_t selector = 0, table_offset = 0, return_instruction = 0;
};

[[nodiscard]] inline MillenniumDosResearchStatusSprite plan_millennium_dos_research_status_sprite(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchPanelCheckpoint& panel) {
    MillenniumDosResearchStatusSprite out;
    out.error = "Research status sprite requires the owned nonzero selector";
    const auto& q = panel.request;
    if (!millennium_dos_research_panel_receipt_matches(panel, q, memory)
        || memory.revision() != q.memory_revision || panel.phase != MillenniumDosResearchPanelPhase::body
        || q.target != 0x5a9c || q.return_instruction != 0x810b
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(panel.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto lo = byte(0x7bfa), hi = byte(0x7bfb);
    if (!lo || !hi || *hi || !*lo || *lo > 13 || q.argument != *lo) return out;
    const auto pl = byte(0x1302), ph = byte(0x1303);
    if (!pl || !ph) return out;
    const unsigned project = *pl | (static_cast<unsigned>(*ph) << 8U);
    if (!project || (project - 1U) % 0x1cU || (project - 1U) / 0x1cU >= 23) return out;
    const auto position_lo = byte(0x281fU + project), position_hi = byte(0x2820U + project);
    if (!position_lo || !position_hi
        || static_cast<std::uint16_t>((*position_lo | (static_cast<unsigned>(*position_hi) << 8U)) + 1U)
            != *lo) return out;
    const unsigned table = 0x5916U + 4U * (*lo - 1U);
    for (const auto& [start, count] : {std::pair{0x80c1U, 0x2aU}, {0x5a9cU, 0x21U},
             {table, 4U}, {0x5b04U, 0x0bU}, {0x44a6U, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0x55ae) != 0 || byte(0x105c) != 180 || byte(0x105d) != 0) return out;
    out.selector = *lo;
    out.table_offset = static_cast<std::uint16_t>(table);
    out.return_instruction = 0x810b;
    out.index.generation = panel.generation;
    out.index.game_segment = panel.game_segment;
    out.index.index = static_cast<std::uint16_t>(*lo + 0x7cU);
    out.index.count = 180;
    out.index.scaled_offset = out.index.index * 6U;
    out.index.next_call = 0x5b05;
    out.index.research_status = true;
    out.accepted = true; out.error.clear(); return out;
}

// The display conversion and final video return remain separate services.
// $5b08 restores SI and jumps to $5b4e, bypassing the mode update.
[[nodiscard]] inline bool admit_millennium_dos_research_status_sprite_render(
    const MillenniumDosResearchStatusSprite& plan,
    const MillenniumDosPostGxRecordRenderCheckpoint& render) {
    return plan.accepted && plan.return_instruction == 0x810b && plan.selector
        && plan.selector <= 13 && plan.table_offset == 0x5916U + 4U * (plan.selector - 1U)
        && plan.index.index == plan.selector + 0x7cU && plan.index.count == 180
        && plan.index.scaled_offset == plan.index.index * 6U && plan.index.next_call == 0x5b05
        && plan.index.next_target == 0x44a6 && plan.index.eon_owned && !plan.index.original_execution_observed
        && render.generation == plan.index.generation && render.game_segment == plan.index.game_segment
        && render.index == plan.index.index && render.next_address == 0x5b08
        && render.eon_owned && !render.original_execution_observed && render.width && render.height;
}

} // namespace eon

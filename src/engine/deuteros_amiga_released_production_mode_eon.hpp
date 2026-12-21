#pragma once

#include "engine/deuteros_amiga_production_status_progress_graphics_eon.hpp"
#include "engine/deuteros_amiga_production_order_status_eon.hpp"
#include "engine/deuteros_amiga_turn_mode_dispatch_eon.hpp"

namespace eon {

// $23e3e calls the Production status renderer directly in mode 4.
// The retained third-view receipt anchors the display, and the dispatch
// independently establishes the current call. No order is inferred here.
[[nodiscard]] inline DeuterosAmigaProductionOrderStatusEon
advance_deuteros_amiga_released_production_mode(
    const DeuterosTurnModeDispatchEon& dispatch,
    const DeuterosAmigaProductionThirdViewEon& view,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionOrderStatusEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!dispatch.accepted || dispatch.original_execution_observed || dispatch.mode != 4
        || dispatch.target != 0x24ca2 || dispatch.stop_before_address != 0x23e3e
        || read(memory, 0x22d34, 2) != 4 || read(memory, 0x24e61, 1) != 0)
        return fail("Production turn lacks its owned mode or takes the pending-panel branch");
    auto next = memory;
    const NativeRuntimeEffectScope scope("deuteros-production-turn-status-"
        + std::to_string(view.generation) + "-" + std::to_string(memory.revision()));
    out.prefix = advance_deuteros_amiga_production_status_prefix(view, graphics, next);
    if (!out.prefix.accepted || out.prefix.boundary != DeuterosAmigaProductionStatusBoundaryEon::first_color)
        return fail(out.prefix.error.empty() ? "Production turn takes another status branch" : out.prefix.error);
    out.render = advance_deuteros_amiga_production_status_render(view, out.prefix, graphics, next);
    if (!out.render.accepted) return fail(out.render.error);
    out.returned = advance_deuteros_amiga_production_status_return(view, out.prefix, out.render, graphics, next);
    if (!out.returned.accepted) return fail(out.returned.error);
    out.field = advance_deuteros_amiga_production_status_field(out.prefix, out.returned, graphics, next);
    if (!out.field.accepted || (out.field.table_index != 0x79 && out.field.table_index != 0x100))
        return fail(out.field.error.empty() ? "Production turn first field differs" : out.field.error);
    if (out.field.table_index == 0x100) {
        out.text = advance_deuteros_amiga_production_status_initial_empty_text(out.field, out.returned, graphics, next);
        if (!out.text.accepted) return fail(out.text.error);
        out.graphics = advance_deuteros_amiga_production_status_graphics(out.text, graphics, next);
        if (!out.graphics.accepted) return fail(out.graphics.error);
        out.layout = advance_deuteros_amiga_production_status_layout(out.text, out.graphics, next);
        if (!out.layout.accepted) return fail(out.layout.error);
        out.layout_graphics = advance_deuteros_amiga_production_status_layout_graphics(out.layout, graphics, next);
        if (!out.layout_graphics.accepted) return fail(out.layout_graphics.error);
        out.layout_return = advance_deuteros_amiga_production_status_layout_return(out.layout_graphics, graphics, next);
        if (!out.layout_return.accepted) return fail(out.layout_return.error);
        if (out.layout_return.branch != DeuterosAmigaProductionStatusLayoutBranchEon::indexed)
            return fail("Production turn empty project lacks its indexed team");
        out.named = project_production_named_team(out.layout_return, graphics, next);
        if (!out.named.accepted) return fail(out.named.error);
        memory = std::move(next);
        out.accepted = true;
        return out;
    }
    out.control = advance_deuteros_amiga_production_status_control(out.field, graphics, next);
    if (!out.control.accepted) return fail(out.control.error);
    out.glyph = advance_deuteros_amiga_production_status_glyph(out.control, graphics, next);
    if (!out.glyph.accepted) return fail(out.glyph.error);
    out.spacing = advance_deuteros_amiga_production_status_spacing(out.glyph, graphics, next);
    if (!out.spacing.accepted) return fail(out.spacing.error);
    out.position = advance_deuteros_amiga_production_status_position_return(out.spacing, graphics, next);
    if (!out.position.accepted) return fail(out.position.error);
    out.next = advance_deuteros_amiga_production_status_next_field(out.position, graphics, next);
    if (!out.next.accepted) return fail(out.next.error);
    out.text = advance_deuteros_amiga_production_status_known_text(out.next, out.position, graphics, next);
    if (!out.text.accepted) return fail(out.text.error);
    out.graphics = advance_deuteros_amiga_production_status_progress_graphics(out.text, graphics, next);
    if (!out.graphics.accepted) return fail(out.graphics.error);
    out.layout = advance_deuteros_amiga_production_status_progress_layout(out.text, out.graphics, next);
    if (!out.layout.accepted) return fail(out.layout.error);
    out.layout_graphics = out.layout.stop_before_address == 0x24d76
        ? advance_deuteros_amiga_production_indexed_layout_graphics(out.layout, graphics, next)
        : advance_deuteros_amiga_production_status_progress_layout_graphics(out.layout, graphics, next);
    if (!out.layout_graphics.accepted) return fail(out.layout_graphics.error);
    out.layout_return = out.layout.stop_before_address == 0x24d76
        ? advance_deuteros_amiga_production_indexed_layout_return(out.layout_graphics, graphics, next)
        : advance_deuteros_amiga_production_status_layout_return(out.layout_graphics, graphics, next);
    if (!out.layout_return.accepted) return fail(out.layout_return.error);
    out.named = project_production_named_team(out.layout_return, graphics, next);
    if (!out.named.accepted) return fail(out.named.error);
    memory = std::move(next);
    out.accepted = true;
    return out;
}

} // namespace eon

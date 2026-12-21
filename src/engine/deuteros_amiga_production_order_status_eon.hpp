#pragma once

#include "engine/deuteros_amiga_production_order_eon.hpp"
#include "engine/deuteros_amiga_production_status_known_text_eon.hpp"
#include "engine/deuteros_amiga_production_status_progress_layout_eon.hpp"
#include "engine/deuteros_amiga_production_status_progress_layout_graphics_eon.hpp"
#include "engine/deuteros_amiga_production_indexed_layout_graphics_eon.hpp"
#include "engine/deuteros_amiga_production_indexed_layout_return_eon.hpp"
#include "engine/deuteros_amiga_production_named_team_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionOrderStatusEon {
    bool accepted = false;
    std::string error;
    DeuterosAmigaProductionStatusPrefixEon prefix;
    DeuterosAmigaProductionStatusRenderEon render;
    DeuterosAmigaProductionStatusReturnEon returned;
    DeuterosAmigaProductionStatusFieldEon field;
    DeuterosAmigaProductionStatusControlEon control;
    DeuterosAmigaProductionStatusGlyphEon glyph;
    DeuterosAmigaProductionStatusSpacingEon spacing;
    DeuterosAmigaProductionStatusPositionReturnEon position;
    DeuterosAmigaProductionStatusNextFieldEon next;
    DeuterosAmigaProductionStatusKnownTextEon text;
    DeuterosAmigaProductionStatusGraphicsEon graphics;
    DeuterosAmigaProductionStatusLayoutEon layout;
    DeuterosAmigaProductionStatusLayoutGraphicsEon layout_graphics;
    DeuterosAmigaProductionStatusLayoutReturnEon layout_return;
    ProductionNamedTeamProjection named;
};

// Resume $24ca2 after a successful $24e62 order. The previous third view
// remains the display anchor. The order supplies the new event identity.
[[nodiscard]] inline DeuterosAmigaProductionOrderStatusEon
advance_deuteros_amiga_production_order_status(const DeuterosAmigaProductionOrderReceiptEon& order,
    const DeuterosAmigaProductionThirdViewEon& view,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaProductionOrderStatusEon out;
    auto next = memory;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const NativeRuntimeEffectScope scope("deuteros-production-order-status-"
        + std::to_string(order.generation) + "-" + std::to_string(order.host_event_count));
    out.prefix = advance_deuteros_amiga_production_status_prefix(view, graphics, next, &order);
    if (!out.prefix.accepted || out.prefix.boundary != DeuterosAmigaProductionStatusBoundaryEon::first_color)
        return fail(out.prefix.error.empty() ? "Production order status takes another branch" : out.prefix.error);
    out.render = advance_deuteros_amiga_production_status_render(view, out.prefix, graphics, next, &order);
    if (!out.render.accepted) return fail(out.render.error);
    out.returned = advance_deuteros_amiga_production_status_return(view, out.prefix, out.render, graphics, next, &order);
    if (!out.returned.accepted) return fail(out.returned.error);
    out.field = advance_deuteros_amiga_production_status_field(out.prefix, out.returned, graphics, next);
    if (!out.field.accepted || out.field.table_index != 0x79) return fail(out.field.error.empty()
        ? "Production order status field differs" : out.field.error);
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

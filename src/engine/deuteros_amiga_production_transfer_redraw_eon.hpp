#pragma once

#include "engine/deuteros_amiga_production_click_eon.hpp"
#include "engine/deuteros_amiga_production_third_view_eon.hpp"
#include "engine/deuteros_amiga_production_status_known_text_eon.hpp"
#include "engine/deuteros_amiga_production_status_graphics_eon.hpp"
#include "engine/deuteros_amiga_production_status_progress_graphics_eon.hpp"
#include "engine/deuteros_amiga_production_status_layout_eon.hpp"
#include "engine/deuteros_amiga_production_status_progress_layout_eon.hpp"
#include "engine/deuteros_amiga_production_status_layout_graphics_eon.hpp"
#include "engine/deuteros_amiga_production_status_progress_layout_graphics_eon.hpp"
#include "engine/deuteros_amiga_production_status_layout_return_eon.hpp"
#include "engine/deuteros_amiga_production_status_empty_render_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionTransferRedrawEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    DeuterosAmigaProductionPaletteEonResult palette;
    DeuterosAmigaProductionFirstViewEon first;
    DeuterosAmigaProductionSecondViewEon second;
    DeuterosAmigaProductionThirdViewEon third;
    DeuterosAmigaProductionStatusKnownTextEon known;
    DeuterosAmigaProductionStatusLayoutGraphicsEon layout_graphics;
    DeuterosAmigaProductionStatusLayoutReturnEon layout;
};

// $250c4 tail-jumps to $24c60. Its $24e14 RTS returns directly to
// $22390, bypassing the separate $25134 entry initialization.
[[nodiscard]] inline DeuterosAmigaProductionTransferRedrawEon
advance_deuteros_amiga_production_transfer_redraw(const DeuterosAmigaProductionDeselectEon& call,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionTransferRedrawEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!matches(memory, 0x24e14, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x2238e, 2, "6394179f6a118c5882b3d75c31a9fe011a2e8fd637e95802e25d3d782704e068"))
        return fail("Production transfer redraw return differs");
    auto next = memory;
    const auto& g = graphics;
    out.palette = advance_deuteros_amiga_production_palette(call, g, next);
    if (!out.palette.accepted) return fail(out.palette.error);
    out.first = advance_deuteros_amiga_production_first_view(out.palette, g, next);
    if (!out.first.accepted) return fail(out.first.error);
    out.second = advance_deuteros_amiga_production_second_view(out.first, g, next);
    if (!out.second.accepted) return fail(out.second.error);
    out.third = advance_deuteros_amiga_production_third_view(out.second, g, next);
    if (!out.third.accepted) return fail(out.third.error);
    const auto status = advance_deuteros_amiga_production_status_prefix(out.third, g, next);
    if (!status.accepted || status.boundary != DeuterosAmigaProductionStatusBoundaryEon::first_color)
        return fail(status.error.empty() ? "Production redraw status branch is unverified" : status.error);
    const auto render = advance_deuteros_amiga_production_status_render(out.third, status, g, next);
    if (!render.accepted) return fail(render.error);
    const auto returned = advance_deuteros_amiga_production_status_return(out.third, status, render, g, next);
    if (!returned.accepted) return fail(returned.error);
    const auto field = advance_deuteros_amiga_production_status_field(status, returned, g, next);
    if (!field.accepted || field.table_index != 0x100)
        return fail(field.error.empty() ? "Production redraw first field is unverified" : field.error);
    out.known = advance_deuteros_amiga_production_status_initial_empty_text(field, returned, g, next);
    if (!out.known.accepted) return fail(out.known.error);
    if (out.known.d0 != 0) return fail("Production redraw status is not empty");
    const auto drawn = advance_deuteros_amiga_production_status_graphics(out.known, g, next);
    if (!drawn.accepted) return fail(drawn.error);
    const auto layout = advance_deuteros_amiga_production_status_layout(out.known, drawn, next);
    if (!layout.accepted) return fail(layout.error);
    out.layout_graphics = advance_deuteros_amiga_production_status_layout_graphics(layout, g, next);
    if (!out.layout_graphics.accepted) return fail(out.layout_graphics.error);
    out.layout = advance_deuteros_amiga_production_status_layout_return(out.layout_graphics, g, next);
    if (!out.layout.accepted || out.layout.branch != DeuterosAmigaProductionStatusLayoutBranchEon::empty)
        return fail(out.layout.error.empty() ? "Production redraw status is not empty" : out.layout.error);
    const auto stream = advance_deuteros_amiga_production_status_empty_stream(out.layout, next);
    if (!stream.accepted) return fail(stream.error);
    const auto empty = advance_deuteros_amiga_production_status_empty_render(stream, out.layout, g, next);
    if (!empty.accepted) return fail(empty.error);
    out.generation = call.generation;
    out.selection_sequence = call.selection_sequence;
    out.host_event_count = call.host_event_count;
    out.stop_before_address = 0x22390;
    out.accepted = true;
    memory = std::move(next);
    return out;
}

} // namespace eon

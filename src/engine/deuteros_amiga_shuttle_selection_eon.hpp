#pragma once
#include "engine/deuteros_amiga_shuttle_panel_return_eon.hpp"
#include "engine/deuteros_amiga_shuttle_draw_prefix_eon.hpp"
#include "engine/deuteros_amiga_shuttle_glyph_draw_eon.hpp"
#include "engine/deuteros_amiga_shuttle_record_return_eon.hpp"
#include "engine/deuteros_amiga_shuttle_record_address_eon.hpp"
#include "engine/deuteros_amiga_shuttle_display_dispatch_eon.hpp"
#include "engine/deuteros_amiga_shuttle_display_stream_eon.hpp"
#include "engine/deuteros_amiga_shuttle_planet_text_eon.hpp"
#include "engine/deuteros_amiga_shuttle_panel_copy_eon.hpp"

#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_shuttle_panel_graphics_eon.hpp"
#include "engine/deuteros_amiga_shuttle_callback_eon.hpp"
#include "engine/deuteros_amiga_shuttle_status_eon.hpp"
#include "engine/deuteros_amiga_shuttle_indexed_eon.hpp"
#include "engine/deuteros_amiga_shuttle_ground_eon.hpp"
#include "engine/deuteros_amiga_shuttle_fuel_eon.hpp"
#include "engine/deuteros_amiga_shuttle_fuel_value_eon.hpp"
#include "engine/deuteros_amiga_shuttle_engine_status_eon.hpp"
#include "engine/deuteros_amiga_shuttle_cargo_eon.hpp"
#include "engine/deuteros_amiga_shuttle_eta_eon.hpp"
#include "engine/deuteros_amiga_shuttle_duration_eon.hpp"
#include "engine/deuteros_amiga_shuttle_caller_return_eon.hpp"
#include "engine/deuteros_amiga_shuttle_crew_value_eon.hpp"
#include "engine/deuteros_amiga_shuttle_name_eon.hpp"

namespace eon {

struct DeuterosAmigaShuttleSelectionEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t record_address = 0, stop_before_address = 0;
    std::optional<DeuterosShuttlePlanetTextEon> planet_text;
    std::optional<DeuterosShuttlePlanetTextEon> name_text;
    std::optional<DeuterosShuttleFuelEon> fuel_text;
};

// $30118 selects the shuttle indexed by $19d34+5. For a new shuttle,
// $2ffea/$30b08 select descriptor $40 and $3fbf8 queues its first two
// panel rows. The next drawing call remains a separate boundary.
[[nodiscard]] inline DeuterosAmigaShuttleSelectionEon advance_deuteros_amiga_shuttle_selection(
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaShuttleSelectionEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!button.eon_applied || button.original_execution_observed || !button.generation
        || !button.host_event_count || button.stop_before_address != 0x22354 || !(button.input_word & 1U)
        || !selection.sequence || selection.selector_identity != 0x13 || selection.selector_index != 0x0d
        || selection.dispatch_target != 0x30118 || selection.mouse_x != button.pointer_x
        || selection.mouse_y != button.pointer_y || dispatch.sequence != selection.sequence
        || dispatch.selector_identity != 0x13 || dispatch.selector_index != 0x0d
        || dispatch.action_target != 0x30118 || dispatch.stop_before_address != 0x2238e
        || read(memory, 0x22292, 4) != 0x13 || read(memory, 0x2229e, 2) != 0x0d
        || read(memory, 0x212e4, 4) != 0x30118
        || read(memory, 0x1301e, 2) != 0x0bd1 || read(memory, 0x1305e, 2) != 0x001f
        || !matches(memory, 0x30118, 0x2c, "2831d52da814d2c11279227fada1c95c6eb01ea62f8e0c91f7b9b52f88dd9efa")
        || !matches(memory, 0x30060, 0x16, "09aa4e7589d285fcb661ee0e7711048935454055bc8f60e21c00d7d2a715f965"))
        return fail("Deuteros shuttle selection lacks its owned input, record or source");
    const auto selected = deuteros_shuttle_record_address_eon(memory);
    if (!selected) return fail("Deuteros shuttle index is unowned or out of range");
    const auto address = selected->address;
    if (read(memory, address, 2) != 0 || read(memory, address + 3U, 1) != 1)
        return fail("Deuteros shuttle selection is not the owned new shuttle");
    if (read(memory, 0x3f752, 1) != 0
        || !matches(memory, 0x30144, 0x1a, "e6703b812cdc7e82bc84b3d78585d787b91cc231c6a4ba98cb59eb78f191ce24")
        || !matches(memory, 0x2ffea, 0x18, "bfb3278eeba53b8584018b801e99e4107c9967d23c5ebeb728f329c91d1d2d2d")
        || !matches(memory, 0x30b08, 0x26, "8276a9725bd6922ad3f9dff079b4c1ea5823ad0ade6104ce0ccfc54cb940a9c7")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3fb7a, 14, "ef3b71d0b75c4e0bc6c22483ad3d494e3c00167f728fcf7fb5e3e69c05c18251"))
        return fail("Deuteros shuttle panel descriptor lacks its owned source");
    const auto row = memory.read_linear_range(0x3fb7a, 14);
    const auto flags = read(memory, 0x3f7be, 2);
    if (!row || ((*row)[0] & 0x80U) || !flags
        || !memory.read_linear_range(0x3f7c2, 28)
        || !memory.read_linear_range(0x3f77e, 2))
        return fail("Deuteros shuttle panel destination is unowned");
    auto next = memory;
    const auto applied = next.apply({"deuteros-shuttle-selection-" + std::to_string(button.generation)
        + "-" + std::to_string(button.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d30}, W::longword,
            NativeRuntimeByteOrder::big_endian, address},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be86}, W::byte,
            NativeRuntimeByteOrder::big_endian, 2}}});
    if (!applied.accepted) return fail(applied.error);
    NativeRuntimeEffectBatch panel{"deuteros-shuttle-panel-" + std::to_string(button.generation)
        + "-" + std::to_string(button.host_event_count), true, {}};
    const auto add = [&panel](std::uint32_t at, W width, std::uint32_t value) {
        panel.effects.push_back({panel.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f77e, W::word, 2);
    add(0x3f7be, W::word, *flags | 3U);
    for (const auto destination : {0x3f7c2U, 0x3f7d0U})
        for (unsigned i = 0; i < row->size(); ++i) add(destination + i, W::byte, (*row)[i]);
    const auto queued = next.apply(panel);
    if (!queued.accepted) return fail(queued.error);
    if (read(next, address + 5U, 1) != 0x17)
        return fail("Deuteros shuttle panel flags differ");
    std::string graphics_error;
    if (!draw_deuteros_amiga_shuttle_panel_graphics(button.generation, button.host_event_count,
            static_cast<std::uint8_t>(read(next, address + 5U, 1).value()), next, graphics_error))
        return fail(graphics_error);
    const auto panel_return = deuteros_amiga_shuttle_panel_owned_return(next, address);
    if (!panel_return) return fail("Deuteros shuttle panel return is detached");
    auto stop = panel_return->next_address;
    if (stop == 0x3021a) {
        const auto draw_prefix = deuteros_shuttle_draw_prefix_eon(next, address);
        if (!draw_prefix) return fail("Deuteros shuttle draw prefix is not owned");
        stop = draw_prefix->next;
        if (draw_prefix->draw) {
            const auto x = read(next, 0x20a74, 2);
            const auto y = read(next, 0x20a76, 2);
            if (!x || !y || !draw_prefix->d0_word
                || !draw_deuteros_shuttle_glyph_eon(next, *draw_prefix->d0_word, *x, *y,
                    "deuteros-shuttle-glyph-" + std::to_string(button.generation)
                        + "-" + std::to_string(button.host_event_count)))
                return fail("Deuteros shuttle glyph draw is not owned");
        }
        if (!finish_deuteros_shuttle_record_eon(next, address,
                "deuteros-shuttle-record-return-" + std::to_string(button.generation)
                    + "-" + std::to_string(button.host_event_count)))
            return fail("Deuteros shuttle record return is not owned");
        stop = 0x30274;
        const auto dispatch = advance_deuteros_shuttle_display_dispatch_eon(next,
            "deuteros-shuttle-display-dispatch-" + std::to_string(button.generation)
                + "-" + std::to_string(button.host_event_count));
        if (!dispatch.accepted) return fail("Deuteros shuttle display dispatch is not owned");
        stop = dispatch.next;
        if (dispatch.changed) {
            const auto stream_stop = advance_shuttle_display_stream_eon(dispatch,
                read(next, 0x1f168, 4).value_or(0), next,
                "deuteros-shuttle-display-stream-" + std::to_string(button.generation)
                    + "-" + std::to_string(button.host_event_count));
            if (!stream_stop) return fail("Deuteros shuttle display stream is not owned");
            stop = *stream_stop;
            const auto planet = advance_shuttle_planet_text_eon(dispatch,
                read(next, 0x1f168, 4).value_or(0), next,
                "deuteros-shuttle-planet-text-" + std::to_string(button.generation)
                    + "-" + std::to_string(button.host_event_count));
            if (planet) {
                if (!finish_shuttle_panel_copy_eon(*planet, read(next, 0x1f168, 4).value_or(0), next,
                        "deuteros-shuttle-panel-copy-" + std::to_string(button.generation)
                            + "-" + std::to_string(button.host_event_count)))
                    return fail("Deuteros shuttle panel copy is not owned");
                if (!advance_deuteros_shuttle_callback_eon(next, address,
                        "deuteros-shuttle-callback-" + std::to_string(button.generation)
                            + "-" + std::to_string(button.host_event_count)))
                    return fail("Deuteros shuttle callback is not owned");
                if (!advance_deuteros_shuttle_status_eon(next, address,
                        "deuteros-shuttle-status-" + std::to_string(button.generation)
                            + "-" + std::to_string(button.host_event_count)))
                    return fail("Deuteros shuttle status is not owned");
                if (!advance_deuteros_shuttle_indexed_eon(next, address,
                        "deuteros-shuttle-indexed-" + std::to_string(button.generation)
                            + "-" + std::to_string(button.host_event_count)))
                    return fail("Deuteros shuttle indexed text is not owned");
                if (!advance_deuteros_shuttle_ground_eon(next, address,
                        "deuteros-shuttle-ground-" + std::to_string(button.generation)
                            + "-" + std::to_string(button.host_event_count)))
                    return fail("Deuteros shuttle ground label is not owned");
                out.name_text = advance_deuteros_shuttle_name_eon(next, address,
                    "deuteros-shuttle-name-" + std::to_string(button.generation)
                        + "-" + std::to_string(button.host_event_count));
                if (!out.name_text) return fail("Deuteros shuttle name is not owned");
                stop = out.name_text->stop_before;
                // Continue only for a recognized selected language.
                if (const auto language = read(next, 0x1c5da, 2);
                    language && deuteros_shuttle_fuel_admitted_language(*language)) {
                    out.fuel_text = advance_deuteros_shuttle_fuel_eon(next, address, *out.name_text,
                        "deuteros-shuttle-fuel-" + std::to_string(button.generation)
                            + "-" + std::to_string(button.host_event_count));
                    if (!out.fuel_text) return fail("Deuteros shuttle fuel is not owned");
                    stop = out.fuel_text->stop_before;
                    if (stop == 0x306ac) {
                        const auto value = advance_deuteros_shuttle_fuel_value_eon(next, address,
                            *out.fuel_text, "deuteros-shuttle-fuel-value-" + std::to_string(button.generation)
                                + "-" + std::to_string(button.host_event_count));
                        if (!value) return fail("Deuteros shuttle fuel value is not owned");
                        stop = value->stop_before;
                        out.fuel_text->stop_before = stop;
                        if (!advance_deuteros_shuttle_crew_value_eon(next, address, *out.fuel_text,
                                "deuteros-shuttle-crew-" + std::to_string(button.generation)
                                    + "-" + std::to_string(button.host_event_count)))
                            return fail("Deuteros shuttle crew is not owned");
                        const auto lang = read(next, 0x1c5da, 2).value();
                        const bool french = lang == 0xd0c, german = lang == 0xd22;
                        out.fuel_text->crew_position = read(next, 0x1f168, 4).value() + 16U * 160U + 2U;
                        out.fuel_text->crew_value_position = out.fuel_text->crew_position + (french ? 10U : 6U);
                        out.fuel_text->crew_key = french ? "deuteros.amiga.shuttle-view.crew-french"
                            : german ? "deuteros.amiga.shuttle-view.crew-german" : "deuteros.amiga.shuttle-view.crew";
                        out.fuel_text->crew_source_offset = french ? 0x14403U : german ? 0x16cd6U : 0x78398U;
                        out.fuel_text->crew_source_size = french ? 10U : 6U;
                        out.fuel_text->stop_before = stop = 0x306ee;
                        if (!advance_deuteros_shuttle_engine_status_eon(next, address, *out.fuel_text,
                                "deuteros-shuttle-engine-status-" + std::to_string(button.generation)
                                    + "-" + std::to_string(button.host_event_count)))
                            return fail("Deuteros shuttle engine status is not owned");
                        out.fuel_text->status_position = read(next, 0x1f168, 4).value() + 21U * 160U + 2U;
                        out.fuel_text->status_key = french ? "deuteros.amiga.shuttle-view.not-installed-french"
                            : german ? "deuteros.amiga.shuttle-view.not-installed-german"
                                     : "deuteros.amiga.shuttle-view.not-installed";
                        out.fuel_text->status_source_offset = french ? 0x144bcU : german ? 0x16d86U : 0x78441U;
                        out.fuel_text->status_source_size = french ? 12U : german ? 14U : 13U;
                        out.fuel_text->status_label_position = read(next, 0x1f168, 4).value() + 19U * 160U + 2U;
                        out.fuel_text->status_label_key = french ? "deuteros.amiga.shuttle-view.engine-is-french"
                            : german ? "deuteros.amiga.shuttle-view.engine-is-german"
                                     : "deuteros.amiga.shuttle-view.engine-is";
                        out.fuel_text->status_label_source_offset = french ? 0x14413U : german ? 0x16ce2U : 0x783a4U;
                        out.fuel_text->status_label_source_size = french ? 12U : german ? 11U : 10U;
                        out.fuel_text->stop_before = stop = 0x30720;
                        if (!advance_deuteros_shuttle_cargo_eon(next, address, *out.fuel_text,
                                "deuteros-shuttle-cargo-" + std::to_string(button.generation)
                                    + "-" + std::to_string(button.host_event_count)))
                            return fail("Deuteros shuttle cargo is not owned");
                        const auto display = read(next, 0x1f168, 4).value();
                        out.fuel_text->cargo_position = display + 0x150U;
                        out.fuel_text->free_position = display + 0x290U;
                        out.fuel_text->cargo_key = french ? "deuteros.amiga.shuttle-view.cargo-french"
                            : german ? "deuteros.amiga.shuttle-view.cargo-german" : "deuteros.amiga.shuttle-view.cargo";
                        out.fuel_text->cargo_source_offset = french ? 0x1443fU : german ? 0x16d03U : 0x783caU;
                        out.fuel_text->cargo_source_size = german ? 7U : 6U;
                        out.fuel_text->free_key = french ? "deuteros.amiga.shuttle-view.free-french"
                            : german ? "deuteros.amiga.shuttle-view.free-german" : "deuteros.amiga.shuttle-view.free";
                        out.fuel_text->free_source_offset = french ? 0x13acfU : german ? 0x1634aU : 0x77b0cU;
                        out.fuel_text->free_source_size = french ? 5U : 4U;
                        out.fuel_text->stop_before = stop = 0x307fa;
                        if (!advance_deuteros_shuttle_eta_eon(next, address, *out.fuel_text,
                                "deuteros-shuttle-eta-" + std::to_string(button.generation)
                                    + "-" + std::to_string(button.host_event_count)))
                            return fail("Deuteros shuttle ETA is not owned");
                        out.fuel_text->eta_position = display + 22U*160U + 16U;
                        out.fuel_text->eta_key = french ? "deuteros.amiga.shuttle-view.eta-french"
                            : german ? "deuteros.amiga.shuttle-view.eta-german" : "deuteros.amiga.shuttle-view.eta";
                        out.fuel_text->eta_source_offset = french ? 0x14803U : german ? 0x170d2U : 0x78779U;
                        out.fuel_text->stop_before = stop = 0x3083a;
                        if (!advance_deuteros_shuttle_duration_eon(next, address, *out.fuel_text,
                                "deuteros-shuttle-duration-" + std::to_string(button.generation)
                                    + "-" + std::to_string(button.host_event_count)))
                            return fail("Deuteros shuttle duration is not owned");
                        out.fuel_text->duration_position = display + 24U*160U + 16U;
                        const auto total = read(next, 0x1378e, 4).value()
                            + read(next, address+8U, 2).value()*100U;
                        const auto high = total/100000U, mid = total/100U%1000U, low = total%100U;
                        out.fuel_text->duration_glyphs = {
                            char('0'+high/1000U),char('0'+high/100U%10U),char('0'+high/10U%10U),char('0'+high%10U),
                            ' ',char('0'+mid/100U),char('0'+mid/10U%10U),char('0'+mid%10U),'.',
                            char('0'+low/10U),char('0'+low%10U)};
                        out.fuel_text->stop_before = stop = 0x30870;
                        const auto caller = advance_deuteros_shuttle_caller_return_eon(next, address, *out.fuel_text);
                        if (!caller) return fail("Deuteros shuttle caller return is not owned");
                        stop = caller->next;
                    }
                }
                out.planet_text = planet;
            }
        }
    }
    memory = std::move(next);
    out.record_address = address;
    out.stop_before_address = stop;
    out.accepted = true;
    return out;
}

} // namespace eon

#pragma once

#include "engine/deuteros_amiga_production_click_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionOrderReceiptEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, ordered_project = 0, ordered_team = 0;
};

// $24f7a..$24fa0 selects the low nibble for an even project and
// branches around $25034 when it is nonzero. Only orbital progress 1–3
// has an admitted graphics path.
[[nodiscard]] constexpr unsigned deuteros_production_saved_progress(unsigned project, unsigned packed) {
    return (project & 1U) ? (packed >> 4U) & 15U : packed & 15U;
}

// $2238e calls $24e62 for the selected Production grid cell. Only
// the first two completed projects and an unassigned department are admitted.
[[nodiscard]] inline DeuterosAmigaProductionDeselectEon
advance_deuteros_amiga_production_order(
    const DeuterosAmigaProductionEntryPrefixEon& entry,
    const DeuterosAmigaProductionNativeHitEon& hit,
    const DeuterosAmigaProductionDeselectHighlightEon& highlight,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionDeselectEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!hit.accepted || hit.index != 35 || hit.identity < 0x53 || hit.identity > 0x56 || hit.action_target != 0x24e62
        || !highlight.accepted || !highlight.eon_rendered || highlight.generation != entry.generation
        || highlight.host_event_count > hit.host_event_count
        || (highlight.source_offset != 0x77b44 && highlight.source_offset != 0x163a2
            && highlight.source_offset != 0x77b5b && highlight.source_offset != 0x163c0
            && highlight.source_offset != 0x77b2f && highlight.source_offset != 0x16378
            && highlight.source_offset != 0x77b36 && highlight.source_offset != 0x16388)
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down
        || event.mouse_button != 1 || event.repeated || !input.accepted
        || input.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || input.checkpoint.generation != entry.generation
        || input.checkpoint.host_event_count <= hit.host_event_count
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x68}
        || event.mouse_x * 2U + 16U != hit.native_x || event.mouse_y + 6U != hit.native_y
        || read(memory, 0x1ffc8, 2) != hit.native_x || read(memory, 0x1ffce, 2) != hit.native_y
        || read(memory, 0x22292, 4) != hit.identity || read(memory, 0x2229e, 2) != hit.index
        || read(memory, 0x222a0, 2) != hit.cell || read(memory, 0x2133c, 4) != 0x24e62
        || read(memory, 0x19d1e, 4) != 0x19dc6 || read(memory, 0x19d16, 4) != 0x19d84
        || read(memory, 0x19dc9, 1) != 0
        || !matches(memory, 0x24e62, 0xa, "64d583a051c71038570400edf7e4b5a5d205d6e7be958bc061c4ef3d92cc2320")
        || !matches(memory, 0x24e6c, 0x64, "cdf2083f72e8d8fa095d097b2a2adf825a56cef136056ab54bfe8afaeaa93d7b")
        || !matches(memory, 0x24ed0, 0x62, "f39676f3f195847ed4de0193bd17b1e2f6e54438691df3e4a2cdc1453fa350a1")
        || !matches(memory, 0x24f32, 0xe4, "2c774012575fb8b4824fec573537ecd294a103bba848985d05ba1b6ab382d682")
        || !matches(memory, 0x25034, 0x3e, "b3b05e592387e97b7d6fb12fa15e977db29860d9c4831be6bc9a07faeeabf364"))
        return fail("Production order lacks its owned grid click or source");
    auto next = memory;
    const auto button = advance_deuteros_amiga_callback_button_prefix_owned(entry.generation, 0x222cc,
        input.checkpoint.host_event_count, next, false, true);
    if (!button.accepted || button.checkpoint.stop_before_address != 0x22354)
        return fail(button.error.empty() ? "Production order takes another button branch" : button.error);
    const auto project = read(next, 0x19e12U + hit.cell * 2U, 2);
    const auto team = read(next, 0x19dc6, 2);
    if (!project || *project < 3 || *project > 6 || hit.identity != 0x50U + *project
        || !team || !*team || *team > 170)
        return fail("Production order lacks its completed project or team");
    const auto record = 0x19e54U + (*project - 1U) * 0x28U;
    const auto identity = read(next, record, 1), restriction = read(next, record + 1U, 1);
    const auto progress = read(next, record + 2U, 1), required = read(next, record + 3U, 1);
    const auto skill = read(next, 0x197c2U + (*team - 1U) * 8U, 1);
    const auto packed = read(next, 0x19dc6U + 0x26U + (*project - 1U) / 2U, 1);
    const auto rate = read(next, record + 0x24U, 2);
    const auto saved = project && packed ? deuteros_production_saved_progress(*project, *packed) : 0U;
    if (identity != project || !restriction || (*restriction && read(next, 0x19d22, 1) != *restriction)
        || !progress || *progress < 100 || !required || *required > 7 || !skill
        || (*skill & 7U) < *required || !packed || (saved && (*project != 6 || saved > 3)) || !rate)
        return fail("Production order requires an owned eligible team");
    NativeRuntimeEffectBatch effects{"deuteros-production-order-" + std::to_string(entry.generation)
        + "-" + std::to_string(input.checkpoint.host_event_count), true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x24e60, W::byte, 0);
    add(0x19d85, W::byte, *project);
    // The resumed $25002 path bypasses the resource check and deduction.
    for (std::uint32_t i = 0; !saved && i < 16; ++i) {
        const auto available = read(next, 0x19d86U + i * 2U, 2);
        const auto cost = read(next, record + 4U + i * 2U, 2);
        if (!available || !cost || *available < *cost)
            return fail("Production order resources are unowned or insufficient");
        add(0x19d86U + i * 2U, W::word, *available - *cost);
    }
    add(0x19dc9, W::byte, *identity); add(0x19dca, W::word, *rate); add(0x19dc8, W::byte, saved ? saved : 1U);
    // The dispatch hides the pointer before drawing the returned status,
    // as in the other $22354 Production action path.
    if (read(next, 0x1ffd8, 1) != 1 || read(next, 0x1c396, 1) != 0)
        return fail("Production order sprite state differs");
    add(0x1ffd9, W::byte, 1); add(0x1ffd8, W::byte, 0);
    add(0x2008e, W::longword, 0x2001e);
    const auto applied = next.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    const auto library = read(next, 0x12fec, 4);
    auto next_graphics = graphics;
    if (!library || !next_graphics.hide_title_sprite_eon(0x1ffda, 0x2001e, *library, next))
        return fail("Production order sprite clear is outside the owned graphics subset");
    out.accepted = out.eon_applied = true;
    out.generation = entry.generation; out.host_event_count = input.checkpoint.host_event_count;
    out.selection_sequence = hit.host_event_count; out.stop_before_address = 0x250cc;
    memory = std::move(next);
    graphics = std::move(next_graphics);
    return out;
}

} // namespace eon

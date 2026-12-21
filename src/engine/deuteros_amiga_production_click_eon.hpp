#pragma once

#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"
#include "engine/deuteros_amiga_production_deselect_highlight_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionDeselectEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0, selection_sequence = 0;
    std::uint32_t queue_address = 0, stop_before_address = 0;
    std::uint32_t transferred_team = 0, bay_slot = 0;
    std::uint16_t returned_index = 0;
};

// Only the live left-button event may enter $222cc. The descriptor copy
// precedes the indirect action at $2238e. Admit the empty-team RTS or
// the first owned team's transfer into a free bay.
[[nodiscard]] inline DeuterosAmigaProductionDeselectEon
advance_deuteros_amiga_production_click(
    const DeuterosAmigaProductionEntryPrefixEon& entry,
    const DeuterosAmigaProductionNativeHitEon& hit,
    const DeuterosAmigaProductionDeselectHighlightEon& highlight,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionDeselectEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!hit.accepted || !highlight.accepted || !highlight.eon_rendered
        || highlight.original_execution_observed || highlight.generation != entry.generation
        || highlight.host_event_count > hit.host_event_count
        || !((highlight.source_offset == 0x780c3 && highlight.cursor_after - highlight.cursor == 16)
            || (highlight.source_offset == 0x169b0 && highlight.cursor_after - highlight.cursor == 24)))
        return fail("Production click lacks its deselect highlight: source=" + std::to_string(highlight.source_offset));
    if (event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down
        || event.mouse_button != 1 || event.repeated || !input.accepted
        || input.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || input.checkpoint.generation != entry.generation
        || input.checkpoint.host_event_count <= hit.host_event_count
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x68}
        || event.mouse_x * 2U + 16U != hit.native_x || event.mouse_y + 6U != hit.native_y)
        return fail("Production click lacks its live left-button event");
    if (read(memory, 0x19d1e, 4) != 0x19dc6
        || !read(memory, 0x19dc6, 2) || *read(memory, 0x19dc6, 2) > 2
        || read(memory, 0x1ffc8, 2) != hit.native_x || read(memory, 0x1ffce, 2) != hit.native_y
        || read(memory, 0x22292, 4) != 173 || read(memory, 0x2229e, 2) != 60
        || !matches(memory, 0x25074, 0x10, "672afb2928d6e1adc22afcba81bcb00002cd9a3f0c7906976e1e6a44b626c2de"))
        return fail("Production click lacks its owned selection: team=" + std::to_string(read(memory, 0x19dc6, 2).value_or(0xffffU)));
    auto next = memory;
    const auto button = advance_deuteros_amiga_callback_button_prefix_owned(entry.generation, 0x222cc,
        input.checkpoint.host_event_count, next, false, true);
    if (!button.accepted || button.checkpoint.stop_before_address != 0x22354)
        return fail(button.error.empty() ? "Production button takes another branch" : button.error);
    const auto mode = read(next, 0x3f77c, 2), flags = read(next, 0x3f7be, 2);
    if (!mode || *mode != 3 || !flags
        || read(next, 0x222be, 1) != 0 || read(next, 0x3f752, 1) != 0
        || read(next, 0x3f754, 1) != 0 || read(next, 0x1ffd8, 1) != 1
        || read(next, 0x1c396, 1) != 0
        || !matches(next, 0x3f780, 0x3c, "a60d715378db84341dea62efe0d81d2d8af89867531bf7a075b0744d2941f256")
        || !matches(next, 0x2021e, 12, "87fc038aef3f6ba811dfa5517c5e681031db7919d869bc11573092f756e0ef6a")
        || !matches(next, 0x20258, 30, "98ec05a7bd2fa7ca0f9d02ac74b3f7cee701915b09c795eef47af2d108328dea")
        || !matches(next, 0x200fa, 28, "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40")
        || !matches(next, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(next, 0x22354, 58, "e543ac987121ca17ae7f082cfe31199278534bdf34558a50d4c9baec16d7f59d"))
        return fail("Production pre-dispatch takes an unverified descriptor or sprite branch");
    const auto row_address = 0x3f7faU + (0x13U + *mode) * 14U;
    const auto row = next.read_linear_range(row_address, 14);
    if (!row || to_hex(sha256(*row)) != "9a4586f6b61bd4372ea219295c1e748f3aadf649f538538af162dfe5f1bffe28")
        return fail("Production pre-dispatch descriptor differs");
    NativeRuntimeEffectBatch effects{"deuteros-production-click-dispatch-" + std::to_string(entry.generation)
        + "-" + std::to_string(input.checkpoint.host_event_count), true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t address, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f7be, W::word, *flags | 0x0cU);
    for (const auto destination : {0x3f7deU, 0x3f7ecU})
        for (std::uint32_t i = 0; i < row->size(); ++i) add(destination + i, W::byte, (*row)[i]);
    add(0x1ffd9, W::byte, 1);
    add(0x1ffd8, W::byte, 0);
    add(0x2008e, W::longword, 0x2001e);
    const auto applied = next.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    const auto library = read(next, 0x12fec, 4);
    auto next_graphics = graphics;
    if (!library || !next_graphics.hide_title_sprite_eon(0x1ffda, 0x2001e, *library, next))
        return fail("Production click sprite clear is outside the owned graphics subset");
    const auto team = read(next, 0x19dc6, 2);
    if (!team) return fail("Production team is unowned");
    if (*team) {
        // $25074 moves the selected team to the first free of four planet
        // slots. Admit the first two generated teams and the clear $24e16 branch.
        const auto bays = read(next, 0x19d2c, 4), kind = read(next, 0x19d48, 1);
        const auto project = read(next, 0x19dc9, 1), progress = read(next, 0x19dc8, 1);
        const auto record = 0x197c2U + (*team - 1U) * 8U;
        if (bays != 0x19e0a || !kind
            || read(next, record, 2) != 0x4101U + *team || !project || !progress
            || (*project && (*project != 6 || !*progress || *progress > 3))
            || !matches(next, 0x25074, 0x56, "737618ac3f4a9e598fd7bf678a33f8a0244d3de768f1e91bc26342105efb3141")
            || !matches(next, 0x38f7c, 0x5a, "23dead3665c87f408e1bd2a9d7d0a63da3e806cc4b7087de8344d7d020375275")
            || !matches(next, 0x24e16, 0x4a, "2cadb6602b86b6237bfa84a02a67a7621f951dc6ff17344de93d60bc649904eb"))
            return fail("Production team transfer lacks its owned bay or source");
        std::optional<std::uint32_t> slot;
        for (unsigned i = 0; i < 4; ++i) {
            const auto value = read(next, *bays + i * 2U, 2);
            if (!value) return fail("Production bay is unowned");
            if (!*value) { slot = *bays + i * 2U; break; }
        }
        if (!slot) return fail("Production bay is full");
        NativeRuntimeEffectBatch transfer{"deuteros-production-team-transfer-"
            + std::to_string(entry.generation) + "-" + std::to_string(input.checkpoint.host_event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, *slot}, W::word, NativeRuntimeByteOrder::big_endian, *team},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dc6}, W::word, NativeRuntimeByteOrder::big_endian, 0},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, record + 6U}, W::byte, NativeRuntimeByteOrder::big_endian, *kind},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, record + 7U}, W::byte, NativeRuntimeByteOrder::big_endian, 3},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dc9}, W::byte, NativeRuntimeByteOrder::big_endian, 0}}};
        if (*project) {
            const auto address = 0x19decU + (*project - 1U) / 2U;
            const auto packed = read(next, address, 1);
            const bool high = (*project & 1U) != 0;
            // $24e16 replaces this nibble on a later interruption too.
            if (!packed || (high ? (*packed >> 4U) : (*packed & 15U)) > 3U)
                return fail("Production transfer packed progress differs");
            const auto value = high ? ((*packed & 15U) | ((*progress << 4U) & 0xf0U))
                                    : ((*packed & 0xf0U) | *progress);
            transfer.effects.push_back({6, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                W::byte, NativeRuntimeByteOrder::big_endian, value});
        }
        const auto moved = next.apply(transfer);
        if (!moved.accepted) return fail(moved.error);
        out.transferred_team = *team; out.bay_slot = *slot;
    }
    out.accepted = out.eon_applied = true;
    out.generation = entry.generation;
    out.host_event_count = input.checkpoint.host_event_count;
    out.selection_sequence = hit.host_event_count;
    out.stop_before_address = out.transferred_team ? 0x24c60 : 0x22390;
    memory = std::move(next);
    graphics = std::move(next_graphics);
    return out;
}

} // namespace eon

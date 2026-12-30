#pragma once

#include "engine/deuteros_amiga_research_descriptor_service_eon.hpp"
#include "engine/deuteros_amiga_research_status_blit_eon.hpp"
#include "engine/deuteros_amiga_research_descriptor_status_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_research_descriptor_action(
    const NativeRuntimeMemory& original, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    unsigned item = 6, bool german = false, bool no_team = false) {
    using namespace deuteros_action_button_detail;
    if (item == 6 && !german && !no_team)
        check_deuteros_amiga_research_descriptor_action(original, graphics, item, german, true);
    auto memory = original;
    NativeRuntimeEffectBatch seed{"research-descriptor-action-fixture", true, {}};
    const auto add = [&seed](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x222b2, Width::longword, 0x21684);
    add(0x1ffca, Width::word, 0); add(0x1ffcc, Width::word, 638);
    add(0x1ffd0, Width::word, 9); add(0x1ffd2, Width::word, 198);
    add(0x3f77e, Width::word, 1); add(0x22292, Width::longword, 0);
    add(0x222be, Width::byte, 0);
    add(0x12fec, Width::longword, graphics.library_token);
    add(0x1f168, Width::longword, graphics.display_base);
    assert(item == 5 || item == 6);
    add(0x19e54 + (item - 1) * 0x28 + 2, Width::byte, 1);
    add(0x19dfc, Width::word, no_team ? 0 : 1); add(0x197c2, Width::byte, 1);
    add(0x19d24, Width::longword, 0x19dfc); add(0x1fe54, Width::byte, 0);
    add(0x1c5da, Width::word, german ? 0x0d22 : 0x0c33);
    add(0x2d9d8, Width::word, 6); add(0x2d9da, Width::word, 24);
    add(0x2d9dc, Width::word, 28); add(0x2d9de, Width::word, 124);
    assert(memory.apply(seed).accepted);
    DeuterosAmigaInputDeviceEonHostEvent event;
    event.kind = DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion;
    event.mouse_x = 266; event.mouse_y = static_cast<std::uint16_t>(60U - (6U - item) * 8U);
    DeuterosAmigaInputDeviceEonResult input;
    input.accepted = true; input.checkpoint.generation = graphics.generation;
    input.checkpoint.host_event_count = 1; input.checkpoint.last_event_code = 0xff;
    input.checkpoint.last_mouse_x = event.mouse_x; input.checkpoint.last_mouse_y = event.mouse_y;
    assert(advance_deuteros_amiga_research_descriptor_motion(event, input, memory).accepted);
    ++input.checkpoint.host_event_count;
    const auto motion = advance_deuteros_amiga_research_descriptor_motion(event, input, memory);
    assert(motion.accepted && !motion.hit.selector_changed);
    event.kind = DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down;
    event.mouse_button = 1; ++input.checkpoint.host_event_count;
    input.checkpoint.last_event_code = 0x68;
    input.disposition = DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state;
    assert(memory.apply({"research-descriptor-action-press", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4}, Width::word,
        NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    assert(memory.apply({"research-descriptor-button-gate", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a12}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    // A second stationary selection can use a retained selector receipt.
    // A detached receipt must leave the entire live state unchanged.
    auto live = memory;
    auto stale = motion;
    ++stale.hit.identity;
    const auto live_revision = live.revision();
    assert(!advance_deuteros_research_descriptor_press(stale, event, input, graphics, live).accepted);
    assert(live.revision() == live_revision);
    const auto live_action = advance_deuteros_research_descriptor_press(motion, event, input, graphics, live);
    if (!live_action.accepted) throw std::runtime_error(live_action.error);
    assert(live_action.record == 0x19e54 + (item - 1) * 0x28
        && live_action.host_event_count == input.checkpoint.host_event_count
        && read(live, 0x222ba, 2) == motion.native_x
        && read(live, 0x222bc, 2) == motion.native_y);
    const auto before_button = memory.revision();
    assert(!advance_deuteros_amiga_callback_button_prefix_owned(
        graphics.generation, 0x222cc, input.checkpoint.host_event_count, memory).accepted);
    assert(memory.revision() == before_button);
    const auto button = advance_deuteros_amiga_callback_button_prefix_owned(
        graphics.generation, 0x222cc, input.checkpoint.host_event_count, memory, true);
    assert(button.accepted && button.checkpoint.stop_before_address == 0x22354
        && button.checkpoint.pointer_x == motion.native_x && button.checkpoint.pointer_y == motion.native_y);
    const auto source = memory.read_linear_range(0x256c0, 0x3640);
    assert(source);
    const auto action = advance_deuteros_amiga_research_descriptor_action(motion, event, input, button.checkpoint, graphics, memory);
    assert(action.accepted && action.eon_copied && action.record == 0x19e54 + (item - 1) * 0x28
        && action.stop_before_address == 0x25564 && action.copied_bytes == 0x3640);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 124; ++row) {
            const auto bytes = memory.read_linear_range(action.destination + plane * 0x1f40 + row * 0x28, 28);
            assert(bytes && std::equal(bytes->begin(), bytes->end(),
                source->begin() + (plane * 124 + row) * 28));
        }
    NativeRuntimeEffectBatch controls{"research-descriptor-detail-fixture", true, {}};
    controls.effects.push_back({1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e},
        Width::byte, NativeRuntimeByteOrder::big_endian, 0});
    controls.effects.push_back({2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f97c},
        Width::longword, NativeRuntimeByteOrder::big_endian, 0x1c482});
    controls.effects.push_back({3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f99c},
        Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f46e});
    controls.effects.push_back({4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f9a0},
        Width::longword, NativeRuntimeByteOrder::big_endian, 1});
    controls.effects.push_back({5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970},
        Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec});
    // The graphics service owns the complete display allocation.
    for (unsigned offset = 0; offset < graphics.display_byte_count; ++offset)
        controls.effects.push_back({controls.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, graphics.display_base + offset},
            Width::byte, NativeRuntimeByteOrder::big_endian, 0});
    assert(memory.apply(controls).accepted);
    const auto detail = advance_deuteros_amiga_research_descriptor_detail(action, graphics, memory);
    if (!detail.accepted) throw std::runtime_error(detail.error);
    assert(deuteros_research_descriptor_stream(memory) == (german ? 0x1ce33U : 0x1cd88U));
    assert(matches_deuteros_research_descriptor_stream(memory, detail.stream, false));
    assert(detail.record == action.record && detail.stream == (german ? 0x1ce33U : 0x1cd88U)
        && detail.next_glyph == detail.stream + 7U && detail.stop_before_address == 0x1fa08
        && detail.cursor == graphics.display_base + 5 * 0xa0 + 7);
    assert(read(memory, 0x1f98c, 1) == 1 && read(memory, 0x1f974, 4) == detail.cursor
        && read(memory, 0x1f96c, 4) == 0x1f954 && read(memory, 0x1f970, 4) == 0x1f8ec);
    const Translator translator;
    auto corrupted = memory;
    assert(corrupted.apply({"research-descriptor-corrupt-stream", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, detail.next_glyph}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto revision = corrupted.revision();
    assert(!advance_deuteros_research_descriptor_text(detail, graphics, corrupted, "en", translator).accepted);
    assert(corrupted.revision() == revision);
    const auto rendered = advance_deuteros_research_descriptor_text(detail, graphics, memory, "en", translator);
    if (!rendered.accepted) throw std::runtime_error(rendered.error);
    assert(rendered.accepted && rendered.localized.id == (german
        ? "deuteros.amiga.research.item-analysis-german" : "deuteros.amiga.research.item-analysis")
        && rendered.cursor_after == detail.cursor + (german ? 19U : 13U)
        && rendered.next_control == (german ? 0x1ce4dU : 0x1cd9cU));
    assert(read(memory, 0x1f974, 4) == rendered.cursor_after);
    const auto service = advance_deuteros_research_descriptor_service(rendered, detail, graphics, memory, "en", translator);
    if (!service.accepted) throw std::runtime_error(service.error);
    assert(service.stop_before_address == 0x25178 && service.record == action.record
        && service.localized.id == (german
            ? (item == 5 ? "deuteros.amiga.research.hydrogen-methanol-fuel-german"
                         : "deuteros.amiga.research.orbital-factory-section-german")
            : (item == 5 ? "deuteros.amiga.research.hydrogen-methanol-fuel"
                         : "deuteros.amiga.research.orbital-factory-section"))
        && service.cursor_after == service.name_position + (german ? (item == 5 ? 32U : 27U)
                                                                 : (item == 5 ? 25U : 26U)));
    assert(read(memory, 0x19dff, 1) == item && read(memory, 0x19dfe, 1) == (no_team ? 3 : 2)
        && read(memory, 0x19e00, 1) == 1 && read(memory, 0x19e01, 1) == (no_team ? 3 : 2));
    const auto status = advance_deuteros_research_descriptor_status(service, graphics, memory);
    if (!status.accepted) throw std::runtime_error(status.error);
    assert(status.selected_record == action.record && status.stop_before_address == 0x252b8);
    const auto blit = advance_deuteros_amiga_research_status_blit_eon(status, graphics, memory);
    if (!blit.accepted) throw std::runtime_error(blit.error);
    assert(blit.selected_record == action.record && blit.stop_before_address == 0x252c2);
    const auto status_detail = advance_deuteros_research_descriptor_status_detail(blit, graphics, memory);
    if (!status_detail.accepted) throw std::runtime_error(status_detail.error);
    const auto status_title = advance_deuteros_research_descriptor_text(
        status_detail, graphics, memory, "en", translator, "-status");
    if (!status_title.accepted) throw std::runtime_error(status_title.error);
    const auto status_service = advance_deuteros_research_descriptor_service(
        status_title, status_detail, graphics, memory, "en", translator);
    if (!status_service.accepted) throw std::runtime_error(status_service.error);
    assert(status_service.stop_before_address == 0x252c6
        && status_service.localized.id == service.localized.id);
    if (no_team) {
        auto corrupted = memory;
        assert(corrupted.apply({"research-descriptor-none-corrupt", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, Width::byte,
            NativeRuntimeByteOrder::big_endian, 2}}}).accepted);
        const auto revision = corrupted.revision();
        assert(!advance_deuteros_research_descriptor_none(status_service, graphics, corrupted).accepted);
        assert(corrupted.revision() == revision);
        const auto none = advance_deuteros_research_descriptor_none(status_service, graphics, memory);
        if (!none.accepted) throw std::runtime_error(none.error);
        assert(none.text.text_key == "deuteros.amiga.production.status-none"
            && none.comparison.stop_before_address == 0x25372 && read(memory, 0x19dff, 1) == item);
        const auto returned = advance_deuteros_research_descriptor_none_return(none, graphics, memory);
        if (!returned.accepted) throw std::runtime_error(returned.error);
        assert(returned.selection_sequence == service.selection_sequence);
        return;
    }
    // The German status tail remains a separate source boundary.
    if (german) return;
    auto invalid_tail = memory;
    assert(invalid_tail.apply({"research-descriptor-tail-invalid-name", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197c3}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    const auto invalid_revision = invalid_tail.revision();
    assert(!advance_deuteros_research_descriptor_status_tail(
        status_service, graphics, invalid_tail, "en", translator).accepted);
    assert(invalid_tail.revision() == invalid_revision);
    for (unsigned level : {2U, 3U}) {
        auto alternate = memory;
        assert(alternate.apply({"research-descriptor-tail-skill-" + std::to_string(level), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197c2}, Width::byte,
                NativeRuntimeByteOrder::big_endian, level},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197c4}, Width::byte,
                NativeRuntimeByteOrder::big_endian, level == 2 ? 10U : 255U}}}).accepted);
        const auto alternate_tail = advance_deuteros_research_descriptor_status_tail(
            status_service, graphics, alternate, "en", translator);
        if (!alternate_tail.accepted) throw std::runtime_error(alternate_tail.error);
        assert(alternate_tail.text[1].localized.id == (level == 2
            ? "deuteros.amiga.research.status-doctor" : "deuteros.amiga.research.status-professor"));
    }
    const auto tail = advance_deuteros_research_descriptor_status_tail(
        status_service, graphics, memory, "sv", Translator::from_language("sv"));
    if (!tail.accepted) throw std::runtime_error(tail.error);
    assert(tail.comparison.accepted && tail.comparison.stop_before_address == 0x25374
        && tail.text[0].localized.id == "deuteros.amiga.research.status-unassigned-name"
        && tail.text[1].localized.id == "deuteros.amiga.research.status-technician"
        && tail.text[1].localized.displayed_text == "Tekniker");
    const auto marker = advance_deuteros_research_after_none_marker(tail.comparison, graphics, memory);
    if (!marker.accepted) throw std::runtime_error(marker.error);
    const auto first = advance_deuteros_research_marker_text(marker, nullptr, graphics, memory, "en", translator);
    if (!first.accepted) throw std::runtime_error(first.error);
    const auto second = advance_deuteros_research_marker_text(marker, &first, graphics, memory, "en", translator);
    if (!second.accepted) throw std::runtime_error(second.error);
    const auto progress = advance_deuteros_research_marker_progress(second, graphics, memory);
    if (!progress.accepted) throw std::runtime_error(progress.error);
    const auto suffix = advance_deuteros_research_marker_suffix_text(progress, graphics, memory, "en", translator);
    if (!suffix.accepted) throw std::runtime_error(suffix.error);
    assert(suffix.stop_before_address == 0x253ac && suffix.selection_sequence == tail.selection_sequence);
    auto invalid_return = memory;
    auto stale_suffix = suffix;
    ++stale_suffix.selection_sequence;
    const auto return_revision = invalid_return.revision();
    assert(!advance_deuteros_research_descriptor_status_return(tail, stale_suffix, graphics, invalid_return).accepted);
    assert(invalid_return.revision() == return_revision);
    auto unchanged = memory;
    const auto ui_value = read(unchanged, 0x19d48, 1), ui_detail = read(unchanged, 0x19d1a, 1);
    assert(ui_value && ui_detail);
    const auto cache_value = 0x80000000U | *ui_value;
    const auto cache_detail = 0xf0U + (*ui_detail == 0 ? 1U + (*ui_value != 0 ? 1U : 0U) : 0U);
    assert(unchanged.apply({"research-descriptor-return-cache-fixture", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88}, Width::longword,
            NativeRuntimeByteOrder::big_endian, cache_value},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c}, Width::longword,
            NativeRuntimeByteOrder::big_endian, cache_detail}}}).accepted);
    const auto returned = advance_deuteros_research_descriptor_status_return(tail, suffix, graphics, unchanged);
    if (!returned.accepted) throw std::runtime_error(returned.error);
    assert(!returned.cache_updated && returned.stop_before_address == 0x2239e
        && read(unchanged, 0x222b2, 4) == 0x21684);
    const auto wait = advance_deuteros_amiga_research_input_wait(returned, std::nullopt,
        returned.host_event_count, unchanged);
    if (!wait.accepted) throw std::runtime_error(wait.error);
    const auto changed_return = advance_deuteros_research_descriptor_status_return(tail, suffix, graphics, memory);
    if (!changed_return.accepted) throw std::runtime_error(changed_return.error);
    assert(changed_return.stop_before_address == (changed_return.cache_updated ? 0x20ae2U : 0x2239eU));
}
} // namespace eon::test

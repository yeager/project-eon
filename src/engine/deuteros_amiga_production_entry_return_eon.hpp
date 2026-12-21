#pragma once
#include "engine/deuteros_amiga_production_status_return_eon.hpp"
#include "engine/deuteros_amiga_production_palette_eon.hpp"
#include "engine/deuteros_amiga_earth_city_graphics_service_eon.hpp"
#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"
#include "engine/deuteros_amiga_production_named_team_eon.hpp"

namespace eon {
// $25134 completes the Production entry after the status service. The
// bounded sprite shadow service below admits only the three calls made by
// $250cc/$255f2 with the clear $3f752 flag.
[[nodiscard]] inline DeuterosAmigaEarthCityInputGateEonResult
advance_production_entry_return(const DeuterosAmigaProductionEntryPrefixEon& entry,
    const DeuterosAmigaProductionThirdViewEon& third,
    const DeuterosAmigaProductionStatusLayoutReturnEon& layout,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    const ProductionNamedTeamProjection* named = nullptr) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaEarthCityInputGateEonResult out;
    const auto fail = [&out](const char* error) { out.error = error; return out; };
    if (!entry.accepted || !third.accepted || !layout.accepted || !entry.generation
        || entry.generation != graphics.generation || third.generation != entry.generation
        || layout.generation != entry.generation || third.selection_sequence != entry.selection_sequence
        || layout.selection_sequence != entry.selection_sequence
        || !(layout.branch == DeuterosAmigaProductionStatusLayoutBranchEon::empty
            || (layout.branch == DeuterosAmigaProductionStatusLayoutBranchEon::indexed
                && named && named->accepted && named->generation == entry.generation
                && named->selection_sequence == entry.selection_sequence
                && named->host_event_count == layout.host_event_count
                && (named->team == 1 || named->team == 2) && named->stop_before_address == 0x24e14
                && read(memory, 0x19dc6, 2) == named->team
                && read(memory, 0x1f974, 4) == named->number_cursor + 3U))
        || read(memory, 0x222be, 1) != 0 || read(memory, 0x3f752, 1) != 0
        || read(memory, 0x20a12, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x25134, 0x32, "f1d7e581469affedd60c41e7600d0f9dac48eaa12b718b782d9a3da704104f00")
        || !matches(memory, 0x250cc, 0x5c, "3fa9a7a859bd7aba8b3b16d6523434fdbc1597a1fdeeb65ea5ec519892a196e9")
        || !matches(memory, 0x255f2, 0x2e, "54e6c5fe2aab7411570f6d4b3f9b2cf201593e2853a85cb3dd57ceed22d2e6d9")
        || !matches(memory, 0x3fbf8, 0xaa, "17f43e174c072450e404905a0b8ff79f68db7f902aa97f6ccf4ba8c09e224675")
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")
        || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
        || !matches(memory, 0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e"))
        return fail("Production entry return lacks its owned status or dispatcher");
    const auto pointer = read(memory, 0x19d1e, 4);
    const auto word = pointer ? read(memory, *pointer, 2) : std::nullopt;
    const auto detail = pointer ? read(memory, *pointer + 3U, 1) : std::nullopt;
    const auto old = read(memory, 0x250ca, 2);
    const auto input = read(memory, 0x1ffd4, 2);
    const auto value = read(memory, 0x19d48, 1), ui_detail = read(memory, 0x19d1a, 1);
    if (pointer != 0x19dc6 || !word || !detail || !old || !input || !value || !ui_detail
        || read(memory, 0x1be88, 4) != (0x80000000U | *value)
        || read(memory, 0x1be8c, 4) != 0xf0U + (*ui_detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U)
        || read(memory, 0x1ee16, 1) != 0 || read(memory, 0x1ffd8, 1) != 0)
        return fail("Production entry return reaches an unmodeled display change");
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-production-entry-return-" + std::to_string(entry.generation)
        + "-" + std::to_string(entry.host_event_count), true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, v});
    };
    add(0x1be86, W::byte, 1); add(0x22d34, W::word, 4);
    add(0x222b2, W::longword, (*word & 0x8000U) ? 0x21676 : 0x2165c);
    add(0x202c8, W::word, *detail ? 2 : 0);
    const auto selected = *detail ? 6U : 13U;
    auto shadow_mask = read(next, 0x3f7be, 2);
    if (!shadow_mask) return fail("Production shadow mask is unowned");
    const auto shadow = [&](unsigned index, unsigned mask) -> bool {
        const auto row = 0x3f7faU + index * 14U;
        const auto first = read(next, row, 4);
        const auto source = first && (*first & 0x80000000U) ? read(next, row + 4U, 4)
            : std::optional<std::uint32_t>{row};
        if (!first || !source) return false;
        const auto bytes = next.read_linear_range(*source, 14);
        if (!bytes) return false;
        const unsigned target = 0x3f7c2U + (mask == 1 ? 0U : mask == 2 ? 14U : 28U);
        *shadow_mask |= mask;
        for (unsigned i = 0; i < 7; ++i)
            add(target + i * 2U, W::word, (std::uint32_t{(*bytes)[i * 2U]} << 8U) | (*bytes)[i * 2U + 1U]);
        return true;
    };
    if (*old != selected) {
        add(0x250ca, W::word, selected);
        if (!shadow(6, 1) || !shadow(7, 2)) return fail("Production shadow source is unowned");
        add(0x20a13, W::byte, 0);
    }
    if (!shadow(13, 4)) return fail("Production shadow source is unowned");
    add(0x3f7be, W::word, *shadow_mask);
    const auto applied = next.apply(effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = entry.generation; out.input_word = static_cast<std::uint16_t>(*input);
    out.accepted = out.eon_applied = true;
    if (*input & 3U) {
        out.boundary = DeuterosAmigaEarthCityInputBoundary::waiting_for_release;
        out.stop_before_address = 0x1f3ea;
    } else {
        out.boundary = DeuterosAmigaEarthCityInputBoundary::graphics_service;
        out.stop_before_address = 0x20238;
    }
    memory = std::move(next);
    return out;
}

[[nodiscard]] inline DeuterosAmigaEarthCityInputGateEonResult
advance_production_entry_release(const DeuterosAmigaProductionEntryPrefixEon& entry,
    const DeuterosAmigaEarthCityInputGateEonResult& previous,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& device, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaEarthCityInputGateEonResult out;
    if (!entry.accepted || !previous.accepted || !previous.eon_applied
        || previous.generation != entry.generation
        || previous.boundary != DeuterosAmigaEarthCityInputBoundary::waiting_for_release
        || previous.stop_before_address != 0x1f3ea || !(previous.input_word & 3U)
        || !device.accepted || device.checkpoint.generation != entry.generation
        || device.checkpoint.host_event_count <= entry.host_event_count
        || device.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up
        || event.mouse_button != 1 || event.repeated)
        { out.error = "Production release lacks its owned input wait"; return out; }
    if (read(memory, 0x1ee16, 1) != 0 || read(memory, 0x222be, 1) != 0)
        { out.error = "Production release input flags differ"; return out; }
    if (read(memory, 0x1be86, 1) != 1 || read(memory, 0x22d34, 2) != 4)
        { out.error = "Production release display mode differs"; return out; }
    if (read(memory, 0x1ffd8, 1) != 0 || !matches(memory, 0x1f3e0, 0x18,
            "9375aa20ec5c6e7b136c76e3abdc7985aa5776d1fd11c59b1312ae154f9e323c"))
        { out.error = "Production release input source differs"; return out; }
    const auto input = read(memory, 0x1ffd4, 2);
    if (!input || (*input & 3U)) { out.error = "Production release still held"; return out; }
    out = previous;
    out.input_word = static_cast<std::uint16_t>(*input);
    out.boundary = DeuterosAmigaEarthCityInputBoundary::graphics_service;
    out.stop_before_address = 0x20238;
    return out;
}
} // namespace eon

#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"
#include "engine/deuteros_amiga_production_entry_eon.hpp"
#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaProductionNativeHitEon {
    bool accepted = false, selector_changed = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t identity = 0, action_target = 0, stop_before_address = 0;
    std::uint16_t native_x = 0, native_y = 0, index = 0, cell = 0;
};

// Eon's viewport policy uses the inverse sprite transform for $2165c.
[[nodiscard]] inline DeuterosAmigaProductionNativeHitEon
advance_deuteros_amiga_production_native_hit(
    const DeuterosAmigaProductionEntryPrefixEon& entry,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionNativeHitEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!entry.accepted || !entry.eon_applied || entry.original_execution_observed
        || !entry.generation || !entry.selection_sequence || !entry.host_event_count
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion || event.repeated
        || !input.accepted || input.checkpoint.generation != entry.generation
        || input.checkpoint.host_event_count <= entry.host_event_count
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0xff}
        || input.checkpoint.last_mouse_x != std::optional{event.mouse_x}
        || input.checkpoint.last_mouse_y != std::optional{event.mouse_y}
        || event.mouse_x >= 320 || event.mouse_y >= 200
        || read(memory, 0x222b2, 4) != 0x2165c || read(memory, 0x22d34, 2) != 4
        || (read(memory, 0x1ffd4, 2).value_or(3U) & 3U)
        || read(memory, 0x1ffca, 2) != 0 || read(memory, 0x1ffcc, 2) != 638
        || read(memory, 0x1ffd0, 2) != 9 || read(memory, 0x1ffd2, 2) != 198
        || !matches(memory, 0x20190, 0x30, "7533ab66e52ca9b7aa7006b86f2cc52aa8f3401fcd1c311f905a038f960ac7a4")
        || !matches(memory, 0x2165c, 0x28, "95fad430ff409d2c2b7c36109f679bdea9386147ed8db8357d28a23b00a05dcf")
        || !matches(memory, 0x22166, 12, "1df502f3d3fac19a1721eaaf4303302bb65b0116e6ca2af85a2b091991e3e2bf")
        || !matches(memory, 0x2277a, 0x5c, "b7556d8a41589c6490003b454cee572550b2abfc90964271d8ccf8ee57c906e8")
        || !matches(memory, 0x225ce, 0x100, "1179f671ee359ee63b22063731a79671276046181ba55f5a88653216f0a0e109"))
        return fail("Production native hit lacks its owned motion or source");
    const auto x = static_cast<std::uint16_t>(event.mouse_x * 2U + 16U);
    const auto y = static_cast<std::uint16_t>(event.mouse_y + 6U);
    const auto prior = read(memory, 0x22292, 4), mode = read(memory, 0x3f77e, 2);
    if (!prior || !mode) return fail("Production native hit state is unowned");
    if (x >= 336 && x < 384 && y >= 163 && y < 179) {
        if (read(memory, 0x213a0, 4) != 0x25074)
            return fail("Production deselect target differs");
        out.identity = 173; out.index = 60; out.action_target = 0x25074;
        out.selector_changed = *prior != out.identity;
        out.stop_before_address = out.selector_changed ? 0x22484U : 0x2265cU;
    } else if (x >= 548 && x < 611 && y >= 18 && y < 146) {
        const auto cell = ((x - 548U) / 32U) * 16U + (y - 18U) / 8U;
        const auto project = read(memory, 0x19e12U + cell * 2U, 2);
        const auto identity = project && *project && *project <= 32
            ? read(memory, 0x19e54U + (*project - 1U) * 0x28U, 1) : std::nullopt;
        const auto progress = project && *project && *project <= 32
            ? read(memory, 0x19e56U + (*project - 1U) * 0x28U, 1) : std::nullopt;
        if (!project || !identity || !progress || *progress < 100 || *identity != *project
            || (*project != 5 && *project != 6) || read(memory, 0x2133c, 4) != 0x24e62
            || read(memory, 0x4190a + *project, 1) != *project)
            return fail("Production grid cell is outside the admitted completed project: cell=" + std::to_string(cell)
                + " project=" + std::to_string(project.value_or(0xffffU))
                + " identity=" + std::to_string(identity.value_or(0xffU))
                + " progress=" + std::to_string(progress.value_or(0xffU)));
        out.identity = 0x50U + *identity;
        out.index = 35; out.cell = static_cast<std::uint16_t>(cell); out.action_target = 0x24e62;
        out.selector_changed = *prior != out.identity;
        out.stop_before_address = out.selector_changed ? 0x22484U : 0x226beU;
    } else return fail("Production motion is outside the admitted native rectangles");
    NativeRuntimeEffectBatch effects{"deuteros-production-native-hit-"
        + std::to_string(entry.generation) + "-" + std::to_string(input.checkpoint.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    using W = MemoryTransferElementWidth;
    add(0x1ffc8, W::word, x); add(0x1ffce, W::word, y); add(0x3f77c, W::word, *mode);
    add(0x222be, W::byte, out.index == 35 ? 1U : 0U); add(0x222a0, W::word, out.cell); add(0x2229e, W::word, out.index);
    if (out.selector_changed) add(0x22292, W::longword, out.identity);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = entry.generation; out.host_event_count = input.checkpoint.host_event_count;
    out.native_x = x; out.native_y = y; out.accepted = true;
    return out;
}

} // namespace eon

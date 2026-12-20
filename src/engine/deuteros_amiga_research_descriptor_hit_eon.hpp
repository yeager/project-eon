#pragma once

#include "engine/deuteros_amiga_research_action_return_eon.hpp"
#include "engine/deuteros_amiga_research_selector_source_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchDescriptorHitEon {
    bool accepted = false, selector_changed = false, original_execution_observed = false;
    std::string error;
    std::uint16_t cell = 0, dispatch_index = 0;
    std::uint32_t identity = 0, stop_before_address = 0;
};

struct DeuterosAmigaResearchDescriptorMotionEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint16_t viewport_x = 0, viewport_y = 0, native_x = 0, native_y = 0;
    DeuterosAmigaResearchDescriptorHitEon hit;
};

// Evaluate the raw-coordinate descriptor installed by $255e6. This is
// separate from the 320-wide SDL policy and requires owned native words.
[[nodiscard]] inline DeuterosAmigaResearchDescriptorHitEon
advance_deuteros_amiga_research_descriptor_hit(NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchDescriptorHitEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (read(memory, 0x222b2, 4) != 0x21684
        || !matches(memory, 0x255e6, 10, "72f8dfa75f17f3305d532259efe0c55d8ce457a2f9bae84e824d30a82c90b3f4")
        || !matches(memory, 0x21684, 14, "b2021cc233dff6fec659a4b1202268cda320ed1e619baeeaec6ec6fb42fb1bd2")
        || !matches(memory, 0x2217e, 12, "6854e4cda0aa64ed725f4c835f0407e96e1a95bb82e7c43f4d68c65aa2b9f28e")
        || !matches(memory, 0x225ce, 0x100, "1179f671ee359ee63b22063731a79671276046181ba55f5a88653216f0a0e109")
        || !matches(memory, 0x227d6, 0x34, "835ccd8680e2b624b59b0ecc7b52fc37ccc4be49744fbb337f1904ce6dfa8df5"))
        return reject("Deuteros Research descriptor source is unowned");
    const auto x = read(memory, 0x1ffc8, 2), y = read(memory, 0x1ffce, 2);
    const auto mode = read(memory, 0x3f77e, 2), previous = read(memory, 0x22292, 4);
    if (!x || !y || !mode || !previous || *x < 548 || *x >= 611 || *y < 26 || *y >= 154)
        return reject("Deuteros Research descriptor pointer is outside its owned rectangle");
    const auto cell = ((*x - 548U) / 32U) * 16U + (*y - 26U) / 8U;
    const auto progress = read(memory, 0x19e54U + cell * 0x28U + 2U, 1);
    if (cell >= 32 || !progress) return reject("Deuteros Research descriptor cell is unowned");
    const auto identity = *progress ? 0x51U + cell : 0U;
    const auto selected_cell = *progress ? cell : 0U;
    const bool changed = identity != *previous;
    NativeRuntimeEffectBatch effects{"deuteros-research-descriptor-hit-"
        + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f77c, MemoryTransferElementWidth::word, *mode);
    add(0x222be, MemoryTransferElementWidth::byte, 0);
    add(0x222a0, MemoryTransferElementWidth::word, selected_cell);
    add(0x2229e, MemoryTransferElementWidth::word, 55);
    if (changed) add(0x22292, MemoryTransferElementWidth::longword, identity);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.cell = static_cast<std::uint16_t>(selected_cell); result.dispatch_index = 55;
    result.identity = identity; result.selector_changed = changed;
    result.stop_before_address = changed ? 0x22484U : 0x226beU;
    result.accepted = true;
    return result;
}

// Eon policy aligns the SDL pointer with the original sprite's viewport
// origin. $2019c..$201ae supplies the inverse transform for MoveSprite.
// The initialized title bounds are 0..638 and 9..198. The original sprite
// hotspot is not established by this policy.
[[nodiscard]] inline DeuterosAmigaResearchDescriptorMotionEon
advance_deuteros_amiga_research_descriptor_motion(
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchDescriptorMotionEon result;
    const auto xl = read(memory, 0x1ffca, 2), xu = read(memory, 0x1ffcc, 2);
    const auto yl = read(memory, 0x1ffd0, 2), yu = read(memory, 0x1ffd2, 2);
    if (event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion || event.repeated
        || !input.accepted || !input.checkpoint.generation || !input.checkpoint.host_event_count
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0xff}
        || input.checkpoint.last_mouse_x != std::optional{event.mouse_x}
        || input.checkpoint.last_mouse_y != std::optional{event.mouse_y}
        || event.mouse_x < 266 || event.mouse_x >= 298 || event.mouse_y < 20 || event.mouse_y >= 148
        || xl != 0 || xu != 638 || yl != 9 || yu != 198
        || !matches(memory, 0x20190, 0x30, "7533ab66e52ca9b7aa7006b86f2cc52aa8f3401fcd1c311f905a038f960ac7a4")) {
        const auto number = [](const auto& value) {
            return value ? std::to_string(*value) : std::string("missing");
        };
        result.error = "Deuteros Research descriptor motion lacks its owned viewport transform or input"
            + std::string(" event=") + std::to_string(static_cast<unsigned>(event.kind))
            + " repeated=" + std::to_string(event.repeated)
            + " accepted=" + std::to_string(input.accepted)
            + " generation=" + std::to_string(input.checkpoint.generation)
            + " count=" + std::to_string(input.checkpoint.host_event_count)
            + " code=" + number(input.checkpoint.last_event_code)
            + " xy=" + std::to_string(event.mouse_x) + "," + std::to_string(event.mouse_y)
            + " last=" + number(input.checkpoint.last_mouse_x) + "," + number(input.checkpoint.last_mouse_y)
            + " bounds=" + number(xl) + "," + number(xu) + "," + number(yl) + "," + number(yu)
            + " code_owned=" + std::to_string(matches(memory, 0x20190, 0x30,
                "7533ab66e52ca9b7aa7006b86f2cc52aa8f3401fcd1c311f905a038f960ac7a4"));
        return result;
    }
    const auto x = static_cast<std::uint16_t>(event.mouse_x * 2U + 16U);
    const auto y = static_cast<std::uint16_t>(event.mouse_y + 6U);
    auto next = memory;
    const auto mapped = next.apply({"deuteros-research-descriptor-motion-"
        + std::to_string(input.checkpoint.generation) + "-" + std::to_string(input.checkpoint.host_event_count),
        true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, x},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, y}}});
    if (!mapped.accepted) { result.error = mapped.error; return result; }
    const auto hit = advance_deuteros_amiga_research_descriptor_hit(next);
    if (!hit.accepted) { result.error = hit.error; return result; }
    result.generation = input.checkpoint.generation; result.host_event_count = input.checkpoint.host_event_count;
    result.viewport_x = event.mouse_x; result.viewport_y = event.mouse_y;
    result.native_x = x; result.native_y = y; result.hit = hit; result.accepted = true;
    memory = std::move(next);
    return result;
}

// Re-enter the installed grid after a real release. The pointer can remain
// stationary between clicks, so no new motion event is required.
[[nodiscard]] inline DeuterosAmigaResearchDescriptorMotionEon
advance_deuteros_research_descriptor_released_motion(const DeuterosAmigaResearchInputWaitEon& gate,
    const DeuterosAmigaInputDeviceEonHostEvent& event, const DeuterosAmigaInputDeviceEonResult& input,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchDescriptorMotionEon result;
    result.error = "Deuteros Research grid release lacks its owned pointer or input";
    const auto x = read(memory, 0x1ffc8, 2), y = read(memory, 0x1ffce, 2);
    if (!gate.accepted || gate.waiting_for_release || gate.stop_before_address != 0x223f0
        || !gate.generation || !gate.host_event_count || !input.accepted
        || input.checkpoint.generation != gate.generation
        || input.checkpoint.host_event_count != gate.host_event_count
        || input.checkpoint.last_event_code != 0xe8
        || input.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up
        || event.mouse_button != 1 || event.repeated || (gate.input_word & 3U)
        || read(memory, 0x1ffd4, 2) != gate.input_word || !x || !y
        || *x < 548 || *x >= 611 || (*x & 1U) || *y < 26 || *y >= 154
        || read(memory, 0x222b2, 4) != 0x21684
        || !matches_deuteros_research_selector_source(memory))
        return result;
    auto next = memory;
    const auto hit = advance_deuteros_amiga_research_descriptor_hit(next);
    if (!hit.accepted || hit.selector_changed || !hit.identity) {
        result.error = hit.accepted ? "Deuteros Research grid release changed selection" : hit.error;
        return result;
    }
    result.generation = gate.generation; result.host_event_count = gate.host_event_count;
    result.native_x = static_cast<std::uint16_t>(*x); result.native_y = static_cast<std::uint16_t>(*y);
    result.viewport_x = static_cast<std::uint16_t>((*x - 16U) / 2U);
    result.viewport_y = static_cast<std::uint16_t>(*y - 6U);
    result.hit = hit; result.accepted = true; result.error.clear();
    memory = std::move(next);
    return result;
}

} // namespace eon

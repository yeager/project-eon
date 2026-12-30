#pragma once

#include "engine/deuteros_amiga_research_descriptor_hit_eon.hpp"
#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchDescriptorActionEon {
    bool accepted = false, original_execution_observed = false, eon_copied = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t record = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
};

// $2553e restores the current rectangle through $2da4c before checking
// the selected record. The caller must own the later button prefix and
// dispatch; this adapter stops before the separate $253ae drawing service.
[[nodiscard]] inline DeuterosAmigaResearchDescriptorActionEon
advance_deuteros_amiga_research_descriptor_action(
    const DeuterosAmigaResearchDescriptorMotionEon& motion,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchDescriptorActionEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!motion.accepted || motion.original_execution_observed || !motion.hit.accepted
        || motion.hit.selector_changed || motion.hit.dispatch_index != 55 || !motion.hit.identity
        || !motion.generation || motion.generation != graphics.generation
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down
        || event.mouse_button != 1 || event.repeated || !input.accepted
        || input.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || input.checkpoint.generation != motion.generation || input.checkpoint.last_event_code != 0x68
        || input.checkpoint.host_event_count <= motion.host_event_count
        || !button.eon_applied || button.original_execution_observed || button.generation != motion.generation
        || button.host_event_count != input.checkpoint.host_event_count || button.stop_before_address != 0x22354
        || !(button.input_word & 1U) || button.pointer_x != motion.native_x || button.pointer_y != motion.native_y
        || read(memory, 0x1ffc8, 2) != motion.native_x || read(memory, 0x1ffce, 2) != motion.native_y
        || read(memory, 0x22292, 4) != motion.hit.identity || read(memory, 0x2229e, 2) != 55
        || read(memory, 0x222a0, 2) != motion.hit.cell || read(memory, 0x2138c, 4) != 0x2553e
        || read(memory, 0x1ffd4, 2) != button.input_word || read(memory, 0x222be, 1) != 0
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || (graphics.display_base < 0x256c0U + 0x3640U
            && static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x256c0U)
        || read(memory, 0x2d9d8, 2) != 6 || read(memory, 0x2d9da, 2) != 24
        || read(memory, 0x2d9dc, 2) != 28 || read(memory, 0x2d9de, 2) != 124
        || !matches(memory, 0x2553e, 0x82, "e0352038b08fd71b25481100913c88d412491ce87809c4bc01895bd5c32c69a3")
        || !matches(memory, 0x2da4c, 0x56, "285e5e8bdb4e7b8aa34fc158465067924960fad52ce3c020b780d50b53ad849c")
        || !matches(memory, 0x2237c, 0x14, "b7d28be851de12036cb80c48ec272210abfd52955e0ea337a81ffe45908270f6"))
        return reject("Deuteros Research descriptor action lacks its owned dispatch, input or rectangle");
    const auto record = 0x19e54U + static_cast<std::uint32_t>(motion.hit.cell) * 0x28U;
    const auto progress = read(memory, record + 2U, 1);
    const auto bytes = memory.read_linear_range(0x256c0, 0x3640);
    if (!progress || !bytes) return reject("Deuteros Research descriptor record or blit source is unowned");
    const auto destination = graphics.display_base + 24U * 0x28U + 6U;
    NativeRuntimeEffectBatch effects{"deuteros-research-descriptor-action-"
        + std::to_string(motion.generation) + "-" + std::to_string(input.checkpoint.host_event_count), true, {}};
    effects.effects.reserve(bytes->size());
    std::size_t cursor = 0;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 124; ++row)
            for (std::uint32_t col = 0; col < 28; ++col)
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, destination + plane * 0x1f40U + row * 0x28U + col},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*bytes)[cursor++]});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = motion.generation; result.host_event_count = input.checkpoint.host_event_count;
    result.record = record; result.destination = destination; result.copied_bytes = 0x3640;
    result.stop_before_address = *progress ? 0x25564U : 0x25562U;
    result.eon_copied = result.accepted = true;
    return result;
}

// A stationary click re-enters the installed selector. Re-evaluate the live
// record before the button prefix, and publish its effects only when the
// entire dispatch is owned. The retained motion may also come from a release.
[[nodiscard]] inline DeuterosAmigaResearchDescriptorActionEon
advance_deuteros_research_descriptor_press(
    const DeuterosAmigaResearchDescriptorMotionEon& retained,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchDescriptorActionEon result;
    result.error = "Deuteros Research press lacks its retained live selector";
    if (!retained.accepted || retained.original_execution_observed || !retained.hit.accepted
        || !retained.generation || retained.generation != graphics.generation
        || !input.accepted || input.checkpoint.generation != retained.generation
        || input.checkpoint.host_event_count <= retained.host_event_count
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down
        || event.mouse_button != 1 || event.repeated
        || input.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || read(memory, 0x1ffc8, 2) != retained.native_x || read(memory, 0x1ffce, 2) != retained.native_y)
        return result;
    auto next = memory;
    auto motion = retained;
    motion.hit = advance_deuteros_amiga_research_descriptor_hit(next);
    if (!motion.hit.accepted) { result.error = motion.hit.error; return result; }
    if (motion.hit.selector_changed || motion.hit.identity != retained.hit.identity
        || motion.hit.cell != retained.hit.cell || motion.hit.dispatch_index != retained.hit.dispatch_index)
        return result;
    const auto button = advance_deuteros_amiga_callback_button_prefix_owned(
        retained.generation, 0x222cc, input.checkpoint.host_event_count, next, true);
    if (!button.accepted) { result.error = button.error; return result; }
    result = advance_deuteros_amiga_research_descriptor_action(
        motion, event, input, button.checkpoint, graphics, next);
    if (result.accepted) memory = std::move(next);
    return result;
}

} // namespace eon

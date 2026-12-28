#pragma once

#include "engine/deuteros_amiga_research_descriptor_hit_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosResearchDepartmentReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint16_t native_x = 0, native_y = 0;
    DeuterosAmigaTitleHitSelectionOutcome selection;
};

// Eon uses the grid's viewport transform while the descriptor is installed,
// including subsequent motion between departments. At X < $61 the source
// bypasses the descriptor and reads the title maps.
[[nodiscard]] inline DeuterosResearchDepartmentReturnEon
advance_deuteros_research_department_return(const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input, DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t destination, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchDepartmentReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto identity = read(memory, 0x22292, 4), cell = read(memory, 0x222a0, 2);
    const auto index = read(memory, 0x2229e, 2), word = read(memory, 0x1ffd4, 2);
    const auto old_x = read(memory, 0x1ffc8, 2), old_y = read(memory, 0x1ffce, 2);
    const bool grid = cell && *cell < 32 && index == 55 && identity == 0x51U + *cell
        && read(memory, 0x19e54U + *cell * 0x28U + 2U, 1).value_or(0) != 0;
    // The descriptor writes zero to both identity and cell for an empty
    // record. Recover the tested record from the owned pointer, not cell 0.
    bool empty_grid = false;
    if (identity == 0 && cell == 0 && index == 55 && old_x && old_y
        && *old_x >= 548 && *old_x < 611 && *old_y >= 26 && *old_y < 154) {
        const auto tested = ((*old_x - 548U) / 32U) * 16U + (*old_y - 26U) / 8U;
        empty_grid = tested < 32 && read(memory, 0x19e54U + tested * 0x28U + 2U, 1) == 0;
    }
    const bool department = (identity == 26 && index == 1) || (identity == 4 && index == 7) || (identity == 31 && index == 6)
        || (identity == 13 && index == 9) || (identity == 10 && index == 15)
        || (identity == 12 && index == 16);
    // A previous title-map miss has its own receipt. A miss can leave the
    // slot word unchanged when the row itself was out of range.
    const auto& prior = hit.last_selection_outcome();
    const bool empty_department = identity == 0 && old_x && old_y && *old_x < 97 && *old_y < 200
        && prior && prior->selector_identity == 0 && prior->mouse_x == *old_x && prior->mouse_y == *old_y;
    const bool mouse_input = input.disposition
            == DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || (input.disposition == DeuterosAmigaInputDeviceEonHostEventDisposition::stopped_before_unknown_service
            && input.callback_stop_address == 0x20118);
    if (event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion || event.repeated
        || !input.accepted || !mouse_input
        || !input.checkpoint.generation || input.checkpoint.generation != hit.generation()
        || !input.checkpoint.host_event_count || input.checkpoint.last_event_code != 0xff
        || input.checkpoint.last_mouse_x != event.mouse_x || input.checkpoint.last_mouse_y != event.mouse_y
        || !word || (*word & 3U) || event.mouse_x >= 41 || event.mouse_y >= 194
        || read(memory, 0x222b2, 4) != 0x21684 || (!grid && !empty_grid && !department && !empty_department)
        || !matches(memory, 0x21684, 14, "b2021cc233dff6fec659a4b1202268cda320ed1e619baeeaec6ec6fb42fb1bd2")
        || !matches_deuteros_research_selector_source(memory))
        return reject("Deuteros Research department return lacks its owned grid, pointer or input"
            + std::string(" identity=") + std::to_string(identity.value_or(0xffffffffU))
            + " index=" + std::to_string(index.value_or(0xffffU))
            + " cell=" + std::to_string(cell.value_or(0xffffU))
            + " word=" + std::to_string(word.value_or(0xffffU))
            + " disposition=" + std::to_string(static_cast<unsigned>(input.disposition))
            + " generation=" + std::to_string(input.checkpoint.generation) + "/" + std::to_string(hit.generation())
            + " event=" + std::to_string(input.checkpoint.last_event_code.value_or(0xffffU))
            + " code=" + std::to_string(matches_deuteros_research_selector_source(memory)));
    const auto x = static_cast<std::uint16_t>(event.mouse_x * 2U + 16U);
    const auto y = static_cast<std::uint16_t>(event.mouse_y + 6U);
    auto next = memory;
    auto next_hit = hit;
    const auto mapped = next.apply({"deuteros-research-department-motion-"
        + std::to_string(hit.generation()) + "-" + std::to_string(input.checkpoint.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, x},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, y}}});
    if (!mapped.accepted) return reject(mapped.error);
    const auto selected = next_hit.advance(next_hit.last_sequence() + 1U, 0x223f0, profile, stage, destination, next);
    if (!selected.accepted || !selected.outcome) return reject(selected.error);
    const auto& s = *selected.outcome;
    const bool admitted = (s.selector_identity == 26 && s.selector_index == 1 && s.dispatch_target == 0x23f60)
        || (s.selector_identity == 4 && s.selector_index == 7 && s.dispatch_target == 0x20cfe)
        || (s.selector_identity == 31 && s.selector_index == 6 && s.dispatch_target == 0x39632)
        || (s.selector_identity == 13 && s.selector_index == 9 && s.dispatch_target == 0x25128)
        || (s.selector_identity == 10 && s.selector_index == 15 && s.dispatch_target == 0x242d0)
        || (s.selector_identity == 12 && s.selector_index == 16 && !s.dispatch_target);
    // An owned blank map entry clears the old identity. Preserve that
    // transition as a receipt so the caller can retire the previous hover.
    const bool blank = s.selector_identity == 0 && s.selector_index == 0;
    if (!blank && (!s.map_slot_valid || !admitted))
        return reject("Deuteros Research pointer does not select an admitted department");
    result.generation = hit.generation(); result.host_event_count = input.checkpoint.host_event_count;
    result.native_x = x; result.native_y = y; result.selection = s; result.accepted = true;
    memory = std::move(next); hit = std::move(next_hit);
    return result;
}

} // namespace eon

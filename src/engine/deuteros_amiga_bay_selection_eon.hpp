#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"
#include "engine/deuteros_amiga_production_click_eon.hpp"

namespace eon {

// $21692/$2218a map the four planetary bays. The right edge is exclusive.
[[nodiscard]] constexpr unsigned deuteros_amiga_bay_slot(unsigned x, unsigned y) {
    return x >= 160 && x < 288 && y >= 60 && y < 167 ? (y - 60) / 28 + 1 : 0;
}

struct DeuterosAmigaBaySelectionEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    unsigned slot = 0, team = 0;
};

// $327ac/$327da swaps an occupied bay with the selected active record.
// This continuation requires the real mode-6 selector and button prefix.
// It stops at $324f6; the mode-6 redraw must be supplied by the caller.
[[nodiscard]] inline DeuterosAmigaBaySelectionEon advance_deuteros_amiga_bay_selection(
    unsigned slot, const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaBaySelectionEon out;
    const auto fail = [&out](const char* error) { out.error = error; return out; };
    if (slot < 1 || slot > 4 || !button.eon_applied || button.original_execution_observed
        || !button.generation || !button.host_event_count || button.stop_before_address != 0x22354
        || !(button.input_word & 1U) || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down
        || event.mouse_button != 1 || event.repeated || !input.accepted
        || input.checkpoint.generation != button.generation
        || input.checkpoint.host_event_count != button.host_event_count
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x68}
        || input.checkpoint.last_mouse_x != std::optional{event.mouse_x}
        || input.checkpoint.last_mouse_y != std::optional{event.mouse_y}
        || button.pointer_x != event.mouse_x * 2U + 16U || button.pointer_y != event.mouse_y + 6U
        || deuteros_amiga_bay_slot(event.mouse_x * 2U + 16U, event.mouse_y + 6U) != slot
        || read(memory, 0x22d34, 2) != 6 || read(memory, 0x222b2, 4) != 0x21692
        || read(memory, 0x22292, 4) != 0xae || read(memory, 0x2229e, 2) != 54
        || read(memory, 0x222a0, 2) != slot || read(memory, 0x19d1e, 4) != 0x19dc6
        || read(memory, 0x1ffc8, 2) != button.pointer_x || read(memory, 0x1ffce, 2) != button.pointer_y
        || read(memory, 0x21388, 4) != 0x326c8
        || read(memory, 0x19d2c, 4) != 0x19e0a || read(memory, 0x19dc6, 2) != 0
        || !matches(memory, 0x21692, 0x1a, "bfbdaf96e19e0c9e0fa936ffec431f6311392b62190d8a2d6b4a62456d49b353")
        || !matches(memory, 0x2218a, 0xc, "97f98cd7728571e412d33c3921276ff386990b8e1e4bf4da169671e1869e2181")
        || !matches(memory, 0x2280a, 0x40, "e3f0ee019cc54fe66d2567da54e834e24cd55635b6a0180b003b843f9fde3127")
        || !matches(memory, 0x326c8, 0x126, "889a13261327773abfa3582d25acc1e828605876f6755047f9bbc95d1b9772ce")
        || !matches(memory, 0x327ac, 0x42, "1117832df237f137b1a5be56bfc043f007473db1dde2bca1d0766695d7b67281")
        || !matches(memory, 0x38f7c, 0x5a, "23dead3665c87f408e1bd2a9d7d0a63da3e806cc4b7087de8344d7d020375275"))
        return fail("Bay selection lacks its owned mode-6 input or source");
    const auto address = 0x19e0aU + (slot - 1U) * 2U;
    const auto team = read(memory, address, 2);
    const auto planet = read(memory, 0x19d48, 1);
    const auto special = read(memory, 0x1c374, 2);
    const auto context = read(memory, 0x19d28, 4);
    const auto context_flags = context ? read(memory, *context + 2U, 1) : std::nullopt;
    if (!team || *team != 2 || !planet || !special || !context_flags
        || (*special == *team && (*context_flags & 3U) != 3U)
        || (read(memory, 0x197c2U + (*team - 1U) * 8U, 1).value_or(0) & 0xc0U) == 0)
        return fail("Bay selection requires the returned team and an empty active slot");
    using W = MemoryTransferElementWidth;
    const auto applied = memory.apply({"deuteros-amiga-bay-selection-" + std::to_string(button.generation)
        + "-" + std::to_string(button.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, address}, W::word, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dc6}, W::word, NativeRuntimeByteOrder::big_endian, *team},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197c2U + (*team - 1U) * 8U + 6U}, W::byte,
            NativeRuntimeByteOrder::big_endian, *planet},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x197c2U + (*team - 1U) * 8U + 7U}, W::byte,
            NativeRuntimeByteOrder::big_endian, 1}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = button.generation; out.host_event_count = button.host_event_count;
    out.slot = slot; out.team = *team; out.accepted = true;
    return out;
}

} // namespace eon

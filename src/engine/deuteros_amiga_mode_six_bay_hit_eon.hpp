#pragma once

#include "engine/deuteros_amiga_bay_selection_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaModeSixBayHitEon {
    bool accepted = false, selector_changed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    unsigned slot = 0;
    std::uint32_t stop_before_address = 0;
};

// $22668/$2280a resolve an occupied planetary bay. A changed selector
// stops at $22484 before the highlight service, which remains a separate
// operation. A button press must follow a completed highlight.
[[nodiscard]] inline DeuterosAmigaModeSixBayHitEon
advance_deuteros_amiga_mode_six_bay_hit(const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Disposition = DeuterosAmigaInputDeviceEonHostEventDisposition;
    DeuterosAmigaModeSixBayHitEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!graphics.generation || !input.accepted || input.checkpoint.generation != graphics.generation
        || (input.disposition != Disposition::wrote_rawmouse_state
            && input.disposition != Disposition::stopped_before_unknown_service
            && input.disposition != Disposition::callback_returned_without_queue)
        || !input.checkpoint.host_event_count || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion
        || event.repeated || event.mouse_x >= 320 || event.mouse_y >= 200
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0xff}
        || input.checkpoint.last_mouse_x != std::optional{event.mouse_x}
        || input.checkpoint.last_mouse_y != std::optional{event.mouse_y}
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || read(memory, 0x222b2, 4) != 0x21692 || read(memory, 0x3187c, 4) != 0x21692
        || read(memory, 0x22d34, 2) != 6 || (read(memory, 0x1ffd4, 2).value_or(3U) & 3U)
        || read(memory, 0x1ffca, 2) != 0 || read(memory, 0x1ffcc, 2) != 638
        || read(memory, 0x1ffd0, 2) != 9 || read(memory, 0x1ffd2, 2) != 198
        || !matches(memory, 0x20190, 0x30, "7533ab66e52ca9b7aa7006b86f2cc52aa8f3401fcd1c311f905a038f960ac7a4")
        || !matches(memory, 0x21692, 0x1a, "bfbdaf96e19e0c9e0fa936ffec431f6311392b62190d8a2d6b4a62456d49b353")
        || !matches(memory, 0x2218a, 12, "97f98cd7728571e412d33c3921276ff386990b8e1e4bf4da169671e1869e2181")
        || !matches(memory, 0x225ce, 0x100, "1179f671ee359ee63b22063731a79671276046181ba55f5a88653216f0a0e109")
        || !matches(memory, 0x226ca, 0x96, "32c37ced24d2ba2d3b216c661b31741ab63d431cfcccec185aaa9ad138aae3d1")
        || !matches(memory, 0x2280a, 0x40, "e3f0ee019cc54fe66d2567da54e834e24cd55635b6a0180b003b843f9fde3127"))
        return fail("Mode-6 bay motion lacks its owned input, map or source");
    const auto x = static_cast<std::uint16_t>(event.mouse_x * 2U + 16U);
    const auto y = static_cast<std::uint16_t>(event.mouse_y + 6U);
    const auto slot = deuteros_amiga_bay_slot(x, y);
    if (!slot) return fail("Mode-6 motion is outside the planetary bays");
    const auto team = read(memory, 0x19e0aU + (slot - 1U) * 2U, 2);
    if (!team || !*team || *team > 2 || !(read(memory, 0x197c2U + (*team - 1U) * 8U, 1).value_or(0) & 0xc0U)
        || read(memory, 0x19d2c, 4) != 0x19e0a || read(memory, 0x21388, 4) != 0x326c8)
        return fail("Mode-6 motion is outside the admitted occupied bay");
    const auto prior = read(memory, 0x22292, 4), mode = read(memory, 0x3f77e, 2);
    if (!prior || !mode) return fail("Mode-6 selector state is unowned");
    out.selector_changed = *prior != 0xae;
    NativeRuntimeEffectBatch effects{"deuteros-mode-six-bay-hit-" + std::to_string(graphics.generation)
        + "-" + std::to_string(input.checkpoint.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    using W = MemoryTransferElementWidth;
    add(0x1ffc8, W::word, x); add(0x1ffce, W::word, y); add(0x3f77c, W::word, *mode);
    add(0x222a0, W::word, slot); add(0x222be, W::byte, 0); add(0x2229e, W::word, 54);
    if (out.selector_changed) add(0x22292, W::longword, 0xae);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = graphics.generation; out.host_event_count = input.checkpoint.host_event_count;
    out.slot = slot; out.stop_before_address = out.selector_changed ? 0x22484 : 0x226be;
    out.accepted = true;
    return out;
}

} // namespace eon

#pragma once

#include "engine/deuteros_amiga_automatic_research_training_caller_eon.hpp"

#include <cassert>
#include <tuple>

namespace eon::test {
inline void check_deuteros_amiga_released_training_call(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto put_state = [](NativeRuntimeMemory& memory, const std::string& id,
        std::initializer_list<std::tuple<std::uint32_t, Width, std::uint32_t>> cells) {
        NativeRuntimeEffectBatch batch{id, true, {}};
        for (const auto& [at, width, value] : cells)
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value});
        assert(memory.apply(batch).accepted);
    };
    auto memory = original;
    put_state(memory, "released-training-fixture", {
        {0x1ffd4, Width::word, 0}, {0x20291, Width::byte, 1}, {0x202bc, Width::word, 1},
        {0x1c397, Width::byte, 0}, {0x19d5a, Width::word, 0},
        {0x19d64, Width::word, 0}, {0x19dfc, Width::word, 0}});
    DeuterosAmigaActionButtonEonCheckpoint button;
    button.generation = 1; button.host_event_count = 3; button.eon_applied = true;
    button.initial_time_called = true; button.phase = DeuterosAmigaActionButtonPhase::waiting_release;
    button.stop_before_address = 0x23f96; button.input_word = 1;
    button.saved_word = static_cast<std::uint16_t>(*read(memory, 0x23f5e, 2));
    DeuterosAmigaInputDeviceEonHostEvent event;
    event.kind = DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up; event.mouse_button = 1;
    DeuterosAmigaInputDeviceEonResult device;
    device.accepted = true;
    device.disposition = DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state;
    device.checkpoint.generation = 1; device.checkpoint.host_event_count = 4;
    device.checkpoint.last_event_code = 0xe8;
    const auto call = begin_deuteros_released_training_call(button, event, device, memory);
    assert(call.accepted);
    auto repeated = event; repeated.repeated = true;
    auto stale = device; stale.checkpoint.host_event_count = 3;
    assert(!begin_deuteros_released_training_call(button, repeated, device, memory).accepted);
    assert(!begin_deuteros_released_training_call(button, event, stale, memory).accepted);
    auto held = memory;
    assert(!deuteros_idle_first_training_detail::advance(1, 4, held).accepted);
    const auto idle = advance_deuteros_released_training_queue(call, memory);
    assert(idle.accepted && idle.stop_before_address == 0x22f28);
    assert(make_deuteros_research_training_caller(idle, call).accepted);

    // Held clock pulses and released host events can share a numeric count.
    // Preserve both batches and reject replay of each actual release.
    auto collision = original;
    put_state(collision, "released-scope-fixture", {
        {0x1ffd4, Width::word, 1}, {0x20291, Width::byte, 1}, {0x202bc, Width::word, 1},
        {0x1c397, Width::byte, 0}, {0x19d5a, Width::word, 0},
        {0x19d64, Width::word, 0}, {0x19dfc, Width::word, 0}});
    assert(deuteros_idle_first_training_detail::advance(1, 4, collision).accepted);
    put_state(collision, "released-scope-up", {{0x1ffd4, Width::word, 0}});
    const NativeRuntimeEffectBatch probe{"released-scope-probe", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4},
        Width::word, NativeRuntimeByteOrder::big_endian, 0}}};
    {
        const NativeRuntimeEffectScope scope("deuteros-released-turn-1-4");
        assert(advance_deuteros_released_training_queue(call, collision).accepted);
        assert(collision.apply(probe).accepted);
        const auto revision = collision.revision();
        assert(!advance_deuteros_released_training_queue(call, collision).accepted);
        assert(collision.revision() == revision);
    }
    assert(collision.apply(probe).accepted);
    auto next_device = device;
    next_device.checkpoint.host_event_count = 5;
    const auto next_call = begin_deuteros_released_training_call(button, event, next_device, collision);
    assert(next_call.accepted);
    {
        const NativeRuntimeEffectScope scope("deuteros-released-turn-1-5");
        assert(advance_deuteros_released_training_queue(next_call, collision).accepted);
        assert(!advance_deuteros_released_training_queue(next_call, collision).accepted);
    }
    {
        const NativeRuntimeEffectScope scope("deuteros-released-turn-1-4");
        assert(!advance_deuteros_released_training_queue(call, collision).accepted);
    }

    auto active = original;
    put_state(active, "released-training-active", {
        {0x1ffd4, Width::word, 0}, {0x20291, Width::byte, 1}, {0x202bc, Width::word, 1},
        {0x1c397, Width::byte, 0}, {0x19d5a, Width::word, 5},
        {0x19d64, Width::word, 3}, {0x19dfc, Width::word, 0}});
    const auto queue = advance_deuteros_released_training_queue(call, active);
    assert(queue.accepted && queue.remaining == 2 && read(active, 0x19d64, 2) == 2);

    auto expiry = original;
    put_state(expiry, "released-training-expiry", {
        {0x1ffd4, Width::word, 0}, {0x20291, Width::byte, 1}, {0x202bc, Width::word, 1},
        {0x1c397, Width::byte, 1}, {0x3940a, Width::word, 5},
        {0x19d5a, Width::word, 0}, {0x19d64, Width::word, 0}, {0x19dfc, Width::word, 0},
        {0x3f752, Width::byte, 0}, {0x1c396, Width::byte, 0}, {0x3f7fa, Width::longword, 0},
        {0x410d8, Width::longword, 0x50000}, {0x42086, Width::longword, 0x22748},
        {0x20a28, Width::word, 0x35}, {0x20a2a, Width::word, 0x330}});
    const auto expiry_call = begin_deuteros_released_training_call(button, event, device, expiry);
    assert(expiry_call.accepted);
    const auto delivery = advance_deuteros_released_expiry_delivery(expiry_call, expiry);
    assert(delivery.accepted && delivery.stop_before_address == 0x36498);
    const auto countdown = advance_deuteros_turn_countdown_expiry(delivery, expiry);
    assert(countdown.accepted);
    const auto graphics = advance_deuteros_turn_expiry_graphics(countdown, expiry);
    assert(graphics.accepted);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    const auto draw = advance_deuteros_turn_expiry_draw(graphics, display, expiry);
    assert(draw.accepted);
    const auto first = advance_deuteros_released_expiry_training_queue(expiry_call, draw, display, expiry);
    assert(first.accepted && first.stop_before_address == 0x22f28);
    auto forged = draw; --forged.copied_bytes;
    const auto revision = expiry.revision();
    assert(!advance_deuteros_released_expiry_training_queue(expiry_call, forged, display, expiry).accepted
        && expiry.revision() == revision);
}
} // namespace eon::test

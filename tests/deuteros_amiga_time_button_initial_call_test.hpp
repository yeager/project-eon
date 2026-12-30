#pragma once

#include "engine/deuteros_amiga_second_training_queue_eon.hpp"
#include "engine/deuteros_amiga_automatic_research_training_caller_eon.hpp"


#include "engine/deuteros_amiga_idle_first_training_queue_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_time_button_initial_call(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::uint32_t at,
                        MemoryTransferElementWidth width, std::uint32_t value) {
        assert(target.apply({"initial-time-fixture-" + std::to_string(at) + "-" + std::to_string(value), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    using Width = MemoryTransferElementWidth;
    set(memory, 0x20291, Width::byte, 1);
    set(memory, 0x1ffd4, Width::word, 1);
    set(memory, 0x202bc, Width::word, 1);
    set(memory, 0x23f5e, Width::word, 2);
    set(memory, 0x2027c, Width::word, 17);
    set(memory, 0x1c397, Width::byte, 0);
    set(memory, 0x19d5a, Width::word, 0);
    DeuterosAmigaCallbackActionPlanarEonCheckpoint planar;
    planar.generation = 1; planar.host_event_count = 3; planar.eon_applied = true;
    planar.stop_before_address = 0x23f78; planar.prior_word = 2; planar.next_word = 1;
    auto damaged = memory;
    set(damaged, 0x23f78, Width::byte, *read(damaged, 0x23f78, 1) ^ 1U);
    const auto checksum = damaged.checksum();
    assert(!begin_deuteros_amiga_time_button_initial_call(planar, damaged).accepted
        && damaged.checksum() == checksum);
    auto no_pending = memory;
    set(no_pending, 0x20291, Width::byte, 0);
    assert(!begin_deuteros_amiga_time_button_initial_call(planar, no_pending).accepted);
    const auto call = begin_deuteros_amiga_time_button_initial_call(planar, memory);
    assert(call.accepted && call.stop_before_address == 0x23ca8
        && read(memory, 0x20276, 2) == 17 && read(memory, 0x2027c, 2) == 0x38
        && read(memory, 0x2027e, 2) == 0x3c && read(memory, 0x20280, 4) == 0x64);
    const auto waiting = retain_deuteros_amiga_time_button_wait(call, planar, memory);
    assert(waiting.accepted && waiting.checkpoint.stop_before_address == 0x23f96
        && waiting.checkpoint.phase == DeuterosAmigaActionButtonPhase::waiting_release);
    auto released_memory = memory;
    set(released_memory, 0x1ffd4, Width::word, 0);
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    const auto released = advance_deuteros_amiga_action_button_wait(
        waiting.checkpoint, 4, graphics, released_memory);
    assert(released.accepted && released.checkpoint.phase == DeuterosAmigaActionButtonPhase::waiting_press);
    auto active_memory = memory;
    set(active_memory, 0x19d5a, Width::word, 2);
    set(active_memory, 0x19d64, Width::word, 3);
    const auto active = advance_deuteros_active_training_queue(call, active_memory);
    assert(active.accepted && active.stop_before_address == 0x22f28
        && read(active_memory, 0x19d64, 2) == 2);
    auto delivered_memory = memory;
    const auto delivery = advance_deuteros_amiga_initial_time_turn_delivery(call, delivered_memory);
    assert(delivery.accepted && delivery.stop_before_address == 0x23cda);
    const auto caller=make_deuteros_research_training_caller(delivery);
    assert(deuteros_research_training_caller_valid(caller));
    auto invalid=delivery;
    invalid.stop_before_address=0x36498;
    assert(!make_deuteros_research_training_caller(invalid).accepted);
    auto detached=caller;
    ++detached.caller_event;
    assert(!deuteros_research_training_caller_valid(detached));
    auto invalid_delivery=delivery;
    invalid_delivery.stop_before_address=0x36498;
    const auto revision=delivered_memory.revision();
    assert(!advance_deuteros_second_training_queue(invalid_delivery,delivered_memory).accepted
        && delivered_memory.revision()==revision);
    const auto countdown=read(delivered_memory,0x1c397,1);
    const auto second=advance_deuteros_second_training_queue(delivery,delivered_memory);
    assert(second.accepted && second.stop_before_address==0x22fc0
        && read(delivered_memory,0x1c397,1)==countdown);
    const auto queue = advance_deuteros_idle_first_training_queue(call, memory);
    assert(queue.accepted && queue.stop_before_address == 0x22f28);

    // The first click can precede rollover. A later real release may use
    // the observed next-status scan, without claiming an initial time call.
    auto held = original;
    set(held, 0x20291, Width::byte, 0);
    set(held, 0x1c396, Width::byte, 0);
    set(held, 0x1ffd4, Width::word, 1);
    set(held, 0x202bc, Width::word, 1);
    set(held, 0x23f5e, Width::word, planar.prior_word);
    set(held, 0x1bf30, Width::byte, 0xff);
    const auto held_wait = begin_deuteros_amiga_action_button_wait(planar, held);
    assert(held_wait.accepted && !held_wait.checkpoint.initial_time_called
        && held_wait.checkpoint.initial_status_scan_counter == 0xff);
    set(held, 0x20291, Width::byte, 1);
    set(held, 0x1ffd4, Width::word, 0);
    auto stale = held;
    assert(!advance_deuteros_amiga_action_button_wait(held_wait.checkpoint, 4, graphics, stale).accepted);
    set(held, 0x1bf30, Width::byte, 1);
    const auto held_release = advance_deuteros_amiga_action_button_wait(held_wait.checkpoint, 4, graphics, held);
    assert(held_release.accepted && !held_release.checkpoint.initial_time_called
        && held_release.checkpoint.phase == DeuterosAmigaActionButtonPhase::waiting_press
        && read(held, 0x20291, 1) == 1);
    // The following press restores the button graphic without testing the
    // pending flag. Stage only the destination bytes required by the blit.
    graphics.display_base = 0x90000;
    set(held, 0x410d8, Width::longword, graphics.display_base);
    set(held, 0x42086, Width::longword, 0x22748);
    const auto pair = read(held, 0x20a14, 4);
    assert(pair);
    const auto d1 = *pair & 0xffffU;
    const auto offset = (d1 >> 8U) + (d1 & 0xffU) * 0x28U;
    NativeRuntimeEffectBatch display{"held-scan-test-display", true, {}};
    for (unsigned row = 0; row < 16; ++row)
        for (unsigned column = 0; column < 3; ++column)
            for (unsigned plane = 0; plane < 4; ++plane)
                display.effects.push_back({display.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt,
                        graphics.display_base + offset + row * 0x28U + column + plane * 0x1f40U},
                    Width::byte, NativeRuntimeByteOrder::big_endian, 0});
    assert(held.apply(display).accepted);
    assert(held.apply({"held-scan-test-press", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4}, Width::word,
        NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    auto stale_press = held;
    set(stale_press, 0x1bf30, Width::byte, 2);
    assert(!advance_deuteros_amiga_action_button_wait(held_release.checkpoint, 5, graphics, stale_press).accepted);
    const auto held_press = advance_deuteros_amiga_action_button_wait(held_release.checkpoint, 5, graphics, held);
    assert(held_press.accepted && held_press.checkpoint.phase == DeuterosAmigaActionButtonPhase::restored
        && held_press.checkpoint.restored_planar && read(held, 0x20291, 1) == 1
        && read(held, 0x202bc, 2) == planar.prior_word);
    auto damaged_held = original;
    set(damaged_held, 0x20291, Width::byte, 1);
    set(damaged_held, 0x1ffd4, Width::word, 0);
    set(damaged_held, 0x202bc, Width::word, 1);
    set(damaged_held, 0x23f5e, Width::word, planar.prior_word);
    set(damaged_held, 0x1bf30, Width::byte, 1);
    set(damaged_held, 0x23f78, Width::byte, *read(damaged_held, 0x23f78, 1) ^ 1U);
    assert(!advance_deuteros_amiga_action_button_wait(held_wait.checkpoint, 4, graphics, damaged_held).accepted);
}
} // namespace eon::test

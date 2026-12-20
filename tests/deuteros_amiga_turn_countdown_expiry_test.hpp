#pragma once

#include "engine/deuteros_amiga_turn_countdown_expiry_eon.hpp"
#include "engine/deuteros_amiga_turn_expiry_graphics_eon.hpp"
#include "engine/deuteros_amiga_time_button_initial_call_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_turn_countdown_expiry(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"turn-countdown-expiry-fixture", true, {}};
    const auto add = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x20291, Width::byte, 1); add(0x1ffd4, Width::word, 1);
    add(0x202bc, Width::word, 1); add(0x23f5e, Width::word, 2);
    add(0x2027c, Width::word, 17); add(0x1c397, Width::byte, 1);
    add(0x3940a, Width::word, 2); add(0x1c396, Width::byte, 1);
    for (unsigned i = 0; i < 10; ++i) add(0x1c13c + i * 4U, Width::longword, 0x12345678);
    assert(memory.apply(setup).accepted);
    DeuterosAmigaCallbackActionPlanarEonCheckpoint planar;
    planar.generation = 1; planar.host_event_count = 3; planar.eon_applied = true;
    planar.stop_before_address = 0x23f78; planar.prior_word = 2; planar.next_word = 1;
    const auto call = begin_deuteros_amiga_time_button_initial_call(planar, memory);
    const auto delivery = advance_deuteros_amiga_initial_time_turn_delivery(call, memory);
    assert(delivery.accepted && delivery.stop_before_address == 0x36498 && read(memory, 0x3940a, 2) == 1);
    auto damaged = memory;
    const auto byte = read(damaged, 0x36498, 1);
    assert(byte && damaged.apply({"turn-countdown-expiry-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x36498}, Width::byte,
        NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}}).accepted);
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_turn_countdown_expiry(delivery, damaged).accepted && damaged.checksum() == checksum);
    const auto expiry = advance_deuteros_turn_countdown_expiry(delivery, memory);
    assert(expiry.accepted && expiry.eon_applied && !expiry.original_execution_observed
        && expiry.stop_before_address == 0x3fbf8 && expiry.draw_value == 0 && expiry.draw_detail == 8);
    for (unsigned i = 0; i < 10; ++i) assert(read(memory, 0x1c13c + i * 4U, 4) == 0);
    assert(read(memory, 0x1c396, 1) == 0 && read(memory, 0x3940a, 2) == 1);
    auto indirect = memory;
    assert(indirect.apply({"turn-expiry-indirect-row", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7fa}, Width::longword,
        NativeRuntimeByteOrder::big_endian, 0x80000000U}}}).accepted);
    const auto revision = indirect.revision();
    assert(!advance_deuteros_turn_expiry_graphics(expiry, indirect).accepted && indirect.revision() == revision);
    const auto row = memory.read_linear_range(0x3f7fa, 14);
    const auto flags = read(memory, 0x3f7be, 2);
    const auto draw = read(memory, 0x20a28, 2), detail = read(memory, 0x20a2a, 2);
    assert(row && flags && draw && detail);
    const auto graphics = advance_deuteros_turn_expiry_graphics(expiry, memory);
    assert(graphics.accepted && graphics.eon_applied && !graphics.original_execution_observed
        && graphics.stop_before_address == 0x41a68 && graphics.draw_value == *draw && graphics.draw_detail == *detail);
    assert(memory.read_linear_range(0x3f7ec, 14) == row && read(memory, 0x3f7be, 2) == (*flags | 8U));
}
} // namespace eon::test

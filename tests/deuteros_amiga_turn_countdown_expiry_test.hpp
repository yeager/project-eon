#pragma once

#include "engine/deuteros_amiga_turn_countdown_expiry_eon.hpp"
#include "engine/deuteros_amiga_turn_expiry_training_entry_eon.hpp"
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
    add(0x410d8, Width::longword, 0x50000);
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
    const auto draw_value = read(memory, 0x20a28, 2), detail = read(memory, 0x20a2a, 2);
    assert(row && flags && draw_value && detail);
    const auto graphics = advance_deuteros_turn_expiry_graphics(expiry, memory);
    assert(graphics.accepted && graphics.eon_applied && !graphics.original_execution_observed
        && graphics.stop_before_address == 0x41a68 && graphics.draw_value == *draw_value && graphics.draw_detail == *detail);
    assert(memory.read_linear_range(0x3f7ec, 14) == row && read(memory, 0x3f7be, 2) == (*flags | 8U));
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    const auto source = 0x422faU + 0x22748U + 4U + (0x35U / 9U) * 0x700U + (0x35U % 9U) * 12U;
    const auto draw = advance_deuteros_turn_expiry_draw(graphics, display, memory);
    assert(draw.accepted && draw.eon_copied && !draw.original_execution_observed
        && draw.source == source && draw.destination == 0x50783 && draw.copied_bytes == 192
        && draw.stop_before_address == 0x23cd6);
    for (unsigned y = 0; y < 16; ++y)
        for (unsigned x = 0; x < 3; ++x)
            for (unsigned plane = 0; plane < 4; ++plane)
                assert(read(memory, draw.destination + y * 0x28U + x + plane * 0x1f40U, 1)
                    == read(memory, source + y * 0x70U + x * 4U + plane, 1));
    auto invalid_draw = graphics;
    ++invalid_draw.draw_value;
    const auto draw_revision = memory.revision();
    assert(!advance_deuteros_turn_expiry_draw(invalid_draw, display, memory).accepted
        && memory.revision() == draw_revision);
    assert(memory.apply({"turn-expiry-idle-training", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d5a}, Width::word,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    auto invalid_entry = draw;
    ++invalid_entry.generation;
    const auto entry_revision = memory.revision();
    assert(!advance_deuteros_turn_expiry_training_entry(invalid_entry, display, memory).accepted
        && memory.revision() == entry_revision);
    const auto queue = advance_deuteros_turn_expiry_training_entry(draw, display, memory);
    assert(queue.accepted && queue.stop_before_address == 0x22f28
        && read(memory, 0x1c397, 1) == 0 && read(memory, 0x19d64, 2) == 0);
}
} // namespace eon::test

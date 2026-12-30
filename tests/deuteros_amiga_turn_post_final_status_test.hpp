#pragma once

#include "engine/deuteros_amiga_turn_post_final_status_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_streams_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_ship_expiry_eon.hpp"
#include "deuteros_amiga_turn_post_timer_ship_gate_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_dispatch_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_group_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_counter_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_group_reset_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_mapping_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_remove_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_remove_queue_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_remove_display_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_remove_scan_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_remove_scan_return_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_status_scan_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_status_nested_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_status_finish_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_reinitialize_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_reinitialize_fields_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_reinitialize_return_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_timer_init_test.hpp"
#include "deuteros_amiga_turn_post_timer_ship_timer_resume_test.hpp"
#include "deuteros_amiga_post_timer_empty_bitmap_test.hpp"
#include "deuteros_amiga_post_timer_empty_bitmap_graphics_test.hpp"
#include "deuteros_amiga_post_timer_empty_bitmap_draw_test.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_final_status(const NativeRuntimeMemory& original,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics) {
    check_deuteros_post_timer_ship_gate(original);
    check_deuteros_post_ship_dispatch(original);
    check_deuteros_post_ship_group(original);
    check_deuteros_post_ship_counter(original);
    check_deuteros_post_ship_group_reset(original);
    check_deuteros_post_ship_mapping(original);
    check_deuteros_post_ship_remove(original);
    check_deuteros_post_ship_remove_queue(original);
    check_deuteros_post_ship_remove_display(original);
    check_deuteros_post_ship_remove_scan(original);
    check_deuteros_post_ship_remove_scan_return(original);
    check_deuteros_post_ship_status_scan(original);
    check_deuteros_post_ship_status_nested(original);
    check_deuteros_post_ship_status_finish(original);
    check_deuteros_post_ship_reinitialize(original);
    check_deuteros_post_ship_reinitialize_fields(original);
    check_deuteros_post_ship_reinitialize_return(original);
    check_deuteros_post_ship_timer_init(original);
    check_deuteros_post_ship_timer_resume(original);
    check_deuteros_post_timer_empty_bitmap(original);
    check_deuteros_post_timer_empty_bitmap_graphics(original);
    check_deuteros_post_timer_empty_bitmap_draw(original, graphics);
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    {
        auto timers = original;
        const auto write = [&](unsigned at, Width width, unsigned value) {
            assert(timers.apply({"post-timer-test-" + std::to_string(timers.revision()), true,
                {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                    NativeRuntimeByteOrder::big_endian, value}}}).accepted);
        };
        write(0x1c38f, Width::byte, 3);
        for (unsigned i = 0; i < 9; ++i) write(0x1c282 + 2 * i, Width::word, 5);
        DeuterosTurnPostFinalStatusEon caller;
        caller.accepted = true; caller.stop_before_address = 0x38cc8;
        const auto result = advance_deuteros_post_timer(caller, timers);
        assert(result.accepted && result.stop_before_address == 0x38cfe);
        assert(read(timers, 0x1c282, 2) == 4 && read(timers, 0x1c288, 2) == 5);
        write(0x1c282, Width::word, 1);
        const auto expiry = advance_deuteros_post_timer(caller, timers);
        assert(expiry.accepted && expiry.index == 0 && expiry.stop_before_address == 0x38d16);
        write(0x1c270, Width::word, 0);
        write(0x1965a, Width::byte, 0);
        auto expired = timers;
        const auto cleared = advance_deuteros_post_timer_empty_expiry(expiry, expired);
        assert(cleared.accepted && cleared.stop_before_address == 0x38e16
            && read(expired, 0x1c282, 2) == 0);
        const auto resumed = resume_deuteros_post_timer_empty_expiry(cleared, expired);
        assert(resumed.accepted && resumed.stop_before_address == 0x38cfe
            && read(expired, 0x1c282, 2) == 0 && read(expired, 0x1c284, 2) == 3);
        write(0x1965a, Width::byte, 1);
        const auto revision = timers.revision();
        assert(!advance_deuteros_post_timer_empty_expiry(expiry, timers).accepted
            && timers.revision() == revision);
        write(0x13810 + 0xee, Width::byte, 5);
        auto ship_expiry = timers;
        const auto ship_return = advance_deuteros_post_timer_ship_expiry(expiry, ship_expiry);
        assert(ship_return.accepted && ship_return.stop_before_address == 0x38e16
            && read(ship_expiry, 0x1c282, 2) == 0);
        write(0x13810 + 0xee, Width::byte, 8);
        assert(!advance_deuteros_post_timer_ship_expiry(expiry, timers).accepted);
        write(0x1c282, Width::word, 0x8005);
        const auto active = advance_deuteros_post_timer(caller, timers);
        assert(active.accepted && active.stop_before_address == 0x38e18);
        const auto printed = advance_deuteros_post_timer_active(active, timers);
        assert(printed.accepted && printed.stop_before_address == 0x38e20
            && read(timers, 0x1c282, 2) == 0x8004);
        auto stream_memory = timers;
        const auto stream_write = [&](unsigned at, Width width, unsigned value) {
            assert(stream_memory.apply({"post-stream-test-" + std::to_string(stream_memory.revision()), true,
                {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                    NativeRuntimeByteOrder::big_endian, value}}}).accepted);
        };
        stream_write(0x1f97c, Width::longword, 0x30000);
        stream_write(0x302c0, Width::word, 0x400);
        stream_write(0x30400, Width::word, 0x4142);
        stream_write(0x30402, Width::byte, 0);
        stream_write(0x1c270, Width::word, 0);
        unsigned packed_nibble = 0;
        for (unsigned i = 2; i < 16; ++i) {
            const auto glyph = read(stream_memory, 0x1fede + i, 1);
            if (glyph && *glyph >= 0x40 && *glyph <= 0x7e) { packed_nibble = i; break; }
        }
        assert(packed_nibble);
        stream_write(0x1e9da, Width::byte, packed_nibble << 4);
        const auto streams = resolve_deuteros_post_timer_streams(printed, stream_memory);
        if (!streams.accepted) throw std::runtime_error(streams.error);
        assert(streams.accepted && streams.first == 0x30400 && streams.first_count == 2
            && streams.first_glyphs[0] == 'A' && streams.packed == 0x1e9da);
        DeuterosAmigaGraphicsEonCheckpoint graphics;
        graphics.generation = 1; graphics.display_base = 0x60000; graphics.display_byte_count = 0x7d00;
        NativeRuntimeEffectBatch pixels{"post-timer-test-pixels", true, {}};
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned row = 0; row < 8; ++row)
                for (unsigned col = 0; col < 2 + streams.glyph_count; ++col)
                    pixels.effects.push_back({pixels.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::linear, std::nullopt,
                            graphics.display_base + plane * 0x1f40U + row * 0x28U + col},
                        Width::byte, NativeRuntimeByteOrder::big_endian, 0});
        assert(stream_memory.apply(pixels).accepted);
        stream_write(0x1f168, Width::longword, graphics.display_base);
        stream_write(0x1f974, Width::longword, graphics.display_base);
        stream_write(0x1f98e, Width::byte, 0);
        stream_write(0x1f99c, Width::longword, 0x1f46e);
        stream_write(0x1f9a0, Width::longword, 1);
        stream_write(0x1f96c, Width::longword, 0x1f964);
        stream_write(0x1f970, Width::longword, 0x1f8ec);
        const auto font_row = read(stream_memory, 0x1f46e + ('A' - 0x20) * 8, 1);
        const auto bg = read(stream_memory, 0x1f8ec + 1, 1);
        const auto fg = read(stream_memory, 0x1f964 + 1, 1);
        assert(font_row && bg && fg);
        const auto rendered = render_deuteros_post_timer_streams(printed, graphics, stream_memory);
        if (!rendered.accepted) throw std::runtime_error(rendered.error);
        assert(rendered.accepted && rendered.cursor_after == graphics.display_base + 2 + streams.glyph_count
            && read(stream_memory, 0x1f974, 4) == rendered.cursor_after);
        assert(read(stream_memory, graphics.display_base, 1)
            == static_cast<std::uint8_t>((*bg & ~*font_row) | (*fg & *font_row)));
        assert(resume_deuteros_post_timer_rendered(rendered, stream_memory).accepted);
        stream_write(0x30400, Width::byte, 0x10);
        assert(!resolve_deuteros_post_timer_streams(printed, stream_memory).accepted);
        write(0x1c282, Width::word, 0x8001);
        write(0x1965a, Width::byte, 0);
        const auto active_last = advance_deuteros_post_timer(caller, timers);
        const auto active_expiry = advance_deuteros_post_timer_active(active_last, timers);
        assert(active_expiry.accepted && active_expiry.stop_before_address == 0x38e4a);
        const auto active_cleared = advance_deuteros_post_timer_active_empty_expiry(active_expiry, timers);
        assert(active_cleared.accepted && active_cleared.stop_before_address == 0x38e16
            && read(timers, 0x1c282, 2) == 0);
        assert(resume_deuteros_post_timer_empty_expiry(active_cleared, timers).accepted);
    }
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    for (unsigned i = 0; i < 16; ++i)
        set(memory, "post-final-kind-" + std::to_string(i), 0x1bc69U + i * 0x22U, Width::byte, 0);
    set(memory, "post-final-first", 0x1a354, Width::word, 0);
    set(memory, "post-final-counter", 0x1bf32, Width::word, 0);
    set(memory, "post-final-pointer", 0x21130, Width::longword, 0);
    set(memory, "post-final-flag", 0x1c372, Width::byte, 0);
    set(memory, "post-final-busy", 0x38cba, Width::byte, 0);
    set(memory, "post-final-delay", 0x1c392, Width::byte, 1);
    DeuterosTurnFinalStatusScanEon scan;
    scan.accepted = true; scan.index = 16; scan.record_address = 0x1be86; scan.stop_before_address = 0x23af6;
    auto active = memory;
    set(active, "post-final-active", 0x1a354, Width::word, 15);
    set(active, "post-final-phase", 0x36848, Width::byte, 1);
    set(active, "post-final-earth-input-a", 0x19d90, Width::word, 2);
    set(active, "post-final-earth-input-b", 0x19d94, Width::word, 2);
    set(active, "post-final-earth-stock", 0x19da2, Width::word, 0);
    const auto boundary = advance_deuteros_turn_post_final_status(scan, active);
    assert(boundary.accepted && boundary.stop_before_address == 0x35e02
        && read(active, 0x36848, 1) == 2 && read(active, 0x19da2, 2) == 3
        && read(active, 0x19d90, 2) == 0 && read(active, 0x19d94, 2) == 0);
    auto damaged_production = memory;
    set(damaged_production, "post-final-damaged-production", 0x1a354, Width::word, 15);
    set(damaged_production, "post-final-damaged-production-code", 0x36858, Width::byte,
        *read(damaged_production, 0x36858, 1) ^ 1U);
    const auto revision = damaged_production.revision();
    assert(!advance_deuteros_turn_post_final_status(scan, damaged_production).accepted
        && damaged_production.revision() == revision);
    const auto continued = advance_deuteros_turn_post_final_status(scan, memory);
    assert(continued.accepted && continued.stop_before_address == 0x35e02
        && read(memory, 0x1c392, 1) == 0 && read(memory, 0x21130, 4) == 0);
    auto suffix_only = memory;
    set(suffix_only, "post-suffix-phase", 0x36848, Width::byte, 17);
    set(suffix_only, "post-suffix-timer", 0x1c282, Width::word, 5);
    const auto suffix = resume_deuteros_turn_post_timer_suffix(suffix_only);
    assert(suffix.accepted && read(suffix_only, 0x36848, 1) == 17
        && read(suffix_only, 0x1c282, 2) == 5);
    auto stale = memory;
    set(stale, "post-final-stale", 0x1bc69, Width::byte, 1);
    assert(!advance_deuteros_turn_post_final_status(scan, stale).accepted);
    auto damaged = memory;
    set(damaged, "post-final-damaged", 0x23d02, Width::byte, *read(damaged, 0x23d02, 1) ^ 1U);
    assert(!advance_deuteros_turn_post_final_status(scan, damaged).accepted);
}
} // namespace eon::test

#pragma once

#include "engine/deuteros_amiga_news_wait_input_eon.hpp"
#include "deuteros_amiga_news_wait_packed_test.hpp"
#include "deuteros_amiga_news_wait_dispatch_test.hpp"

#include <cassert>
#include <stdexcept>

// Exercise the two source branches against a copy of the owned News
// image. Input and cache values are explicit Eon test conditions.
inline void test_deuteros_amiga_news_wait_input(
    const eon::DeuterosAmigaNewsWaitBlitEonResult& wait,
    const eon::DeuterosAmigaTitleHitSelectionOutcome& selection,
    const eon::DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const eon::DeuterosAmigaNewsPostPlanarEonResult& clear,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    auto next = memory;
    using Width = MemoryTransferElementWidth;
    NativeRuntimeEffectBatch setup{"test-deuteros-news-wait-input-state", true, {}};
    const auto put = [&setup](std::uint32_t address, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    put(0x222be, Width::byte, 0);
    put(0x1be86, Width::byte, 9);
    put(0x19d48, Width::byte, 0);
    put(0x19d1a, Width::byte, 0);
    put(0x1be88, Width::longword, 0x80000000);
    put(0x1be8c, Width::longword, 0xf1);
    put(0x1ee16, Width::byte, 0);
    put(0x1ffd8, Width::byte, 1);
    put(0x1ffd9, Width::byte, 1);
    put(0x1ffd4, Width::word, 1);
    const auto applied = next.apply(setup);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = wait.generation;
    const auto returned = advance_deuteros_amiga_news_wait_return(wait, selection, dispatch, next);
    if (!returned.accepted) throw std::runtime_error(returned.error);
    assert(returned.stop_before_address == 0x22398);
    const auto mode = advance_deuteros_amiga_news_wait_mode(returned, graphics, next);
    if (!mode.accepted) throw std::runtime_error(mode.error);
    assert(!mode.cache_updated && mode.stop_before_address == 0x2239e);
    auto changed = next;
    assert(changed.apply({"test-deuteros-news-wait-mode-change", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c}, Width::longword,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto changed_mode = advance_deuteros_amiga_news_wait_mode(returned, graphics, changed);
    assert(changed_mode.accepted && changed_mode.cache_updated && changed_mode.stop_before_address == 0x1fb9a);
    const auto display = deuteros_action_button_detail::read(changed, 0x1f168, 4);
    assert(display);
    graphics.display_base = *display;
    const auto stream = advance_deuteros_amiga_news_wait_stream(changed_mode, graphics, 1, changed);
    if (!stream.accepted) throw std::runtime_error("Deuteros News wait stream: " + stream.error);
    assert(stream.checkpoint.stream_address == changed_mode.stream_target
        && stream.checkpoint.stop_before_address == 0x1ff08);
    test_deuteros_amiga_news_wait_packed(changed_mode, stream, clear, graphics, changed);
    const auto held = advance_deuteros_amiga_news_wait_input(mode, std::nullopt, 1, next);
    if (!held.accepted) throw std::runtime_error(held.error);
    assert(held.waiting_for_release && held.stop_before_address == 0x1f3ea);
    assert(next.apply({"test-deuteros-news-wait-input-release", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4}, Width::word,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    assert(!advance_deuteros_amiga_news_wait_input(mode, held, 1, next).accepted);
    auto inactive_sprite = next;
    assert(inactive_sprite.apply({"test-news-wait-inactive-sprite", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd8}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto inactive_checksum = inactive_sprite.checksum();
    const auto graphics_pending = advance_deuteros_amiga_news_wait_input(mode, held, 2, inactive_sprite);
    assert(graphics_pending.accepted && graphics_pending.stop_before_address == 0x20238
        && !graphics_pending.selector_resumed && inactive_sprite.checksum() == inactive_checksum);
    const auto released = advance_deuteros_amiga_news_wait_input(mode, held, 2, next);
    if (!released.accepted) throw std::runtime_error(released.error);
    assert(released.selector_resumed && released.stop_before_address == 0x223f0);
    test_deuteros_amiga_news_wait_dispatch(released, next);
    assert(next.apply({"test-deuteros-news-wait-input-direct", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be}, Width::byte,
            NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4}, Width::word,
            NativeRuntimeByteOrder::big_endian, 2}}}).accepted);
    const auto direct_return = advance_deuteros_amiga_news_wait_return(wait, selection, dispatch, next);
    const auto direct = advance_deuteros_amiga_news_wait_mode(direct_return, graphics, next);
    assert(direct.accepted && direct.stop_before_address == 0x223aa);
    const auto alternate = advance_deuteros_amiga_news_wait_input(direct, std::nullopt, 3, next);
    assert(alternate.accepted && !alternate.waiting_for_release && !alternate.selector_resumed
        && alternate.stop_before_address == 0x223bc);
    test_deuteros_amiga_news_wait_dispatch(alternate, next);
}

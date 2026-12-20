#pragma once

#include "engine/deuteros_amiga_news_action_wait_eon.hpp"

#include <cassert>

// Controlled input states on a private copy of a verified mode return.
inline void test_deuteros_amiga_news_action_wait(
    const eon::DeuterosAmigaNewsModeReturnEonResult& mode,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    if (!mode.accepted || mode.cache_updated) return;
    auto next = memory;
    using Width = MemoryTransferElementWidth;
    const auto set = [&](std::uint32_t address, Width width, std::uint32_t value,
                         const std::string& id) {
        assert(next.apply({id, true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(0x1ee16, Width::byte, 0, "test-news-action-wait-inhibit");
    set(0x1ffd4, Width::word, 2, "test-news-action-wait-held");
    const auto before = next.checksum();
    const auto held = advance_deuteros_amiga_news_action_wait(mode, std::nullopt, mode.host_event_count, next);
    assert(held.accepted && held.waiting_for_release && held.stop_before_address == 0x1f3ea
        && next.checksum() == before);
    assert(!advance_deuteros_amiga_news_action_wait(mode, held, mode.host_event_count, next).accepted);
    set(0x1ffd4, Width::word, 0, "test-news-action-wait-release");
    set(0x1ffd8, Width::byte, 0, "test-news-action-wait-sprite-off");
    const auto inactive = advance_deuteros_amiga_news_action_wait(mode, held, mode.host_event_count + 1U, next);
    assert(inactive.accepted && inactive.stop_before_address == 0x20238);
    set(0x1ffd8, Width::byte, 1, "test-news-action-wait-sprite-on");
    set(0x1ffd9, Width::byte, 1, "test-news-action-wait-transition");
    const auto active = advance_deuteros_amiga_news_action_wait(mode, held, mode.host_event_count + 1U, next);
    assert(active.accepted && active.stop_before_address == 0x20236
        && deuteros_action_button_detail::read(next, 0x1ffd9, 1) == 0);
}

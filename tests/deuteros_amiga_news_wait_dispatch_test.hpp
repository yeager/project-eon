#pragma once

#include "engine/deuteros_amiga_news_wait_selector_eon.hpp"

#include <cassert>
#include <stdexcept>

inline void test_deuteros_amiga_news_wait_dispatch(
    const eon::DeuterosAmigaNewsWaitInputEonResult& input,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    auto next = memory;
    const auto checksum = next.checksum();
    auto invalid = input;
    invalid.waiting_for_release = true;
    assert(!advance_deuteros_amiga_news_wait_dispatch(invalid, next).accepted);
    assert(next.checksum() == checksum);
    const auto dispatch = advance_deuteros_amiga_news_wait_dispatch(input, next);
    if (!dispatch.accepted) throw std::runtime_error("Deuteros News wait dispatch: " + dispatch.error);
    assert(dispatch.generation == input.generation && dispatch.host_event_count == input.host_event_count
        && dispatch.selection_sequence == input.selection_sequence && !dispatch.original_execution_observed);
    if (input.selector_resumed) {
        assert(dispatch.selector_ready && !dispatch.action_pending && dispatch.stop_before_address == 0x223f0);
        assert(deuteros_action_button_detail::read(next, 0x1ffc8, 2) == dispatch.pointer_x
            && deuteros_action_button_detail::read(next, 0x1ffce, 2) == dispatch.pointer_y);
        assert(next.checksum() == checksum);
        auto damaged = memory;
        assert(damaged.apply({"test-news-dispatch-damaged-code", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x223f0},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0xff}}}).accepted);
        assert(!advance_deuteros_amiga_news_wait_dispatch(input, damaged).accepted);
    } else {
        assert(dispatch.action_pending && !dispatch.selector_ready && dispatch.stop_before_address == 0x223dc
            && dispatch.action_return == 0x223de);
    }
}

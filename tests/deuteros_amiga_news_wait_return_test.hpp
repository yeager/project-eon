#pragma once

#include "engine/deuteros_amiga_news_wait_return_eon.hpp"
#include "deuteros_amiga_news_wait_input_test.hpp"

#include <cassert>
#include <stdexcept>

// The blit fixture supplies the real owned memory. The selection and
// pre-dispatch records describe the already verified News caller.
inline void test_deuteros_amiga_news_wait_return(
    const eon::DeuterosAmigaNewsWaitBlitEonResult& wait,
    const eon::DeuterosAmigaNewsPostPlanarEonResult& clear,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    DeuterosAmigaTitleHitSelectionOutcome selection;
    selection.sequence = wait.selection_sequence;
    selection.selector_index = 6;
    selection.selector_identity = 31;
    selection.dispatch_target = 0x39632;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
    dispatch.sequence = selection.sequence;
    dispatch.selector_index = 6;
    dispatch.selector_identity = 31;
    dispatch.action_target = 0x39632;
    dispatch.stop_before_address = 0x2238e;
    const auto checksum = memory.checksum();
    auto invalid = dispatch;
    invalid.action_target = 0x39740;
    assert(!advance_deuteros_amiga_news_wait_return(wait, selection, invalid, memory).accepted);
    auto damaged = memory;
    assert(damaged.apply({"test-deuteros-news-wait-return-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2238e},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    assert(!advance_deuteros_amiga_news_wait_return(wait, selection, dispatch, damaged).accepted);
    const auto returned = advance_deuteros_amiga_news_wait_return(wait, selection, dispatch, memory);
    if (!returned.accepted) throw std::runtime_error("Deuteros News wait return: " + returned.error);
    assert(returned.eon_returned && !returned.original_execution_observed
        && returned.return_address == 0x22390
        && (returned.stop_before_address == 0x22398 || returned.stop_before_address == 0x223aa)
        && memory.checksum() == checksum);
    test_deuteros_amiga_news_wait_input(wait, selection, dispatch, clear, memory);
}

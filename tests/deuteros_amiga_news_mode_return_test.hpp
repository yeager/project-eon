#pragma once

#include "engine/deuteros_amiga_news_mode_return_eon.hpp"
#include "deuteros_amiga_news_action_wait_test.hpp"

#include <cassert>

// The caller frame and mode 9 are controlled test boundaries until the
// intervening News drawing calls have been modeled. Code and other state
// come from the supplied media-backed state; no original return is asserted.
inline void test_deuteros_amiga_news_mode_return(
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    const DeuterosAmigaEarthCityActionFrame caller{graphics.generation, 1, 0x223de, true, false};
    auto detached = caller;
    detached.eon_returned = false;
    auto branch = memory;
    assert(!advance_deuteros_amiga_news_mode_return(detached, graphics, branch).accepted
        && branch.checksum() == checksum);
    auto news = memory;
    const auto mode = read(news, 0x1be86, 1);
    assert(mode);
    if (*mode != 9) {
        const auto setup = news.apply({"test-only-news-mode-nine", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be86},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 9}}});
        if (!setup.accepted) throw std::runtime_error("Deuteros News mode fixture: " + setup.error);
    }
    const auto news_checksum = news.checksum();
    auto damaged = news;
    const auto code = read(damaged, 0x20b30, 1);
    assert(code);
    assert(damaged.apply({"test-news-mode-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20b30},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *code ^ 0xffU}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_news_mode_return(caller, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto value = read(memory, 0x19d48, 1), detail = read(memory, 0x19d1a, 1);
    assert(value && detail);
    const auto expected_value = 0x80000000U | *value;
    const auto expected_detail = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
    for (const bool changed : {false, true}) {
        auto current = news;
        assert(current.apply({"test-news-mode-cache", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                changed ? (expected_value ^ 1U) : expected_value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, expected_detail}}}).accepted);
        const auto result = advance_deuteros_amiga_news_mode_return(caller, graphics, current);
        if (!result.accepted) throw std::runtime_error("Deuteros News mode: " + result.error);
        if (!changed) test_deuteros_amiga_news_action_wait(result, current);
        assert(result.cache_updated == changed && !result.original_execution_observed
            && result.stop_before_address == (changed ? 0x1fb9aU : 0x223e4U)
            && read(current, 0x1be88, 4) == expected_value
            && read(current, 0x1be8c, 4) == expected_detail);
        const auto offset = read(current, 0x1c5da, 2);
        assert(offset);
        if (changed) assert(result.stream_target == static_cast<std::uint32_t>(
            0x1c482 + static_cast<std::int16_t>(*offset)));
    }
    assert(news.checksum() == news_checksum && memory.checksum() == checksum);
}

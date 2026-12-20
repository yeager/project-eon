#pragma once

#include "engine/deuteros_amiga_production_status_return_eon.hpp"
#include "deuteros_amiga_production_status_field_test.hpp"
#include <cassert>

// Invoke with the actual memory after the first status glyph.
inline void test_deuteros_amiga_production_status_return(
    const eon::DeuterosAmigaProductionThirdViewEon& previous,
    const eon::DeuterosAmigaProductionStatusPrefixEon& prefix,
    const eon::DeuterosAmigaProductionStatusRenderEon& rendered,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    std::uint32_t count = 0, last_cursor = 0;
    for (std::uint32_t slot = 0; slot < 32U; ++slot) {
        const auto index = read(live, 0x19e12U + slot * 2U, 2);
        if (!index || *index > 32U) throw std::runtime_error("Production status test index is unsupported");
        if (!*index) continue;
        const auto progress = read(live, 0x19e54U + (*index - 1U) * 0x28U + 2U, 1);
        if (!progress) throw std::runtime_error("Production status test progress is unowned");
        if (*progress < 100U) continue;
        const auto coordinate = read(live, 0x24b20U + count * 2U, 2);
        if (!coordinate) throw std::runtime_error("Production status test coordinate is unowned");
        const auto offset = (*coordinate & 0xffU) * 0xa0U + (*coordinate >> 8U);
        last_cursor = ((graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU)) + 1U;
        ++count;
    }
    assert(count > 0);
    auto invalid = rendered;
    invalid.cursor_after ^= 1U;
    const auto checksum = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_return(previous, prefix, invalid, graphics, memory).accepted
        && memory.checksum() == checksum);
    const auto continuation = advance_deuteros_amiga_production_status_return(previous, prefix, rendered, graphics, memory);
    if (!continuation.accepted) throw std::runtime_error("Production status return fixture: " + continuation.error);
    assert(continuation.eon_resolved && !continuation.original_execution_observed
        && continuation.rendered_records == count && continuation.last_cursor_after == last_cursor
        && continuation.stop_before_address == 0x24cda && read(memory, 0x1f974, 4) == last_cursor);
    test_deuteros_amiga_production_status_field(prefix, continuation, graphics, memory);
    if (count > 1) {
        const auto after = memory.checksum();
        assert(!advance_deuteros_amiga_production_status_return(previous, prefix, rendered, graphics, memory).accepted
            && memory.checksum() == after);
    }
}

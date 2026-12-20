#pragma once

#include "engine/deuteros_amiga_research_status_none_eon.hpp"
#include "deuteros_amiga_research_status_after_none_test.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_status_none(
    const DeuterosAmigaResearchStatusZeroReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto stale = previous;
    stale.accepted = false;
    const auto checksum = next.checksum();
    assert(!advance_deuteros_research_status_none(stale, graphics, next).accepted);
    assert(next.checksum() == checksum);
    const auto result = advance_deuteros_research_status_none(previous, graphics, next);
    if (!result.accepted) throw std::runtime_error(result.error);
    const auto language = deuteros_action_button_detail::read(memory, 0x1c5da, 2);
    assert(result.position == previous.cursor && result.generation == previous.generation
        && result.cursor_after == previous.cursor + (language == 0x0d22 ? 5U : 8U)
        && deuteros_action_button_detail::read(next, 0x1f974, 4) == result.cursor_after);
    check_deuteros_research_after_none(result, graphics, next);
}
} // namespace eon::test

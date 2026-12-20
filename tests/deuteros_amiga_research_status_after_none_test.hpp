#pragma once

#include "engine/deuteros_amiga_research_status_after_none_eon.hpp"
#include <cassert>

namespace eon::test {
// Supply the actual post-None state. Branch coverage uses private, explicitly
// modified progress fields and never changes the live state.
inline void check_deuteros_research_after_none(const DeuterosResearchStatusNoneEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    auto next = memory;
    auto stale = previous;
    ++stale.generation;
    const auto checksum = next.checksum();
    assert(!advance_deuteros_research_after_none(stale, graphics, next).accepted && next.checksum() == checksum);
    const auto progress = read(memory, 0x19dfe, 1);
    const auto displayed = read(memory, 0x19e01, 1);
    assert(progress && displayed);
    const auto actual = advance_deuteros_research_after_none(previous, graphics, next);
    assert(actual.accepted);
    assert(actual.path == (*progress != *displayed ? DeuterosResearchAfterNonePath::restart_status
        : *progress == 2 ? DeuterosResearchAfterNonePath::status_marker : DeuterosResearchAfterNonePath::return_to_caller));
    for (const auto& values : {std::pair{3U, 1U}, std::pair{2U, 2U}, std::pair{1U, 1U}}) {
        auto fixture = memory;
        const auto seeded = fixture.apply({"test-research-after-none-" + std::to_string(values.first), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, values.first},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, values.second}}});
        assert(seeded.accepted);
        const auto result = advance_deuteros_research_after_none(previous, graphics, fixture);
        assert(result.accepted);
        if (values.first != values.second) {
            assert(result.path == DeuterosResearchAfterNonePath::restart_status
                && result.stop_before_address == 0x25298 && read(fixture, 0x19e01, 1) == values.first);
        } else if (values.first == 2) {
            assert(result.path == DeuterosResearchAfterNonePath::status_marker && result.stop_before_address == 0x25374);
        } else {
            assert(result.path == DeuterosResearchAfterNonePath::return_to_caller
                && result.stop_before_address == 0x25372 && read(fixture, 0x1f98c, 1) == 0);
        }
    }
}
} // namespace eon::test

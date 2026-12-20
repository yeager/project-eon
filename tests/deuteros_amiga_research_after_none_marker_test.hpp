#pragma once

#include "engine/deuteros_amiga_research_after_none_marker_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_after_none_marker_source(bool english,
    const NativeRuntimeMemory& source, const NativeRuntimeMemory& destination) {
    auto next = destination;
    const auto checksum = next.checksum();
    assert(!transfer_deuteros_research_after_none_marker(0, english, source, next) && next.checksum() == checksum);
    assert(transfer_deuteros_research_after_none_marker(1, english, source, next));
    const std::uint32_t target = english ? 0x1cfbaU : 0x1d0aeU;
    const std::uint32_t at = english ? target : 0x29540U + target - 0x1c482U;
    assert(next.read_linear_range(target, english ? 37U : 39U) == source.read_linear_range(at, english ? 37U : 39U));
    const auto copied = next.checksum();
    assert(transfer_deuteros_research_after_none_marker(1, english, source, next) && next.checksum() == copied);
}

// The progress-two condition is an explicit private test fixture. It does
// not claim that this condition has been reached by live input.
inline void check_deuteros_research_after_none_marker(const DeuterosResearchStatusNoneEon& none,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    auto fixture = memory;
    assert(fixture.apply({"test-research-after-none-marker-progress", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 2},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 2}}}).accepted);
    const auto previous = advance_deuteros_research_after_none(none, graphics, fixture);
    assert(previous.accepted && previous.path == DeuterosResearchAfterNonePath::status_marker);
    auto stale = previous;
    ++stale.generation;
    const auto checksum = fixture.checksum();
    assert(!advance_deuteros_research_after_none_marker(stale, graphics, fixture).accepted && fixture.checksum() == checksum);
    const auto result = advance_deuteros_research_after_none_marker(previous, graphics, fixture);
    assert(result.accepted && result.next_glyph == result.stream + 5U
        && read(fixture, 0x1f974, 4) == result.cursor && read(fixture, 0x1f96c, 4) == result.foreground
        && read(fixture, 0x1f98c, 1) == 1);
}
} // namespace eon::test

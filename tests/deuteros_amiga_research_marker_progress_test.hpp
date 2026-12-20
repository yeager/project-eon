#pragma once

#include "engine/deuteros_amiga_research_marker_progress_eon.hpp"
#include "deuteros_amiga_research_marker_suffix_text_test.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_marker_suffix_source(bool english,
    const NativeRuntimeMemory& source, const NativeRuntimeMemory& destination) {
    auto next = destination;
    const auto checksum = next.checksum();
    assert(!transfer_deuteros_research_marker_suffix(0, english, source, next) && next.checksum() == checksum);
    assert(transfer_deuteros_research_marker_suffix(1, english, source, next));
    const std::uint32_t target = english ? 0x1cfdfU : 0x1d0d5U;
    const std::uint32_t at = english ? target : 0x29540U + target - 0x1c482U;
    assert(next.read_linear_range(target, english ? 12U : 18U) == source.read_linear_range(at, english ? 12U : 18U));
    const auto copied = next.checksum();
    assert(transfer_deuteros_research_marker_suffix(1, english, source, next) && next.checksum() == copied);
}

// Supply the actual post-second-run state, including the selected suffix.
// Other numeric values and formatting flags are private test conditions.
inline void check_deuteros_research_marker_progress(const DeuterosResearchMarkerTextEon& second,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    auto stale = second;
    ++stale.generation;
    auto rejected = memory;
    const auto checksum = rejected.checksum();
    assert(!advance_deuteros_research_marker_progress(stale, graphics, rejected).accepted
        && rejected.checksum() == checksum);
    for (const std::uint32_t value : {0U, 7U, 10U, 99U, 100U, 255U}) {
        for (const std::uint32_t flag : {0U, 1U, 2U}) {
            auto fixture = memory;
            const auto seeded = fixture.apply({"test-research-marker-progress-" + std::to_string(value)
                + "-" + std::to_string(flag), true, {
                {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e00}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, value},
                {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1fe54}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, flag}}});
            assert(seeded.accepted);
            const auto result = advance_deuteros_research_marker_progress(second, graphics, fixture);
            assert(result.accepted && result.progress == value && result.stop_before_address == 0x1fa08);
            const auto count = value < 10 && flag == 2 ? 1U : 2U;
            assert(result.glyph_count == count && result.cursor_after == result.position + count
                && read(fixture, 0x1f974, 4) == result.cursor_after
                && read(fixture, 0x1f98c, 1) == 1 && read(fixture, 0x1fe54, 1) == 0);
            if (value >= 10) assert(read(fixture, 0x202b8, 1) == 2);
            if (value == 7 && flag == 0)
                check_deuteros_research_marker_suffix_text(result, graphics, fixture);
        }
    }
}
} // namespace eon::test

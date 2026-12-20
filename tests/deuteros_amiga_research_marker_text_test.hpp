#pragma once

#include "engine/deuteros_amiga_research_marker_text_eon.hpp"
#include "deuteros_amiga_research_marker_progress_test.hpp"
#include <algorithm>
#include <cassert>

namespace eon::test {
// The caller supplies the pinned original Disk 1 image in place.
inline void check_deuteros_research_marker_text_sources(std::span<const std::uint8_t> disk) {
    for (const auto& definition : deuteros_research_marker_text_definitions) {
        assert(verify_game_text_source(definition, disk));
        const auto entries = game_text_definitions();
        const auto registered = std::ranges::find(entries, definition.id, &GameTextDefinition::id);
        assert(registered != entries.end() && registered->source_sha256 == definition.source_sha256
            && registered->source_offset == definition.source_offset && registered->source_size == definition.source_size
            && registered->original_text == definition.original_text
            && registered->canonical_english == definition.canonical_english);
        auto wrong = definition;
        ++wrong.source_offset;
        assert(!verify_game_text_source(wrong, disk));
    }
}

// Supply the actual post-marker state after the source and PO registration.
inline void check_deuteros_research_marker_text(const DeuterosResearchAfterNoneMarkerEon& marker,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory,
    const Translator& translator) {
    using namespace deuteros_action_button_detail;
    auto next = memory;
    const auto checksum = next.checksum();
    const auto language = read(memory, 0x1c5da, 2);
    const auto& definition = deuteros_research_marker_text_definitions[language == 0x0d22 ? 2 : 0];
    const auto registered = std::ranges::any_of(game_text_definitions(), [&definition](const auto& entry) {
        return entry.id == definition.id && entry.source_sha256 == definition.source_sha256;
    });
    assert(registered);
    const auto first = advance_deuteros_research_marker_text(marker, nullptr, graphics, next, "en", translator);
    assert(first.accepted && first.localized.id == definition.id
        && first.cursor_after == first.position + definition.source_size
        && read(next, 0x1f974, 4) == first.cursor_after);
    const auto second = advance_deuteros_research_marker_text(marker, &first, graphics, next, "en", translator);
    assert(second.accepted && second.segment == 1 && second.next_control > second.source
        && read(next, 0x1f974, 4) == second.cursor_after);
    check_deuteros_research_marker_progress(second, graphics, next);
    auto stale = first;
    ++stale.generation;
    auto rejected = memory;
    assert(!advance_deuteros_research_marker_text(marker, &stale, graphics, rejected, "en", translator).accepted
        && rejected.checksum() == checksum);
}

inline void check_deuteros_research_marker_text_after_none(const DeuterosResearchStatusNoneEon& none,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto fixture = memory;
    assert(fixture.apply({"test-research-marker-text-progress", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 2},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 2}}}).accepted);
    const auto after = advance_deuteros_research_after_none(none, graphics, fixture);
    assert(after.accepted && after.path == DeuterosResearchAfterNonePath::status_marker);
    const auto marker = advance_deuteros_research_after_none_marker(after, graphics, fixture);
    assert(marker.accepted);
    check_deuteros_research_marker_text(marker, graphics, fixture, Translator{});
}
} // namespace eon::test

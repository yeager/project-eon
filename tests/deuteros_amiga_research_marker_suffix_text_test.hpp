#pragma once

#include "engine/deuteros_amiga_research_marker_suffix_text_eon.hpp"
#include <algorithm>
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_marker_suffix_sources(std::span<const std::uint8_t> disk) {
    for (const auto& definition : deuteros_research_marker_suffix_definitions) {
        assert(verify_game_text_source(definition, disk));
        const auto entries = game_text_definitions();
        const auto registered = std::ranges::find(entries, definition.id, &GameTextDefinition::id);
        assert(registered != entries.end() && registered->source_sha256 == definition.source_sha256
            && registered->source_offset == definition.source_offset && registered->source_size == definition.source_size
            && registered->original_text == definition.original_text
            && registered->canonical_english == definition.canonical_english);
    }
}

inline void check_deuteros_research_marker_suffix_text(const DeuterosResearchMarkerProgressEon& progress,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    auto next = memory;
    auto stale = progress;
    ++stale.generation;
    const auto checksum = next.checksum();
    const auto translator = Translator::from_language("sv");
    assert(!advance_deuteros_research_marker_suffix_text(stale, graphics, next, "sv", translator).accepted
        && next.checksum() == checksum);
    const auto suffix = advance_deuteros_research_marker_suffix_text(progress, graphics, next, "sv", translator);
    assert(suffix.accepted && suffix.localized.displayed_text == "% klart"
        && suffix.position == progress.cursor_after
        && suffix.cursor_after == suffix.position + suffix.localized.source_size
        && suffix.stop_before_address == 0x253ac && read(next, 0x1f98c, 1) == 0
        && read(next, 0x1f974, 4) == suffix.cursor_after);
}
} // namespace eon::test

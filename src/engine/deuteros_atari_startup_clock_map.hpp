#pragma once

#include "engine/deuteros_atari_startup_clock_seed.hpp"
#include "engine/deuteros_atari_startup_map_to_cursor.hpp"

namespace eon {

// Commit only when every map read and the cursor have owned provenance.
class AtariStartupClockMapProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupMapCursorReceipt> project_map(
        AtariReloadRam& ram) {
        auto next=ram;
        if (!AtariStartupPostResourcePrefixProjection::admit_map_rng_page(next)
            || !AtariStartupPostResourcePrefixProjection::admit_map_rng_ranges(next)
            || !AtariStartupFirstMapBlockProjection::project(next)) return std::nullopt;
        for (unsigned block=1;block<8;++block)
            if (!AtariStartupMapContinuationProjection::project_next(next)) return std::nullopt;
        const auto cursor=AtariStartupMapToCursorProjection::project(next);
        if (!cursor) return std::nullopt;
        ram=std::move(next);
        return cursor;
    }
};

} // namespace eon

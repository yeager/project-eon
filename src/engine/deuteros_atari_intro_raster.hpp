#pragma once

#include "data/deuteros_atari_boot.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

// An owned, partial rendering of the bounded introduction records. This does
// not establish a Setscreen return, publish text, or execute the next record.
struct DeuterosAtariIntroRaster {
    std::vector<std::uint8_t> screen;
    std::size_t next_relative_offset;
    std::size_t records;
};

[[nodiscard]] std::optional<DeuterosAtariIntroRaster> raster_deuteros_atari_intro(
    std::span<const std::uint8_t> state1_bytes,
    const DeuterosAtariRawRangeLoadPlan& state1,
    std::span<const std::uint8_t> initial_screen, bool localized_overlay = false);

} // namespace eon

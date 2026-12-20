#pragma once

#include "data/deuteros_atari_boot.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct DeuterosAtariIntroChecksum {
    std::uint32_t computed;
    std::uint32_t expected;
    std::size_t next_relative_offset;
    [[nodiscard]] bool matches() const { return computed == expected; }
};

// Inspect the source checksum and its local branch. This does not perform
// the preceding keyboard service, restore hardware, or run the branch target.
[[nodiscard]] std::optional<DeuterosAtariIntroChecksum> inspect_deuteros_atari_intro_checksum(
    std::span<const std::uint8_t> state1_bytes, const DeuterosAtariRawRangeLoadPlan& state1);

} // namespace eon

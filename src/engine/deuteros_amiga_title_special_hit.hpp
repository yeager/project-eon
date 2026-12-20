#pragma once

#include <cstdint>

namespace eon {

// Local $22584..$225c8 special rectangle. Other coordinates continue
// through the pointer-based table at $225ce and are not resolved here.
struct DeuterosAmigaTitleSpecialHit {
    std::uint32_t next_pc;
    std::uint16_t selector_index;
    std::uint32_t selector_identity;
    bool changed;
};

[[nodiscard]] constexpr DeuterosAmigaTitleSpecialHit
deuteros_amiga_title_special_hit(std::uint16_t x, std::uint16_t y,
    std::uint32_t previous_identity) noexcept {
    // The entry is reached by unsigned BCC at $22400.
    if (x < 0x61U) return {0, 0, 0, false};
    // The four comparisons in this branch use signed word conditions.
    const auto sx = static_cast<std::int16_t>(x);
    const auto sy = static_cast<std::int16_t>(y);
    if (sx < 0x80 || sx >= 0x13e || sy < 0xba || sy >= 0xc6)
        return {0x225ce, 0, 0, false};
    const bool changed = previous_identity != 0x1aU;
    return {changed ? 0x22484U : 0x225c2U, 0x6c, 0x1a, changed};
}

} // namespace eon

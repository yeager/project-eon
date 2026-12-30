#pragma once

#include <cstdint>

namespace eon {

// Each registered node belongs to its runtime generation. Recovery uses
// the title counter prefix and leaves the rest of its callback unexecuted.
struct DeuterosVblankOwnershipEon {
    bool main = false, recovery = false, title = false;
};

[[nodiscard]] constexpr bool deuteros_vblank_audio_pending(
    std::uint64_t active, std::uint64_t pending) noexcept {
    return active != 0 && active == pending;
}

[[nodiscard]] constexpr DeuterosVblankOwnershipEon deuteros_vblank_ownership(
    std::uint64_t active, std::uint64_t main, std::uint64_t recovery,
    std::uint64_t title, bool title_stage) noexcept {
    if (!active) return {};
    return {main == active, recovery == active, title_stage && title == active};
}

} // namespace eon

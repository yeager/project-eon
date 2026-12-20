#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaNextCalleePrefix {
    std::uint32_t d0 = 0, a3 = 0, call_return = 0, target = 0;
};

// MOVEQ, PC-relative LEA and BSR only. The caller must own the live
// $4944a entry and apply the BSR return slot to its existing stack.
[[nodiscard]] inline std::optional<MillenniumAmigaNextCalleePrefix>
millennium_amiga_next_callee_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry) {
    if (entry != 0x4944a || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x844a, 0x0e))) !=
            "1492b2383c1e376e0a8d6232a9dc5c870832a8d63c2d84b6c80a9897527c6837")
        return std::nullopt;
    return MillenniumAmigaNextCalleePrefix{0, 0x49408, 0x49454, 0x49424};
}

} // namespace eon

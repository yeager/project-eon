#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaNestedReturnPrefix {
    std::uint32_t restored_a3 = 0, return_address = 0, next_call = 0, next_target = 0;
};

// RTS, MOVEM.L (A7)+,A3 and RTS. The caller must own both
// return slots and the saved A3 before applying this local continuation.
[[nodiscard]] inline std::optional<MillenniumAmigaNestedReturnPrefix>
millennium_amiga_nested_return_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t inner_return, std::uint32_t saved_a3,
    std::uint32_t outer_return) {
    if (entry != 0x49524 || inner_return != 0x4942c || saved_a3 != 0x49408
        || outer_return != 0x49454 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8524, 2))) !=
            "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad"
        || to_hex(sha256(stage.subspan(0x842c, 6))) !=
            "bc41d4e4cbae8f0a2211a46f62d3fc067bd4c47c3a71ce834b4b5d9da33117d3"
        || to_hex(sha256(stage.subspan(0x8454, 4))) !=
            "937bed4cf4481bcd739d5ec65f490908defb4c64708f9004ce794d597ca374cb")
        return std::nullopt;
    return MillenniumAmigaNestedReturnPrefix{saved_a3, outer_return, 0x49454, 0x49f12};
}

} // namespace eon

#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaNestedCallPrefix {
    std::uint32_t saved_a3_address, saved_a3, return_slot, call_return, target;
};

// MOVEM.L A3 and BSR. The caller must validate the live return slot and A3.
[[nodiscard]] inline std::optional<MillenniumAmigaNestedCallPrefix>
millennium_amiga_nested_call_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t sp, std::uint32_t a3) {
    if (entry != 0x49424 || a3 != 0x49408 || sp < 8 || sp > 0xfffffc || (sp & 1U)
        || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8424, 0x0e))) !=
            "6c8a5978f442c6f675b7936d4c35ce4bb71ada946cfa07d17e958e5c19ce0819")
        return std::nullopt;
    return MillenniumAmigaNestedCallPrefix{sp - 4, a3, sp - 8, 0x4942c, 0x494dc};
}

} // namespace eon

#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaNestedInitPrefix {
    std::uint32_t a3 = 0, byte_clear = 0;
    std::array<std::uint32_t, 4> word_clears{};
    std::uint32_t next_instruction = 0, custom_address = 0;
    std::uint16_t custom_value = 0;
};

// Only the local LEA, SF and CLR instructions before the custom-chip write.
[[nodiscard]] inline std::optional<MillenniumAmigaNestedInitPrefix>
millennium_amiga_nested_init_prefix(std::span<const std::uint8_t> stage,
    const std::uint32_t entry) {
    if (entry != 0x494dc || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x84dc, 0x18))) !=
            "794577cbb24c4f5f3f1a37267bd07ebf3e9d259d63957f5b3a8b22a3e330f4a5")
        return std::nullopt;
    return MillenniumAmigaNestedInitPrefix{0x49408, 0x4998c,
        {0x49f5c, 0x49f68, 0x49f74, 0x49f80}, 0x494f4, 0xdff096, 0xf};
}

} // namespace eon

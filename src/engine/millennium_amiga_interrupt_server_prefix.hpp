#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaInterruptServerPrefix {
    std::array<std::uint32_t, 4> node_values{2, 0xc4, 0x41f06, 0x41ee0};
    std::uint32_t node = 0x41ef0, d0 = 5, a6 = 0, pending_call = 0, vector_address = 0;
};

// Local node setup only. The Exec vector and its return remain external.
[[nodiscard]] inline std::optional<MillenniumAmigaInterruptServerPrefix>
millennium_amiga_interrupt_server_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t exec_base) {
    if (entry != 0x41f0e || exec_base <= 0xa8 || exec_base > 0xffffff || (exec_base & 1U)
        || stage.size() != 0x24200 || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0xf0e, 0x50))) !=
            "443aeae8c6ffc81778c687696f4c8f6d41dfc7a7081eaa8247157b79d18552a4"
        || to_hex(sha256(stage.subspan(0x155e, 6))) !=
            "fd140d41cf5c1df0db15ddb536f9630499de9fae2c1ba92f556f646cbb1654e4")
        return std::nullopt;
    return MillenniumAmigaInterruptServerPrefix{{2, 0xc4, 0x41f06, 0x41ee0},
        0x41ef0, 5, exec_base, 0x41f3a, exec_base - 0xa8};
}

} // namespace eon

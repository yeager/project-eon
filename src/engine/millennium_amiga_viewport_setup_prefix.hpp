#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaViewportSetupWrite {
    std::uint32_t address;
    std::uint32_t value;
    std::uint8_t width;
};

struct MillenniumAmigaViewportSetupPrefix {
    std::array<MillenniumAmigaViewportSetupWrite, 3> writes;
    std::uint32_t a0;
    std::uint32_t a6;
    std::uint32_t d0;
    std::uint32_t d1;
    std::uint32_t pending_call;
    std::int16_t vector;
};

// Only the straight-line local prefix. The caller must supply its live
// ExecBase read and apply the returned writes to owned memory. No OS return is
// represented by this result.
[[nodiscard]] inline std::optional<MillenniumAmigaViewportSetupPrefix>
millennium_amiga_viewport_setup_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::optional<std::uint32_t> exec_base) {
    if (entry != 0x41d4a || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0xd4a, 0x34))) !=
            "ac8247616a96a7dbf59c528d6a8bd715fb2139d366705db751d6fbf82ac8327d"
        || !exec_base || *exec_base <= 0x1bc || *exec_base > 0xffffff
        || (*exec_base & 1U) != 0) return std::nullopt;
    return MillenniumAmigaViewportSetupPrefix{
        {{{0x41d38, 0, 1}, {0x41d34, 0, 4}, {0x41cde, 0x41c08, 4}}},
        0x41b36, *exec_base, 0, 0, 0x41d78, -0x1bc};
}

} // namespace eon

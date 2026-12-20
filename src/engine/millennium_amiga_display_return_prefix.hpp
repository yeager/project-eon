#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaDisplayReturnPrefix {
    std::array<std::uint32_t, 12> restored_registers{};
    std::uint32_t next_instruction = 0, next_target = 0, stack_advance = 0;
};

// RTS, MOVEM.L restore and RTS. The caller validates both live return slots
// and the saved register words before consuming this continuation.
[[nodiscard]] inline std::optional<MillenniumAmigaDisplayReturnPrefix>
millennium_amiga_display_return_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t inner_return, std::uint32_t outer_return,
    const std::array<std::uint32_t, 12>& registers) {
    if (entry != 0x494da || inner_return != 0x49410 || outer_return != 0x4255e
        || stage.size() != 0x24200 || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x84da, 2))) !=
            "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad"
        || to_hex(sha256(stage.subspan(0x8408, 14))) !=
            "c4233d5d52c1d083820599ab6124e2caab1a4b1190ec055dfdc1ca164a7e9ee1"
        || to_hex(sha256(stage.subspan(0x1558, 12))) !=
            "9a71c77cfd69a2a6375c095a324fd2205a2f0f15c0daded3ed761a752ff0aa28")
        return std::nullopt;
    return MillenniumAmigaDisplayReturnPrefix{registers, outer_return, 0x41f0e, 56};
}

} // namespace eon

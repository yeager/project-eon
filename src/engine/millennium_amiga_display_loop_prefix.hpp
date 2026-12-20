#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaDisplayLoopRow {
    std::uint32_t base = 0, pointer = 0;
    std::uint16_t mode = 0, index = 0;
};
struct MillenniumAmigaDisplayLoopPrefix {
    std::array<MillenniumAmigaDisplayLoopRow, 3> rows;
    std::uint32_t next_instruction = 0;
};

// Each pair contains the indexed offset loaded at $494a2 and the word
// dereferenced through A3 at $494b0. These are separate reads.
[[nodiscard]] inline std::optional<MillenniumAmigaDisplayLoopPrefix>
millennium_amiga_display_loop_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a3, std::uint32_t a1,
    std::uint16_t d0, std::uint16_t d7, std::span<const std::uint16_t> words) {
    if (entry != 0x4947c || a3 != 0x49408 || a1 != 0x499c4 || d0 != 2 || d7 != 1
        || words.size() != 6 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x847c, 0x4c))) !=
            "f8f456f052c51c2a77a625f6ba503f17db4aa7c5e989441de7944b0bd34b53d4"
        || to_hex(sha256(stage.subspan(0x8b72, 0x10))) !=
            "e46429f0e84889ae85723cc68e9a34903192f4fb56ed850d7a49107839a34ecf")
        return std::nullopt;
    MillenniumAmigaDisplayLoopPrefix result{};
    for (std::size_t i = 0; i < result.rows.size(); ++i) {
        const auto offset = 0x8b76U + i * 2U;
        const auto index = static_cast<std::uint16_t>((std::uint32_t(stage[offset]) << 8U) | stage[offset+1]);
        if (words[i*2] != index) return std::nullopt;
        const auto indirect_offset = std::uint32_t(0x8408) + index;
        if (indirect_offset+1 >= stage.size()) return std::nullopt;
        const auto pointer = static_cast<std::uint16_t>((std::uint32_t(stage[indirect_offset]) << 8U)
            | stage[indirect_offset+1]);
        if (words[i*2+1] != pointer) return std::nullopt;
        const auto signed_pointer = pointer & 0x8000U ? 0xffff0000U | pointer : std::uint32_t(pointer);
        result.rows[i] = {0x499c4U + static_cast<std::uint32_t>(i)*0x30U,
            a3 + signed_pointer, 2, index};
    }
    result.next_instruction = 0x494c8;
    return result;
}

} // namespace eon

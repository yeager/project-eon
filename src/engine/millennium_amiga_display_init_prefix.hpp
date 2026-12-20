#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaDisplayInitWrite {
    std::uint32_t address, value;
    std::uint8_t width;
};
struct MillenniumAmigaDisplayInitPrefix {
    std::array<MillenniumAmigaDisplayInitWrite, 7> writes;
    std::uint32_t next_instruction = 0, a0 = 0;
};

[[nodiscard]] inline std::optional<MillenniumAmigaDisplayInitPrefix>
millennium_amiga_display_init_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a1) {
    if (entry != 0x4947a || a1 != 0x49994 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x847a, 0x28))) !=
            "3f85b4d49036cce193e779342bbe69347ff904fb59a490b73ee5696af8159bfa")
        return std::nullopt;
    return MillenniumAmigaDisplayInitPrefix{{{{0x499b2, 1, 2}, {0x49994, 0, 1},
        {0x49995, 0, 1}, {0x49997, 0, 1}, {0x499aa, 0xff, 1},
        {0x499a0, 0x49b04, 4}, {0x499a4, 0x49b04, 4}}}, 0x494a2, 0x49b72};
}

} // namespace eon

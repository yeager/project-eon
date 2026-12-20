#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaDisplaySelectPrefix {
    std::uint32_t flag_slot = 0, table = 0, mode_slot = 0, width_slot = 0, setting_slot = 0;
    std::uint16_t mode = 0;
    std::uint8_t width = 0, setting = 0;
    std::uint32_t next_instruction = 0;
};

// The caller supplies live bytes, including the low word of D0.
[[nodiscard]] inline std::optional<MillenniumAmigaDisplaySelectPrefix>
millennium_amiga_display_select_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a3, std::uint16_t d0,
    std::uint8_t mode, std::uint8_t width, std::uint8_t setting) {
    if (entry != 0x49458 || a3 != 0x49408 || d0 != 0 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8458, 0x22))) !=
            "fe3a3f4f85721817625957106a7f5947870a78a8e1ce9f064f1fd5b3d7c1e287")
        return std::nullopt;
    const auto signed_mode = static_cast<std::uint16_t>(
        mode & 0x80U ? 0xff00U | mode : mode);
    return MillenniumAmigaDisplaySelectPrefix{0x4998d, 0x49b72, 0x49980,
        0x49984, 0x49985, signed_mode, width, setting, 0x4947a};
}

} // namespace eon

#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaTableFinishPrefix {
    std::uint32_t source_slot = 0, source = 0, flag_slot = 0;
    std::uint32_t return_instruction = 0, return_address = 0;
};

// Local stores only. The RTS still requires an owned caller frame.
[[nodiscard]] inline std::optional<MillenniumAmigaTableFinishPrefix>
millennium_amiga_table_finish_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a0, std::uint32_t a3) {
    if (entry != 0x49f48 || a0 != 0x64dd2 || a3 != 0x49408
        || stage.size() != 0x24200 || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8f48, 0x0a))) !=
            "d269e22999ebe24ad7cd434e528fd9225b463c810da70214858208b7fef3bbdf")
        return std::nullopt;
    return MillenniumAmigaTableFinishPrefix{0x49990, a0, 0x4998b, 0x49f50, 0x49458};
}

} // namespace eon

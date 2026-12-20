#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaTableGatePrefix {
    std::uint32_t flag_address = 0, next_instruction = 0;
    bool already_initialized = false;
};

// TST.B / BNE only. The flag must be read from owned runtime memory.
[[nodiscard]] inline std::optional<MillenniumAmigaTableGatePrefix>
millennium_amiga_table_gate_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a3, std::uint8_t flag) {
    if (entry != 0x49f12 || a3 != 0x49408 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8f12, 8))) !=
            "b83a5cd9263523812b8564533cb9c5e8297eebc0c30416bead34a568a274eec5")
        return std::nullopt;
    return MillenniumAmigaTableGatePrefix{0x4998b, flag ? 0x49f50U : 0x49f1aU, flag != 0};
}

} // namespace eon

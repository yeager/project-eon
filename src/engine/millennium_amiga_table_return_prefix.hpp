#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaTableReturnPrefix {
    std::uint32_t next_instruction = 0, stack_advance = 0;
};

// RTS only. The runtime must read the return longword from its owned stack.
[[nodiscard]] inline std::optional<MillenniumAmigaTableReturnPrefix>
millennium_amiga_table_return_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t return_address) {
    if (entry != 0x49f50 || return_address != 0x49458 || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8f50, 2))) !=
            "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad"
        || to_hex(sha256(stage.subspan(0x8458, 4))) !=
            "7ca9d6199154adfea70328bc35482d20b003057ca863c54873b6dbf82edf133d")
        return std::nullopt;
    return MillenniumAmigaTableReturnPrefix{return_address, 4};
}

} // namespace eon

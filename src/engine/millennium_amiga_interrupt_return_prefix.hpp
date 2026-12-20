#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaInterruptReturnPrefix {
    std::uint32_t node = 0, service_return = 0, caller_return = 0;
    std::uint32_t a4 = 0, a5 = 0, d6_word = 0, d7 = 0;
    std::uint32_t next_call = 0, next_target = 0, next_return = 0;
};

// Eon's virtual AddIntServer registration returns to the wrapper. Only the
// caller's local loads are admitted here. The next JSR remains unexecuted.
[[nodiscard]] inline std::optional<MillenniumAmigaInterruptReturnPrefix>
millennium_amiga_interrupt_return_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t node, std::uint32_t a5, std::uint32_t d7) {
    if (entry != 0x41f3a || node != 0x41ef0 || a5 == 0 || a5 > 0xffffff
        || (a5 & 1U) || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0xf3a, 6))) !=
            "1bc5d4252f7ba616e4c3fc2f7da46952324958dffc5850067b577a29db3fef31"
        || to_hex(sha256(stage.subspan(0x155e, 0x26))) !=
            "793c28e6a05ca799c8a4f8e89856ea7dceefffd0aa41e8632444df99fd68af2a"
        || to_hex(sha256(stage.subspan(0x1690, 4))) !=
            "43d4701fd5600c4b3a61dc43fb7c8cdcb42b3ec723feffc193976c5592137030")
        return std::nullopt;
    return MillenniumAmigaInterruptReturnPrefix{node, 0x41f3e, 0x42564,
        0x42694, a5, 0x50, (d7 & 0xffff0000U) | 0xc8U, 0x4257a, 0x41994, 0x42580};
}

} // namespace eon

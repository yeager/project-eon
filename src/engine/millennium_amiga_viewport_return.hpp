#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaViewportReturnObservation {
    std::uint32_t return_address = 0;
    std::uint32_t d0 = 0;
    // The following read occurs only on the zero-result path.
    std::optional<std::uint32_t> next_exec_base;
};

struct MillenniumAmigaViewportReturnPrefix {
    bool zero_result = false;
    std::uint32_t next_address = 0;
    std::optional<std::uint32_t> word_write_address;
    std::optional<std::uint32_t> exec_base;
    std::optional<std::uint32_t> pending_vector;
};

[[nodiscard]] inline std::optional<MillenniumAmigaViewportReturnPrefix>
millennium_amiga_viewport_return_prefix(std::span<const std::uint8_t> stage,
    const MillenniumAmigaViewportReturnObservation& observation) {
    if (stage.size() != 0x24200 || observation.return_address != 0x41d7c
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0xd78, 0x20))) !=
            "c2e0fe9ef3a91b7320759477cb81d47a8e74bd75bd45b4daabce85935c657ea6") return std::nullopt;
    if (observation.d0 != 0) {
        if (observation.next_exec_base) return std::nullopt;
        return MillenniumAmigaViewportReturnPrefix{false, 0x4268c, {}, {}, {}};
    }
    const auto base = observation.next_exec_base;
    if (!base || *base <= 0x1c8 || *base > 0xffffff || (*base & 1U)) return std::nullopt;
    return MillenniumAmigaViewportReturnPrefix{true, 0x41d98, 0x41cec, *base, *base - 0x1c8};
}

} // namespace eon

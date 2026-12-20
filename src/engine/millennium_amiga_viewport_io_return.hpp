#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// The caller owns the live DoIO return and the local JSR frame. Neither
// the device result nor the stack contents are supplied by this adapter.
struct MillenniumAmigaViewportIoReturnObservation {
    std::uint32_t return_address = 0;
    std::uint32_t caller_return_address = 0;
};

struct MillenniumAmigaViewportIoReturnPrefix {
    std::uint32_t color_instruction = 0, color_address = 0;
    std::uint16_t color_rgb4 = 0;
    std::uint32_t return_address = 0, next_call = 0, next_target = 0;
};

[[nodiscard]] inline std::optional<MillenniumAmigaViewportIoReturnPrefix>
millennium_amiga_viewport_io_return_prefix(std::span<const std::uint8_t> stage,
    const MillenniumAmigaViewportIoReturnObservation& observation) {
    if (stage.size() != 0x24200 || observation.return_address != 0x41de6
        || observation.caller_return_address != 0x42558
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0xde2, 0x12))) !=
            "28ebacc075dd1ad1f786fa3962cc647d9c28b9b59eafa5561042f832e97a1a6c"
        || to_hex(sha256(stage.subspan(0x1552, 6))) !=
            "1fe53fdc087055c2d188e26cce5da3868b440e338ddaf9662ba655e52eafbeb7")
        return std::nullopt;
    return MillenniumAmigaViewportIoReturnPrefix{
        0x41dec, 0xdff180, 0x320, 0x42558, 0x42558, 0x49408};
}

} // namespace eon

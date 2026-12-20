#pragma once

#include "engine/millennium_dos_file_access_dos_return.hpp"

namespace eon {

struct MillenniumDosFileAccessErrorMessage {
    std::uint16_t message = 0, instruction = 0;
};

// $c652 and $c657 select the message before the shared push/print path.
// The DOS error is the returned AX; no message service is executed here.
[[nodiscard]] inline std::optional<MillenniumDosFileAccessErrorMessage>
select_millennium_dos_file_access_error_message(const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::span<const std::uint8_t> game,
    const MillenniumDosFileAccessContinuation& returned) {
    if (!cs || !returned.carry || (returned.instruction != 0xc652 && returned.instruction != 0xc657)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (unsigned at = 0xc652; at < 0xc665; ++at)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)) != game[at - 0x100U])
            return std::nullopt;
    const auto lo = memory.read_dos_owned_byte(cs, 0xda00);
    const auto hi = memory.read_dos_owned_byte(cs, 0xda01);
    if (!lo || !hi || static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U))
        != returned.handle_or_error) return std::nullopt;
    const auto message = returned.instruction == 0xc652 ? 0x187U
        : ((returned.handle_or_error & 0xffU) == 2U ? 0x18aU : 0x188U);
    return MillenniumDosFileAccessErrorMessage{static_cast<std::uint16_t>(message), 0xc661};
}

} // namespace eon

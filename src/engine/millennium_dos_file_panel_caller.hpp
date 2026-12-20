#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// CX is the original entry marker for the initial panel and the actual
// selected callback after an error reentry. Admit the latter only while
// the corresponding hit-list callback and operation are still owned.
[[nodiscard]] inline bool millennium_dos_file_panel_owned_caller(const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::span<const std::uint8_t> game, std::uint16_t cx) {
    if (cx == 0x7415) return true;
    if (!cs || (cx != 0x7511 && cx != 0x7519) || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return false;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    if (byte(0x75aa) != (cx & 0xffU) || byte(0x75ab) != (cx >> 8U)
        || byte(0x6e92) != (cx == 0x7519 ? 1 : 0)) return false;
    for (unsigned i = 0; i < 0x10U; ++i)
        if (byte(static_cast<std::uint16_t>(0x7511U + i)) != game[0x7411U + i]) return false;
    return true;
}

} // namespace eon

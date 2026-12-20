#pragma once

#include <cstdint>
#include <optional>

namespace eon {

struct DeuterosAmigaOuterHostInput {
    std::uint32_t instruction;
    std::uint32_t port;
    std::uint8_t bit;
    std::uint8_t value;
};

// Translate live host buttons only at an admitted game input boundary.
inline constexpr std::optional<DeuterosAmigaOuterHostInput>
deuteros_amiga_outer_host_input(std::uint32_t next_instruction,
    std::uint32_t pending_read, bool fire_held, bool right_held) {
    const auto fire = static_cast<std::uint8_t>(fire_held ? 0x00 : 0x40);
    if (pending_read == 0x217e4) return {{0x217e4, 0xbfe001, 1, fire}};
    if (next_instruction == 0x21822)
        return {{0x21822, 0xdff016, 10, static_cast<std::uint8_t>(right_held ? 0x00 : 0x04)}};
    if (pending_read == 0x2185e || pending_read == 0x218be)
        return {{pending_read, 0xbfe001, 6, fire}};
    return std::nullopt;
}

} // namespace eon

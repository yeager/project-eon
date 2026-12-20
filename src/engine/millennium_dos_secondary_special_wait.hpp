#pragma once

#include "engine/millennium_dos_secondary_special_rectangle.hpp"

namespace eon {

// $0b9d waits for release then a fresh left press. The subsequent
// $0b76 at $8338 waits for both buttons to be released.
struct MillenniumDosSecondarySpecialInput {
    bool accepted = false, down = false, released = false, complete = false;
};

[[nodiscard]] inline MillenniumDosSecondarySpecialInput poll_millennium_dos_secondary_special_input(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::uint16_t instruction, bool released,
    std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
    MillenniumDosSecondarySpecialInput out;
    if (!cs || (instruction != 0x8332 && instruction != 0x8338) || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0x8332U, 0x0aU}, {0x0b76U, 0x61U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    const auto keyboard = memory.read_dos_owned_byte(cs, 0x07f9);
    if (!keyboard || *keyboard > 1) return out;
    if (*keyboard) {
        const auto first = memory.read_dos_owned_byte(cs, 0x2f36);
        const auto last = memory.read_dos_owned_byte(cs, 0x2f23);
        if (!first || !last) return out;
        out.down = *first || *last;
    } else {
        if (!mouse || mouse->buttons > 3) return out;
        out.down = instruction == 0x8332 ? (mouse->buttons & 1U) != 0 : mouse->buttons != 0;
    }
    out.accepted = true;
    out.released = released || !out.down;
    out.complete = instruction == 0x8332 ? released && out.down : !out.down;
    return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_f4_selected_wait.hpp"

namespace eon {

// $bf0e releases the game input, $bf16 draws the final label, then
// DOS direct console input at $bf19 drains pending bytes and $bf20 waits
// for a space. The caller must complete drawing and screen restoration.
struct MillenniumDosF5BulletinWait {
    bool accepted = false;
    std::uint16_t instruction = 0, target = 0, ax = 0;
    bool consume_console_byte = false;
};

[[nodiscard]] inline MillenniumDosF5BulletinWait advance_millennium_dos_f5_bulletin_wait(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& sequence,
    std::optional<MillenniumDosMouseState> mouse, std::optional<std::uint8_t> console_byte) {
    MillenniumDosF5BulletinWait out;
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_function_five || !sequence.map_navigation
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0xbf0cU, 0x1fU}, {0x0b76U, 0x27U}, {0x0f05U, 7U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (sequence.next_instruction == 0xbf0e && sequence.next_target == 0x0b76) {
        const auto keyboard = byte(0x07f9);
        if (!keyboard || *keyboard > 1) return out;
        bool held;
        if (*keyboard) {
            const auto space = byte(0x2f23), keypad = byte(0x2f36);
            if (!space || !keypad) return out;
            held = *space || *keypad;
        } else {
            if (byte(0x07d8) != 0 || !mouse || mouse->buttons > 3) return out;
            held = (mouse->buttons & 1U) != 0;
        }
        out.instruction = held ? 0xbf0e : 0xbf16;
        out.target = held ? 0x0b76 : 0x0682;
        out.ax = held ? 0 : 0x015e;
    } else if (sequence.next_instruction == 0xbf16 && sequence.next_target == 0x0682 && sequence.ax == 0x015e) {
        out.instruction = 0xbf19; out.target = 0x0f05;
    } else if (sequence.next_instruction == 0xbf19 && sequence.next_target == 0x0f05) {
        // AH=06/DL=ff returns zero when no console byte is available.
        out.consume_console_byte = console_byte.has_value();
        out.instruction = console_byte.value_or(0) ? 0xbf19 : 0xbf20;
        out.target = 0x0f05;
    } else if (sequence.next_instruction == 0xbf20 && sequence.next_target == 0x0f05) {
        out.consume_console_byte = console_byte.has_value();
        out.instruction = console_byte == 0x20 ? 0xbf27 : 0xbf20;
        out.target = console_byte == 0x20 ? 0x4bf7 : 0x0f05;
    } else return out;
    out.accepted = true;
    return out;
}

} // namespace eon

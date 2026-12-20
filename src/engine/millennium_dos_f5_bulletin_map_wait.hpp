#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

enum class MillenniumDosF5MapWaitPhase { returned, release, press, restore, release_after_restore, complete };

struct MillenniumDosF5MapWait {
    bool accepted = false;
    MillenniumDosF5MapWaitPhase phase = MillenniumDosF5MapWaitPhase::returned;
    std::uint16_t instruction = 0, target = 0;
};

// $beae returns to the F5 handler at $759c. Unlike the low-bit
// initialization display, this path waits for game input, restores the
// saved screen, then waits for both buttons to be released.
[[nodiscard]] inline MillenniumDosF5MapWait advance_millennium_dos_f5_map_wait(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, MillenniumDosF5MapWaitPhase phase,
    std::optional<MillenniumDosMouseState> mouse, bool restore_completed = false) {
    MillenniumDosF5MapWait out;
    using Phase = MillenniumDosF5MapWaitPhase;
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_function_five || !sequence.map_navigation
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x7597U, 15U}, {0xbeaeU, 1U},
             {0x0b76U, 0x27U}, {0x4bf7U, 0x70U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (phase == Phase::returned) {
        if (sequence.next_instruction != 0xbeae || sequence.next_target) return out;
        out.phase = Phase::release; out.instruction = 0x759c; out.target = 0x0b9d;
    } else if (phase == Phase::restore) {
        if (sequence.next_instruction != 0x759f || sequence.next_target != 0x4bf7 || !restore_completed)
            return out;
        out.phase = Phase::release_after_restore; out.instruction = 0x75a2; out.target = 0x0b76;
    } else if (phase == Phase::release || phase == Phase::press || phase == Phase::release_after_restore) {
        const bool after = phase == Phase::release_after_restore;
        if (sequence.next_instruction != (after ? 0x75a2 : 0x759c)
            || sequence.next_target != (after ? 0x0b76 : 0x0b9d)) return out;
        const auto keyboard = byte(0x07f9);
        if (!keyboard || *keyboard > 1) return out;
        bool held;
        if (*keyboard) {
            const auto space = byte(0x2f23), keypad = byte(0x2f36);
            if (!space || !keypad) return out;
            held = *space || *keypad;
        } else {
            if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return out;
            held = (mouse->buttons & (after ? 3U : 1U)) != 0;
        }
        if (after) {
            out.phase = held ? phase : Phase::complete;
            out.instruction = held ? 0x75a2 : 0x75a5; out.target = held ? 0x0b76 : 0;
        } else if (phase == Phase::release) {
            out.phase = held ? phase : Phase::press; out.instruction = 0x759c; out.target = 0x0b9d;
        } else {
            out.phase = held ? Phase::restore : phase;
            out.instruction = held ? 0x759f : 0x759c; out.target = held ? 0x4bf7 : 0x0b9d;
        }
    } else return out;
    out.accepted = true; return out;
}

} // namespace eon

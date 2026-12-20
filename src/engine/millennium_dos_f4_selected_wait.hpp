#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

enum class MillenniumDosF4SelectedWaitStage { release_before_press, press, release_after_restore, reopen };

struct MillenniumDosF4SelectedWait {
    bool accepted = false;
    MillenniumDosF4SelectedWaitStage stage = MillenniumDosF4SelectedWaitStage::release_before_press;
    std::uint16_t instruction = 0, target = 0;
};

// $baa5 calls $0b9d, which first waits for release and then for a new
// press. After the caller restores the screen at $baa8, $baab calls
// $0b76 to wait for release before reopening the list at $baae.
// The caller must commit the $4bf7 restore between the two waits.
[[nodiscard]] inline MillenniumDosF4SelectedWait poll_millennium_dos_f4_selected_wait(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory, std::uint16_t segment,
    std::uint16_t instruction, std::uint16_t target, MillenniumDosF4SelectedWaitStage stage,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosF4SelectedWait out;
    if (!segment || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    for (const auto& [start, count] : {std::pair{0xbaa5U, 15U}, {0x0b9dU, 0x3aU}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0xda13) != 7 || byte(0xda1e) != 9) return out;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return out;
    bool held = false;
    if (*keyboard) {
        const auto keypad = byte(0x2f36), space = byte(0x2f23);
        if (!keypad || !space) return out;
        held = *keypad || *space;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return out;
        held = (mouse->buttons & 1U) != 0;
    }
    using Stage = MillenniumDosF4SelectedWaitStage;
    if (stage == Stage::release_before_press || stage == Stage::press) {
        if (instruction != 0xbaa5 || target != 0x0b9d) return out;
        out.stage = stage == Stage::release_before_press
            ? (held ? stage : Stage::press) : (held ? Stage::release_after_restore : stage);
        out.instruction = stage == Stage::press && held ? 0xbaa8 : 0xbaa5;
        out.target = stage == Stage::press && held ? 0x4bf7 : 0x0b9d;
    } else if (stage == Stage::release_after_restore) {
        if (instruction != 0xbaab || target != 0x0b76) return out;
        out.stage = held ? stage : Stage::reopen;
        out.instruction = held ? 0xbaab : 0xbaae;
        out.target = held ? 0x0b76 : 0xba5e;
    } else return out;
    out.accepted = true;
    return out;
}

} // namespace eon

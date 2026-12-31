#pragma once

#include "engine/millennium_dos_research_secondary_selection.hpp"

namespace eon {

struct MillenniumDosSecondaryInputDispatch {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    std::uint16_t target = 0, return_instruction = 0;
};

// $9f03 consumes the sampled buttons from $09fa. Cursor hiding and
// screen restoration are still separate calls. Do not select a project here.
[[nodiscard]] inline MillenniumDosSecondaryInputDispatch dispatch_millennium_dos_secondary_buttons(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t instruction,
    std::optional<MillenniumDosMouseState> mouse, std::optional<bool> keyboard_left = std::nullopt) {
    MillenniumDosSecondaryInputDispatch out;
    if (!generation || !cs || instruction != 0x9f03
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (unsigned i = 0; i < 0x1e; ++i)
        if (byte(static_cast<std::uint16_t>(0x9f03U + i)) != game[0x9e03U + i]) return out;
    const auto keyboard = byte(0x07f9);
    if (byte(0x07d9) != 1 || !keyboard || *keyboard > 1 || byte(0xda1e) != 2
        || (*keyboard ? !keyboard_left.has_value() : (!mouse || mouse->buttons > 3))) return out;
    const unsigned buttons = *keyboard ? static_cast<unsigned>(*keyboard_left) : mouse->buttons;
    if (buttons & 1U) {
        out.target = 0x9ebc; out.return_instruction = 0x9f1a;
    } else if (buttons & 2U) {
        out.effects = {"research-secondary-cancel-" + std::to_string(generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x9726},
             MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0}}};
        out.target = 0x9ebc; out.return_instruction = 0x9fee;
    } else {
        out.return_instruction = 0xa0d6;
    }
    out.accepted = true;
    return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_research_secondary_restore.hpp"
#include "engine/millennium_dos_research_secondary_geometry.hpp"

namespace eon {

// $9ebc is shared by the completed list (state 2) and the production
// list (mode 6, state 10). Both clear the state only after $d104 returns.
[[nodiscard]] inline bool millennium_dos_secondary_hide_state_owned(
    const NativeRuntimeMemory& memory, std::uint16_t cs) {
    const auto state = memory.read_dos_owned_byte(cs, 0xda1e);
    return state == 2 || (state == 10 && memory.read_dos_owned_byte(cs, 0xda13) == 6);
}

struct MillenniumDosSecondaryHideSoundCall {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    std::array<MillenniumDosSecondaryMouseLimit, 2> mouse_requests{};
    std::uint64_t generation = 0;
    std::uint16_t segment = 0, caller = 0, ax = 0, return_instruction = 0, target = 0;
};

// $9ebc hides the cursor, resets bounds and calls $d104 with AX=2.
// Only the already hidden cursor branch is admitted here.
[[nodiscard]] inline MillenniumDosSecondaryHideSoundCall begin_millennium_dos_secondary_hide(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, const MillenniumDosSecondaryInputDispatch& input) {
    MillenniumDosSecondaryHideSoundCall out;
    if (!generation || !cs || !input.accepted || input.target != 0x9ebc
        || (input.return_instruction != 0x9f1a && input.return_instruction != 0x9fee)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    for (const auto& [start, count] : {std::pair{0x9ebcU, 0x12U}, {0x0bd7U, 8U},
             {0x0b0cU, 0x2fU}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU},
             {static_cast<unsigned>(input.return_instruction), 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto keyboard = byte(0x07f9);
    if (byte(0x07d8) != 0 || byte(0x07d9) != 1 || !keyboard || *keyboard > 1
        || !millennium_dos_secondary_hide_state_owned(memory, cs) || !byte(0x0121)) return out;
    out.mouse_requests = {{{8, 8, 0xbc}, {7, 0, 0x270}}};
    out.effects = {"millennium-secondary-hide-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0x07e6U, 8U}, {0x07e8U, 0xbcU},
             {0x07e2U, 0U}, {0x07e4U, 0x270U}})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value});
    out.generation = generation; out.segment = cs; out.caller = input.return_instruction;
    out.ax = 2; out.return_instruction = 0x9ec8; out.target = 0xd104; out.accepted = true;
    return out;
}

// When video/sound is enabled the caller must service $d0c9(2) through
// retrace and the SIBM request before issuing this return. The disabled
// branch returns without either service. AX=2 has AH=0, so $d104 makes
// no second $d0c9 call and does not replace $d0c7.
struct MillenniumDosSecondarySoundReturn {
    std::uint64_t generation = 0;
    std::uint16_t segment = 0, argument = 0, instruction = 0;
    bool eon_owned = false, original_execution_observed = false;
};

struct MillenniumDosSecondaryHideFinish {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    MillenniumDosSecondaryHideReturn returned;
};

[[nodiscard]] inline MillenniumDosSecondaryHideFinish finish_millennium_dos_secondary_hide(
    const NativeRuntimeMemory& memory, const MillenniumDosSecondaryHideSoundCall& call,
    const MillenniumDosSecondarySoundReturn* sound = nullptr) {
    MillenniumDosSecondaryHideFinish out;
    if (!call.accepted || !call.generation || !call.segment || call.ax != 2
        || call.return_instruction != 0x9ec8 || call.target != 0xd104
        || (call.caller != 0x9f1a && call.caller != 0x9fee)) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(call.segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto disabled = byte(0x0121);
    if (!disabled || byte(0x07d8) != 0 || !millennium_dos_secondary_hide_state_owned(memory, call.segment) || word(0x07e2) != 0
        || word(0x07e4) != 0x270 || word(0x07e6) != 8 || word(0x07e8) != 0xbc) return out;
    if (!*disabled && (!sound || !sound->eon_owned || sound->original_execution_observed
        || sound->generation != call.generation || sound->segment != call.segment
        || sound->argument != 2 || sound->instruction != 0x9ec8)) return out;
    out.effects = {"millennium-secondary-hide-return-" + std::to_string(call.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, call.segment, 0xda1e}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    out.returned = {call.generation, call.segment, call.caller, true, false};
    out.accepted = true;
    return out;
}

} // namespace eon

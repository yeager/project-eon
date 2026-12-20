#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosFilePanelInit {
    bool accepted = false;
    std::uint16_t instruction = 0, target = 0, ax = 0, ds = 0, es = 0;
};

// $7428 calls $c980. The callee sets DS=ES=CS and calls $4d36
// with AX=$23. No effects of that drawing call are assumed.
[[nodiscard]] inline MillenniumDosFilePanelInit begin_millennium_dos_file_panel_init(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosFilePanelInit out;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x7415 || prior.next_instruction != 0x7428
        || prior.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0x7428U, 3U}, {0xc980U, 12U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    out = {true, 0xc989, 0x4d36, 0x23, prior.game_segment, prior.game_segment};
    return out;
}

// Each return must be established by the corresponding complete drawing
// service. The next immediate is loaded only after that return.
[[nodiscard]] inline MillenniumDosFilePanelInit resume_millennium_dos_file_panel_init(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::uint16_t call, std::uint16_t target, std::uint16_t returned_to) {
    MillenniumDosFilePanelInit out;
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned at = 0xc980; at < 0xc9a7; ++at)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)) != game[at - 0x100U])
            return out;
    if (returned_to != call + 3U) return out;
    if (call == 0xc989 && target == 0x4d36)
        return {true, 0xc98f, 0x4d36, 0x27, cs, cs};
    if (call == 0xc98f && target == 0x4d36)
        return {true, 0xc995, 0x0666, 0x12e, cs, cs};
    if (call == 0xc995 && target == 0x0666) {
        const auto disabled = memory.read_dos_owned_byte(cs, 0x0121);
        if (!disabled) return out;
        return {true, 0xc9a4, 0x0666, static_cast<std::uint16_t>(*disabled ? 0x185 : 0x184), cs, cs};
    }
    return out;
}

} // namespace eon

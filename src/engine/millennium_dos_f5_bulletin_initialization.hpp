#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// The first $beaf call saves the old bulletin selector on the stack,
// sets its high bit, and calls the video dispatcher. The saved selector
// is returned separately for the caller's nested-display checkpoint.
struct MillenniumDosF5BulletinInitialization {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
    std::uint8_t saved_selector = 0;
};

[[nodiscard]] inline MillenniumDosF5BulletinInitialization
begin_millennium_dos_f5_bulletin_initialization(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory) {
    MillenniumDosF5BulletinInitialization out;
    out.error = "F5 initialization requires the owned cold $beaf call";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_function_five
        || !sequence.map_navigation || sequence.next_instruction != 0xbe2b
        || sequence.next_target != 0xbeaf || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(sequence.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0xbe28U, 0x10U}, {0xbeafU, 0x7bU},
             {0xd0c9U, 0x3bU}, {0xbce0U, 0x14U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return out;
    const auto selector = byte(0xda42);
    if (!selector || (*selector & 0x80U)) return out;
    out.saved_selector = *selector;
    out.effects = {"millennium-f5-initialize-" + std::to_string(memory.revision()), true, {{
        1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda42},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
        static_cast<std::uint8_t>(*selector | 0x80U)}}};
    out.checkpoint = sequence;
    out.checkpoint.ax = 0x0e;
    out.checkpoint.next_instruction = 0xbec4;
    out.checkpoint.next_target = 0xd0c9;
    out.accepted = true;
    out.error.clear();
    return out;
}

// Only after the video request has returned may the nested $14 screen
// save begin. The outer $15 save is still pending.
[[nodiscard]] inline MillenniumDosF5BulletinInitialization
resume_millennium_dos_f5_bulletin_initialization(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory,
    std::uint8_t saved_selector, std::uint16_t returned_target, std::uint16_t instruction) {
    MillenniumDosF5BulletinInitialization out;
    out.error = "F5 initialization requires the completed nested video request";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_function_five
        || !sequence.map_navigation || sequence.next_instruction != 0xbec4
        || sequence.next_target != 0xd0c9 || sequence.ax != 0x0e
        || returned_target != 0xd0c9 || instruction != 0xbec7 || (saved_selector & 0x80U)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    for (unsigned i = 0; i < 0x18U; ++i)
        if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0xbeafU + i))
            != game[0xbdafU + i]) return out;
    if (memory.read_dos_owned_byte(sequence.game_segment, 0xda42)
        != static_cast<std::uint8_t>(saved_selector | 0x80U)) return out;
    out.saved_selector = saved_selector;
    out.checkpoint = sequence;
    out.checkpoint.ax = 0x14;
    out.checkpoint.next_instruction = 0xbeca;
    out.checkpoint.next_target = 0x4d2c;
    out.accepted = true;
    out.error.clear();
    return out;
}
} // namespace eon

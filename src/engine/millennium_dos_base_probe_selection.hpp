#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $8528 installs $317f when the base has no special slot. Its eight
// records dispatch $8cf9. This models the ordinary docked probe selection
// through $8d4f, before the separate icon and detail drawing calls.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
select_millennium_dos_base_probe(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base probe selection requires an owned ordinary dock slot";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76e8 || prior.next_target != 0x8cf9
        || prior.cx != 0x8cf9 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8528U, 0x86U}, {0x8cf9U, 0x56U},
             {0x317fU, 0x40U}, {0x76cfU, 0x1aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto index = byte(0xda13);
    const auto pool = word(0x0114);
    if (word(0x0112) != 4 || !pool || !*pool || word(0xda20) != 0x12cc || byte(0x12e8) != 0
        || !index || *index >= 8 || byte(0x75a8) != 9 || word(0x75a6) != 0x317f
        || byte(0x75a9) != static_cast<unsigned>(0x98U + *index) || word(0x75aa) != 0x8cf9
        || byte(0x07d8) != 0) return out;
    // $8d06 uses the selected ordinal directly, with four bytes per slot.
    const unsigned slot = 0x1354U + 4U * *index;
    const auto object = word(slot), kind = word(slot + 2U);
    if (!object || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || !kind || *kind != 1 || memory.read_dos_owned_byte(*pool, *object) != 1
        || memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x1aU)) != 2
        || memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x4fU)) != 0)
        return out;
    out.effects = {"millennium-base-probe-selection-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda24}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(slot)},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda2a}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, *object}}};
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x8d4f; out.checkpoint.next_target = 0;
    out.checkpoint.ax = *object;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

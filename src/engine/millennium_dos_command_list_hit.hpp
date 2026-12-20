#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $5cb5 populates the hit records. $7610 handles hover and clicks through
// the shared map input services. Admit $af50 only after their actual
// cursor-hide and video returns have delivered the callback.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_command_list_selection(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command selection requires the owned map callback and generated list";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76e8 || prior.next_target != 0xaf50
        || prior.cx != 0xaf50 || prior.map_hover_phase || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        if (at == 0xffffU) return std::nullopt;
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x5cb5U, 0x67U}, {0x75c8U, 0x2bU},
             {0x7610U, 0xd9U}, {0x09faU, 0x12U}, {0xaf50U, 0x18U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto index = byte(0xda13), count = byte(0x75ae), action = byte(0x75a9);
    const auto base = word(0x0112), pool = word(0x0114);
    if (byte(0x07d8) != 0 || base != 4 || !pool || !*pool || word(0x75ac) != 0x31c7
        || word(0x75aa) != 0xaf50 || !index || !count || !*count || *count > 8 || *index >= *count
        || action != 0x47) return out;
    const auto object = word(static_cast<std::uint16_t>(0x8ce9U + 2U * *index));
    if (!object || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || memory.read_dos_owned_byte(*pool, *object) != 6) return out;
    const auto category = memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x0eU));
    const auto state = memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x1aU));
    if (!category || *category < 8 || *category >= 0x40 || (state != 6 && state != 14)
        || byte(static_cast<std::uint16_t>(0xdb1cU + *category - 8U)) != *count) return out;
    unsigned found = 0;
    for (unsigned slot = 0; slot < 32 && found < *count; ++slot) {
        const auto at = static_cast<std::uint16_t>(4U + 0x50U * slot);
        const auto type = memory.read_dos_owned_byte(*pool, at);
        if (!type) return out;
        if (!*type) continue;
        const auto kind = memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(at + 0x0eU));
        if (!kind) return out;
        if (*kind != *category) continue;
        const auto mode = memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(at + 0x1aU));
        if (!mode) return out;
        if (*mode != 6 && *mode != 8 && *mode != 1 && *mode != 14) continue;
        const unsigned row = 0x31c7U + 8U * found;
        if (word(static_cast<std::uint16_t>(0x8ce9U + 2U * found)) != at
            || byte(static_cast<std::uint16_t>(row + 4U)) != static_cast<std::uint8_t>(0x41U + *type)
            || byte(static_cast<std::uint16_t>(row + 5U)) != found
            || word(static_cast<std::uint16_t>(row + 6U)) != 0xaf50) return out;
        for (unsigned i = 0; i < 4; ++i)
            if (byte(static_cast<std::uint16_t>(row + i)) != game[row - 0x100U + i]) return out;
        ++found;
    }
    if (found != *count) return out;
    out.effects = {"millennium-command-selected-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda2a}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, *object},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda3a}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 1}}};
    out.checkpoint = prior;
    // The shared map pipeline has already hidden the cursor. $af68
    // therefore returns through $0bd7 without another screen write.
    out.checkpoint.next_instruction = 0xaf6e; out.checkpoint.next_target = 0x4e80;
    out.checkpoint.ax = *object;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $af50 copies the selected object's masked $ade5 records to $adb5.
// The first record calls $b01b. After the $76dc cursor hide and video
// request, $b01b's own hide is a no-op while $07d8 is zero.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_research_object_entry(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research object entry requires the owned map record and hidden cursor";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0x76e8 || prior.next_target != 0xb01b || prior.cx != 0xb01b
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    out.error = "Research object entry code differs";
    for (const auto& [start, count] : {std::pair{0xaf50U, 0x87U}, {0xadacU, 9U},
             {0xade5U, 0x40U}, {0xb01bU, 0x50U}, {0x76d7U, 0x19U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                out.error += " offset=" + std::to_string(start + i); return out;
            }
    out.error = "Research object entry code or map state differs";
    // $b01b selects mode five from the command record. The queue entry
    // can arrive directly from MCGA global view ($da05=1, $da3a=0).
    const bool ega = byte(0xda05) == 4 && byte(0xda3a) == 1;
    const bool mcga = byte(0xda05) == 1 && byte(0xda3a) == 0;
    if ((!ega && !mcga) || byte(0xda1e) != 7 || byte(0xda13) != 0
        || byte(0x07d8) != 0 || byte(0x75a9) != 0x78 || word(0x75aa) != 0xb01b
        || word(0x75a6) != 0xadb5) {
        out.error += " da05=" + std::to_string(byte(0xda05).value_or(999))
            + " da3a=" + std::to_string(byte(0xda3a).value_or(999))
            + " da1e=" + std::to_string(byte(0xda1e).value_or(999))
            + " da13=" + std::to_string(byte(0xda13).value_or(999))
            + " cursor=" + std::to_string(byte(0x07d8).value_or(999))
            + " action=" + std::to_string(byte(0x75a9).value_or(999))
            + " pointer=" + std::to_string(word(0x75a6).value_or(0));
        return out;
    }
    const auto object = word(0xda2a), segment = word(0x0114);
    if (!object || *object > 0xffe5U || !segment || !*segment) return out;
    const auto object_byte = [&](unsigned offset) {
        return memory.read_dos_owned_byte(*segment, static_cast<std::uint16_t>(*object + offset));
    };
    const auto kind = object_byte(0), category = object_byte(0x1a), parameter = object_byte(0x0f);
    if (!kind || *kind >= 9 || !category || *category == 8 || *category == 3 || !parameter) return out;
    const auto mask = byte(static_cast<std::uint16_t>(0xadacU + *kind));
    const auto count = byte(0x75a8);
    if (!mask || !(*mask & 1U) || !count) return out;
    unsigned copied = 0;
    for (unsigned row = 0; row < 8; ++row) if (*mask & (1U << row)) {
        for (unsigned i = 0; i < 8; ++i)
            if (byte(static_cast<std::uint16_t>(0xadb5U + copied * 8U + i))
                != game[0xade5U - 0x100U + row * 8U + i]) return out;
        ++copied;
    }
    if (*count != copied) return out;
    out.effects = {"millennium-research-object-entry-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xda2e},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, *parameter},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xda13},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 5}}};
    out.checkpoint = prior;
    out.checkpoint.ax = 5;
    out.checkpoint.next_instruction = 0xb060;
    out.checkpoint.next_target = 0x4d2c;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

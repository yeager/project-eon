#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// Source locations only. A presenter must also obtain admitted localized
// tokens before displaying either stream.
struct MillenniumDosColonyBulletinSource {
    bool accepted = false;
    std::uint16_t bank = 0, name_offset = 0, suffix_offset = 0;
    std::uint16_t name_size = 0, suffix_size = 0, position = 0;
    std::uint8_t colour = 0;
};

// $be44..$be9d reads a type-two queue entry from $da46. The
// $153 suffix follows the bank name, with no $ff high-byte branch.
[[nodiscard]] inline MillenniumDosColonyBulletinSource
plan_millennium_dos_colony_bulletin_source(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, unsigned row) {
    MillenniumDosColonyBulletinSource out;
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation
        || !(sequence.map_function_five || sequence.busy_bulletin_active) || row >= 8
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t segment, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t segment, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(segment, at), hi = byte(segment, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = sequence.game_segment;
    for (unsigned i = 0; i < 0x73U; ++i)
        if (byte(cs, 0xbe3cU + i) != game[0xbd3cU + i]) return out;
    const auto cursor = byte(cs, 0xdad7);
    const auto kind = word(cs, 0xda46U + row * 6U);
    const auto name = word(cs, 0xda48U + row * 6U);
    const auto style = word(cs, 0xda4aU + row * 6U);
    const auto segment = word(cs, 0x0116);
    if (!cursor || *cursor > 8 || kind != 2 || !name || style != 0x153 || !segment || !*segment)
        return out;
    const unsigned suffix_index = 0x153U * 2U;
    const auto suffix = word(*segment, suffix_index);
    if (suffix != 0x1c4f || bank[suffix_index] != 0x4f || bank[suffix_index + 1U] != 0x1c)
        return out;
    const auto owned_string = [&](unsigned at) -> std::optional<std::uint16_t> {
        if (at >= bank.size()) return std::nullopt;
        for (unsigned i = 0; i <= 64 && at + i < bank.size(); ++i) {
            if (byte(*segment, at + i) != bank[at + i]) return std::nullopt;
            const auto c = bank[at + i];
            if (!c) return i ? std::optional{static_cast<std::uint16_t>(i)} : std::nullopt;
            if (c < 0x20 || c >= 0x7f) return std::nullopt;
        }
        return std::nullopt;
    };
    // $bdaa obtains the name using $bce0 from the destination category.
    bool name_owned = false;
    for (unsigned category = 8; category < 46; ++category) {
        const unsigned at = category * 2U;
        const unsigned pointer = bank[at] | (static_cast<unsigned>(bank[at + 1U]) << 8U);
        if (pointer == *name && word(*segment, at) == *name) { name_owned = true; break; }
    }
    const auto name_size = owned_string(*name), suffix_size = owned_string(*suffix);
    if (!name_owned || !name_size || suffix_size != 19) return out;
    out.bank = *segment; out.name_offset = *name; out.suffix_offset = *suffix;
    out.name_size = *name_size; out.suffix_size = *suffix_size;
    out.position = static_cast<std::uint16_t>(0x0602U + (row << 8U));
    out.colour = row < *cursor ? 14 : 7; out.accepted = true;
    return out;
}

} // namespace eon

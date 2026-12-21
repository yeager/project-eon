#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "game_text_localization.hpp"
#include "data/sha256.hpp"

#include <algorithm>

namespace eon {

struct MillenniumDosBulletinRecordPlan {
    bool accepted = false;
    std::string error;
    bool empty = false;
    std::uint16_t bank = 0, name_offset = 0, suffix_offset = 0, style = 0, position = 0;
    std::uint8_t colour = 0;
    std::optional<AdmittedGameText> name, suffix;
};

// $be44..$bea6 walks eight six-byte records. The currently admitted
// nonempty case reads its first string from $0116, then draws the style index.
// $157 is reached only by the separate high-byte-$ff branch.
// The actual text and driver calls remain separate from this plan.
[[nodiscard]] inline MillenniumDosBulletinRecordPlan plan_millennium_dos_bulletin_record(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const AdmittedGameText> admitted,
    unsigned row) {
    MillenniumDosBulletinRecordPlan out;
    out.error = "Bulletin record requires an owned source record and localized strings";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation || row >= 8
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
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
    if (!cursor || *cursor > 8 || !kind) return out;
    out.position = static_cast<std::uint16_t>(0x0602U + (row << 8U));
    out.colour = row < *cursor ? 14 : 7;
    if (!*kind || *kind >= 4) {
        out.empty = true; out.accepted = true; out.error.clear(); return out;
    }
    // Other record kinds select CS or a far pointer. Leave them at
    // their own boundary until their visible streams have been admitted.
    if (*kind != 2) return out;
    const auto name = word(cs, 0xda48U + row * 6U);
    const auto style = word(cs, 0xda4aU + row * 6U);
    const auto bank = word(cs, 0x0116);
    if (!name || !style || (*style != 0x150 && *style != 0x151
            && !(*style == 0x153 && sequence.map_function_five)) || !bank || !*bank) return out;
    const auto suffix = word(*bank, *style * 2U);
    if (!suffix || *suffix != (*style == 0x150 ? 0x1c0f : *style == 0x151 ? 0x1c22 : 0x1c4f)) return out;
    const auto token = [&](std::uint16_t offset, std::string_view required_id)
        -> std::optional<AdmittedGameText> {
        const auto it = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
            return t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && t.source_offset == offset && t.source_size == t.original_text.size()
                && t.source_size > 0 && t.source_size <= 64
                && (required_id.empty() || t.id == required_id);
        });
        if (it == admitted.end()) return std::nullopt;
        for (unsigned i = 0; i < it->source_size; ++i)
            if (byte(*bank, offset + i) != static_cast<std::uint8_t>(it->original_text[i]))
                return std::nullopt;
        if (byte(*bank, offset + static_cast<unsigned>(it->source_size)) != 0) return std::nullopt;
        return *it;
    };
    out.name = token(*name, {});
    out.suffix = token(*suffix, *style == 0x150 ? "millennium.dos.f5.research-complete"
        : *style == 0x151 ? "millennium.dos.f5.production-complete" : "millennium.dos.f5.colony-established");
    if (!out.name || !out.suffix) return out;
    out.bank = *bank; out.name_offset = *name; out.suffix_offset = *suffix; out.style = *style;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

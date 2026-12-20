#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

enum class MillenniumDosEnergyCallKind { position, decimal_byte };
struct MillenniumDosEnergyCall {
    MillenniumDosEnergyCallKind kind;
    std::uint16_t argument;
};
struct MillenniumDosEnergyPlan {
    bool accepted = false;
    std::string error;
    std::vector<MillenniumDosEnergyCall> calls;
    std::uint16_t boundary = 0;
};

struct MillenniumDosEnergyEntry {
    bool accepted = false;
    std::string error;
    std::uint16_t gx_index = 0;
    std::uint16_t transition_argument = 0;
    bool transition_returns_immediately = false;
};

// $834e–$836a. This admits the source of the GX request, not its
// completion. $5b1f and, if needed, $82b7's animated transition must be
// executed by their own owned handlers before entering the drawing plan.
[[nodiscard]] inline MillenniumDosEnergyEntry plan_millennium_dos_energy_entry(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    MillenniumDosEnergyEntry out;
    out.error = "Energy entry requires the owned $76e8 dispatch and base state";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x76e8
        || sequence.next_target != 0x834e || sequence.cx != 0x834e
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    for (const auto& [start, count] : {std::pair{0x76e8U, 2U}, {0x834eU, 0x34U},
             {0x82b7U, 0x1aU}, {0x5b1fU, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0xda20), hi = byte(0xda21);
    if (lo != 0xcc || hi != 0x12) return out;
    const auto source = byte(0x12e5);
    if (!source) return out;
    out.gx_index = 0x0b;
    out.transition_argument = *source;
    out.transition_returns_immediately = *source < 3;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $8382–$8428, after the separately owned GX, bank $d1/$d2,
// video and cursor calls. Positions are the packed $7c13 values.
// This plans calls in source order. It does not execute them or change memory.
// A caller must finish each drawing call before advancing to the next one.
[[nodiscard]] inline MillenniumDosEnergyPlan plan_millennium_dos_energy_panel(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t segment, std::uint16_t instruction) {
    MillenniumDosEnergyPlan out;
    out.error = "Energy panel requires owned $8382 code, English bank and base record";
    if (!segment || instruction != 0x8382 || game.size() != 54391 || bank.size() != 12494
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t seg, unsigned offset) -> std::optional<std::uint8_t> {
        if (offset > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(offset));
    };
    const auto word = [&](std::uint16_t seg, unsigned offset) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, offset), hi = byte(seg, offset + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0xa7U; ++i)
        if (byte(segment, 0x8382U + i) != game[0x8282U + i]) return out;
    if (byte(segment, 0x75a8) != 0x0b || word(segment, 0x75a6) != 0x3077) return out;
    const auto record = word(segment, 0xda20), bank_segment = word(segment, 0x0116);
    if (!record || *record != 0x12cc || !bank_segment || !*bank_segment) return out;
    // The two fixed streams must be present in their admitted runtime segment.
    for (const auto id : {0xd1U, 0xd2U}) {
        const auto offset = static_cast<unsigned>(bank[id * 2U]) | (static_cast<unsigned>(bank[id * 2U + 1U]) << 8U);
        if (offset >= bank.size() || word(*bank_segment, id * 2U) != offset) return out;
        unsigned pos = offset;
        bool terminated = false;
        for (unsigned n = 0; n < 128 && pos < bank.size(); ++n) {
            const auto op = bank[pos];
            if (byte(*bank_segment, pos++) != op) return out;
            if (!op) { terminated = true; break; }
            const unsigned extra = op == 0x10 || op == 0x11 ? 1U
                : op == 0x12 || op == 0x16 || op == 0x1a ? 2U : 0U;
            for (unsigned j = 0; j < extra; ++j, ++pos)
                if (pos >= bank.size() || byte(*bank_segment, pos) != bank[pos]) return out;
        }
        if (!terminated) return out;
    }
    using K = MillenniumDosEnergyCallKind;
    out.calls = {};
    for (unsigned n = 0; n < 10; ++n) {
        const auto value = byte(segment, *record + 0x7eU + n);
        if (!value) { out.calls.clear(); return out; }
        out.calls.push_back({K::position, static_cast<std::uint16_t>(0x0e07U + n * 0x100U)});
        out.calls.push_back({K::decimal_byte, *value});
    }
    // The following flush precedes source-label selection at $83cc.
    // That label and the remaining numeric fields are separate boundaries.
    out.calls.push_back({K::position, 0x0700});
    out.boundary = 0x83cc;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_planet_info.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// Presentation progress belongs to one opening of the panel, not to the map.
inline void reset_millennium_dos_planet_presentation(MillenniumDosPostGxSequenceCheckpoint& sequence) {
    sequence.planet_text_phase = sequence.planet_label = sequence.planet_glyph = 0;
    sequence.planet_drawn = {};
    sequence.planet_background = {};
    sequence.planet_indexed_drawn = {};
    sequence.planet_life_index = 0;
    sequence.planet_indexed_background = {};
    sequence.planet_indexed_second_background.clear();
    sequence.planet_decimal_field = 0;
}

struct MillenniumDosPlanetGxRequest {
    std::uint16_t call, index;
};
struct MillenniumDosPlanetGxPlan {
    bool accepted = false;
    std::string error;
    std::vector<MillenniumDosPlanetGxRequest> requests;
    std::uint16_t boundary = 0;
};

// $843c calls $5b1f once for $0c, then conditionally for $21 onward.
// The signed directory count and each requested index remain bounded.
[[nodiscard]] inline MillenniumDosPlanetGxPlan plan_millennium_dos_planet_info_gx(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    MillenniumDosPlanetGxPlan out;
    out.error = "Planet GX requires the owned map dispatch, source record and library";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || !((sequence.next_instruction == 0x76e8 && sequence.next_target == 0x843c
                && !sequence.map_navigation && !sequence.map_planet_panel && !sequence.status_action_video)
            || (sequence.map_navigation && sequence.map_planet_panel && sequence.next_instruction == 0x843f
                && sequence.next_target == 0x5b1f && sequence.ax == 0x0c))
        || sequence.cx != 0x843c || game.size() != 54391 || gx.size() != 312748
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(gx)) != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x76e8U, 2U}, {0x843cU, 0x4aU}, {0x5b1fU, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto count = byte(0x12d4);
    if (byte(0xda05) != 4 || byte(0x07d8) != 0 || byte(0xda1f) != 0
        || byte(0x75aa) != 0x3c || byte(0x75ab) != 0x84
        || byte(0xda20) != 0xcc || byte(0xda21) != 0x12
        || byte(0x12e5) != 0 || !count || *count > 148
        || byte(0x105c) != 180 || byte(0x105d) != 0) return out;
    const auto admit = [&](unsigned index) {
        constexpr unsigned directory = 0x4bd3c;
        const unsigned entry = directory + index * 12U;
        if (index >= 180 || entry + 12U > gx.size()) return false;
        const std::uint32_t at = gx[entry] | (static_cast<std::uint32_t>(gx[entry + 1U]) << 8U)
            | (static_cast<std::uint32_t>(gx[entry + 2U]) << 16U)
            | (static_cast<std::uint32_t>(gx[entry + 3U]) << 24U);
        return at >= 6 && at <= directory - 28U;
    };
    if (!admit(0x0c)) return out;
    out.requests.push_back({0x843f, 0x0c});
    if (*count >= 2) for (unsigned i = 0; i <= static_cast<unsigned>(*count) - 2U; ++i) {
        const unsigned index = 0x21U + i;
        if (!admit(index)) { out.requests.clear(); return out; }
        out.requests.push_back({0x845c, static_cast<std::uint16_t>(index)});
    }
    out.boundary = 0x8471; out.accepted = true; out.error.clear(); return out;
}

enum class MillenniumDosPlanetInfoCallKind { position, digit, indexed_text, decimal_word };
struct MillenniumDosPlanetInfoCall {
    MillenniumDosPlanetInfoCallKind kind;
    std::uint16_t instruction, argument;
};
struct MillenniumDosPlanetInfoNumbersPlan {
    bool accepted = false;
    std::string error;
    std::vector<MillenniumDosPlanetInfoCall> calls;
    std::uint16_t boundary = 0;
};

// After $8477 returns, $8489..$84e6 alternates the $7c12
// positioning stream with values from the same record. This plans calls in
// order. It does not imply that the text or decimal calls have executed.
[[nodiscard]] inline MillenniumDosPlanetInfoNumbersPlan plan_millennium_dos_planet_info_numbers(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::uint16_t data,
    std::uint16_t instruction, std::uint16_t target, std::uint16_t ax) {
    MillenniumDosPlanetInfoNumbersPlan out;
    out.error = "Planet values require the owned $8477 return and source record";
    const auto labels = plan_millennium_dos_planet_info_text(game, bank, memory, cs, data, instruction, target, ax);
    if (!labels.accepted) return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (unsigned i = 0; i < 0x70U; ++i)
        if (byte(0x8489U + i) != game[0x8389U + i]) return out;
    if (byte(0x7c12) != 0x16 || byte(0x7c15) != 0x10 || byte(0x7c17) != 0)
        return out;
    const auto number = byte(0x12d4), life = byte(0x12cd), lo = byte(0x12ce), hi = byte(0x12cf);
    const auto flag = byte(0x12d2), pophi = byte(0x12d5), nlo = byte(0x12cc);
    if (!number || !life || !lo || !hi || !flag || !pophi || !nlo
        || *number > 9) return out; // $70a emits one glyph, admitted here for decimal digits only.
    const unsigned text1 = 0xe0U + (static_cast<unsigned>(*lo) | (static_cast<unsigned>(*hi) << 8U));
    const unsigned text2 = 0x70U + *life;
    if (text1 > 0xffffU || text1 * 2U + 1U >= bank.size() || text2 * 2U + 1U >= bank.size()) return out;
    const auto bank_word_owned = [&](unsigned at) {
        return at + 1U < bank.size()
            && memory.read_dos_owned_byte(data, static_cast<std::uint16_t>(at)) == bank[at]
            && memory.read_dos_owned_byte(data, static_cast<std::uint16_t>(at + 1U)) == bank[at + 1U];
    };
    if (!bank_word_owned(text1 * 2U) || !bank_word_owned(text2 * 2U)
        || (*flag && !bank_word_owned(0x15dU * 2U))) return out;
    using K = MillenniumDosPlanetInfoCallKind;
    out.calls = {{K::position, 0x8489, 0x140c}, {K::digit, 0x8497, *number},
        {K::position, 0x84a2, 0x150c}, {K::indexed_text, 0x84ab, static_cast<std::uint16_t>(text1)},
        {K::position, 0x84b6, 0x160c}, {K::indexed_text, 0x84c1, static_cast<std::uint16_t>(text2)},
        {K::position, 0x84cc, 0x170c}, {K::decimal_word, 0x84d6, static_cast<std::uint16_t>(*nlo * 100U)},
        {K::position, 0x84e0, 0x180c},
        {K::decimal_word, 0x84e6, static_cast<std::uint16_t>(*number | (static_cast<unsigned>(*pophi) << 8U))}};
    if (*flag) { out.calls.push_back({K::indexed_text, 0x84f3, 0x15d}); out.boundary = 0x84f6; }
    else out.boundary = 0x84f6;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

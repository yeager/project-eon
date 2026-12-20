#pragma once

#include "engine/native_runtime_memory.hpp"
#include "engine/millennium_dos_energy_text_plan.hpp"
#include "data/sha256.hpp"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosEnergyNumberRow {
    std::uint16_t source_offset = 0, position = 0;
    std::uint8_t value = 0, initial_format = 0;
    std::array<std::uint8_t, 3> glyphs{};
    std::uint8_t glyph_count = 0;
};

struct MillenniumDosEnergyNumbersPlan {
    bool accepted = false;
    std::string error;
    std::array<MillenniumDosEnergyNumberRow, 10> rows{};
    std::uint16_t text_index = 0, text_position = 0x0700;
    std::uint16_t saved_first = 0, saved_second = 0;
    std::uint8_t final_format = 0;
};

struct MillenniumDosEnergyIndexedTextPlan {
    bool accepted = false;
    std::string error;
    std::vector<MillenniumDosEnergyTextEvent> events;
};

struct MillenniumDosEnergyDecimal {
    std::array<std::uint8_t, 5> glyphs{};
    std::uint8_t count = 0;
};

// $6e2/$6f6. Leading positions consult $6db; the units digit clears it.
[[nodiscard]] inline MillenniumDosEnergyDecimal format_millennium_dos_energy_decimal(
    std::uint16_t value, std::uint8_t format, bool word) {
    MillenniumDosEnergyDecimal out;
    if (format > 2 || (!word && value > 255)) return out;
    unsigned remainder = value;
    constexpr std::array<unsigned, 4> divisors{10000, 1000, 100, 10};
    for (unsigned i = word ? 0U : 2U; i < divisors.size(); ++i) {
        const auto digit = remainder / divisors[i]; remainder %= divisors[i];
        if (digit) { format = 1; out.glyphs[out.count++] = static_cast<std::uint8_t>('0' + digit); }
        else if (format != 2) out.glyphs[out.count++] = static_cast<std::uint8_t>(format ? '0' : ' ');
    }
    out.glyphs[out.count++] = static_cast<std::uint8_t>('0' + remainder);
    return out;
}

// $68a and the nested $1a call at $7bd. This produces source events only.
// Visible strings require their own localization admission before presentation.
[[nodiscard]] inline MillenniumDosEnergyIndexedTextPlan plan_millennium_dos_energy_indexed_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t game_segment, std::uint16_t bank_segment,
    std::uint16_t index) {
    MillenniumDosEnergyIndexedTextPlan out;
    out.error = "Energy indexed text requires owned $68a/$5f7 code and English bank";
    if (!game_segment || !bank_segment || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
        != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t segment, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x068aU, 0x1cU}, {0x05f1U, 0x20U}, {0x07bdU, 0x16U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(game_segment, start + i) != game[start - 0x100U + i]) return out;
    if (byte(game_segment, 0x0116) != static_cast<std::uint8_t>(bank_segment)
        || byte(game_segment, 0x0117) != static_cast<std::uint8_t>(bank_segment >> 8U)) return out;
    const auto owned = [&](unsigned at) { return at < bank.size() && byte(bank_segment, at) == bank[at]; };
    using K = MillenniumDosEnergyTextKind;
    unsigned operations = 0;
    const auto parse = [&](auto&& self, unsigned selected, unsigned depth) -> bool {
        const unsigned table = selected * 2U;
        if (depth >= 8 || !owned(table) || !owned(table + 1U)) return false;
        unsigned pos = bank[table] | (static_cast<unsigned>(bank[table + 1U]) << 8U);
        const unsigned start = pos;
        while (pos - start < 128U && out.events.size() < 512U && owned(pos)) {
            if (++operations > 512U) return false;
            const auto at = static_cast<std::uint16_t>(pos);
            const auto op = bank[pos++];
            if (!op) return true;
            if (op == 0x10 || op == 0x11) {
                if (!owned(pos)) return false;
                out.events.push_back({op == 0x10 ? K::foreground : K::background, at, bank[pos++]});
            } else if (op == 0x16 || op == 0x1a) {
                if (!owned(pos) || !owned(pos + 1U)) return false;
                const auto value = static_cast<std::uint16_t>(bank[pos] | (static_cast<unsigned>(bank[pos + 1U]) << 8U));
                if (op == 0x16) out.events.push_back({K::position, at, value});
                else if (!self(self, (static_cast<unsigned>(bank[pos]) << 8U) | bank[pos + 1U], depth + 1U)) return false;
                pos += 2U;
            } else if (op == 0x12) {
                if (!owned(pos) || !owned(pos + 1U) || !bank[pos] || bank[pos + 1U] < 0x20) return false;
                const auto count = bank[pos++], glyph = bank[pos++];
                if (out.events.size() + count > 512U) return false;
                for (unsigned i = 0; i < count; ++i)
                    out.events.push_back({K::glyph, at, glyph, static_cast<std::uint8_t>(i)});
            } else if (op >= 0x20) out.events.push_back({K::glyph, at, op});
            else return false;
        }
        return false;
    };
    if (!parse(parse, index, 0)) { out.events.clear(); return out; }
    out.accepted = true; out.error.clear(); return out;
}

// $8382..$83e4. The $6f6 entry formats an unsigned byte with three
// positions. It does not initialize $6db on entry. The final digit clears it.
// This plan leaves drawing and the indexed $68a stream to the caller.
[[nodiscard]] inline MillenniumDosEnergyNumbersPlan plan_millennium_dos_energy_numbers(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction, std::uint16_t target) {
    MillenniumDosEnergyNumbersPlan out;
    out.error = "Energy numbers require owned $8382 code, state and format byte";
    if (!segment || instruction != 0x8382 || target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8382U, 0x63U}, {0x06dcU, 0x61U},
             {0x05e9U, 0x28U}, {0x068aU, 0x1cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto state = word(0xda20);
    const auto format = byte(0x06db);
    if (!state || !*state || !format || *format > 2 || byte(0xda05) != 4
        || byte(0x7c12) != 0x16 || byte(0x7c15) != 0x10 || byte(0x7c17) != 0) return out;
    std::uint8_t flag = *format;
    for (unsigned n = 0; n < out.rows.size(); ++n) {
        auto& row = out.rows[n];
        const unsigned at = static_cast<unsigned>(*state) + 0x7eU + n;
        const auto value = byte(at);
        if (!value) return out;
        row.source_offset = static_cast<std::uint16_t>(at);
        row.position = static_cast<std::uint16_t>(0x0e07U + n * 0x100U);
        row.value = *value; row.initial_format = flag;
        unsigned remainder = *value;
        for (const unsigned divisor : {100U, 10U}) {
            const auto digit = remainder / divisor;
            remainder %= divisor;
            if (digit) {
                flag = 1;
                row.glyphs[row.glyph_count++] = static_cast<std::uint8_t>('0' + digit);
            } else if (flag != 2) {
                row.glyphs[row.glyph_count++] = static_cast<std::uint8_t>(flag ? '0' : ' ');
            }
        }
        row.glyphs[row.glyph_count++] = static_cast<std::uint8_t>('0' + remainder);
        flag = 0;
    }
    const unsigned base = static_cast<unsigned>(*state) + 0x12U;
    const auto choice = byte(base + 7U);
    const auto first = word(base), second = word(base + 2U);
    if (!choice || !first || !second) return out;
    out.text_index = static_cast<std::uint16_t>(*choice ? *choice + 0x51U : 0x5cU);
    out.saved_first = *first; out.saved_second = *second;
    out.final_format = flag; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"
#include <array>
#include <string_view>

namespace eon {

struct MillenniumDosEnergyLabel {
    std::string_view key;
    std::uint16_t offset, size, x, y;
};
inline constexpr std::array<MillenniumDosEnergyLabel, 14> millennium_dos_energy_labels{{
    {"millennium.dos.energy.power-source", 0x0da0, 13, 0, 48},
    {"millennium.dos.energy.output", 0x0db0, 7, 0, 72},
    {"millennium.dos.energy.demand", 0x0dba, 7, 0, 88},
    {"millennium.dos.energy.stores", 0x0dce, 6, 64, 104},
    {"millennium.dos.energy.mark-01", 0x0ddc, 6, 16, 112},
    {"millennium.dos.energy.mark-02", 0x0de5, 6, 16, 120},
    {"millennium.dos.energy.mark-03", 0x0dee, 6, 16, 128},
    {"millennium.dos.energy.mark-04", 0x0df7, 6, 16, 136},
    {"millennium.dos.energy.mark-05", 0x0e00, 6, 16, 144},
    {"millennium.dos.energy.mark-06", 0x0e09, 6, 16, 152},
    {"millennium.dos.energy.mark-07", 0x0e12, 6, 16, 160},
    {"millennium.dos.energy.mark-08", 0x0e1b, 6, 16, 168},
    {"millennium.dos.energy.mark-09", 0x0e24, 6, 16, 176},
    {"millennium.dos.energy.mark-10", 0x0e2d, 6, 16, 184},
}};

enum class MillenniumDosEnergyTextKind { position, foreground, background, glyph };
struct MillenniumDosEnergyTextEvent {
    MillenniumDosEnergyTextKind kind;
    std::uint16_t source_offset;
    std::uint16_t value;
    std::uint8_t repeat_index = 0;
};
struct MillenniumDosEnergyTextPlan {
    bool accepted = false;
    std::string error;
    std::vector<MillenniumDosEnergyTextEvent> events;
};

// $05f1/$05f7, limited to the two fixed English energy streams. This is a
// source-event plan, not a framebuffer or a substitute for the EGA driver.
// Repeated glyphs retain the source opcode and an index for each invocation.
[[nodiscard]] inline MillenniumDosEnergyTextPlan plan_millennium_dos_energy_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t game_segment,
    std::uint16_t bank_segment, std::uint16_t index) {
    MillenniumDosEnergyTextPlan out;
    out.error = "Energy text requires owned $05f1 code and English bank $d1/$d2";
    if (!game_segment || !bank_segment || (index != 0xd1 && index != 0xd2)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t segment, unsigned offset) -> std::optional<std::uint8_t> {
        if (offset > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(offset));
    };
    for (const auto& [start, count] : {std::pair{0x05f1U, 0x75U}, {0x0666U, 0x1bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(game_segment, start + i) != game[start - 0x100U + i]) return out;
    if (byte(game_segment, 0x0116) != static_cast<std::uint8_t>(bank_segment)
        || byte(game_segment, 0x0117) != static_cast<std::uint8_t>(bank_segment >> 8U)
        || byte(game_segment, 0xda05) != 4) return out;
    const unsigned table = index * 2U;
    unsigned pos = bank[table] | (static_cast<unsigned>(bank[table + 1U]) << 8U);
    const unsigned start = pos;
    const auto owned = [&](unsigned at) { return at < bank.size() && byte(bank_segment, at) == bank[at]; };
    if (!owned(table) || !owned(table + 1U)) return out;
    using K = MillenniumDosEnergyTextKind;
    for (unsigned count = 0; count < 128 && pos - start < 128; ++count) {
        if (!owned(pos)) break;
        const auto at = static_cast<std::uint16_t>(pos);
        const auto op = bank[pos++];
        if (!op) { out.accepted = true; out.error.clear(); return out; }
        if (op == 0x10 || op == 0x11) {
            if (!owned(pos)) break;
            out.events.push_back({op == 0x10 ? K::foreground : K::background, at, bank[pos++]});
        } else if (op == 0x16) {
            if (!owned(pos) || !owned(pos + 1U)) break;
            const auto value = static_cast<std::uint16_t>(bank[pos] | (static_cast<unsigned>(bank[pos + 1U]) << 8U));
            out.events.push_back({K::position, at, value}); pos += 2U;
        } else if (op == 0x12) {
            if (!owned(pos) || !owned(pos + 1U) || !bank[pos] || bank[pos + 1U] < 0x20) break;
            const auto repeats = bank[pos++], glyph = bank[pos++];
            for (unsigned i = 0; i < repeats; ++i)
                out.events.push_back({K::glyph, at, glyph, static_cast<std::uint8_t>(i)});
        } else if (op >= 0x20) out.events.push_back({K::glyph, at, op});
        else break;
    }
    out.events.clear();
    return out;
}

} // namespace eon

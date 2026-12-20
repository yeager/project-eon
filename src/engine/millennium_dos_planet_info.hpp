#pragma once

#include "engine/millennium_dos_energy_number_draw.hpp"

namespace eon {

struct MillenniumDosPlanetInfoLabel {
    std::string_view key;
    std::uint16_t offset, position;
};
inline constexpr std::array<MillenniumDosPlanetInfoLabel, 5> millennium_dos_planet_info_labels{{
    {"millennium.dos.planet.nodules", 0x0d55, 0x1400},
    {"millennium.dos.planet.atmosphere", 0x0d63, 0x1500},
    {"millennium.dos.planet.life-type", 0x0d71, 0x1600},
    {"millennium.dos.planet.capacity", 0x0d7f, 0x1700},
    {"millennium.dos.planet.population", 0x0d8d, 0x1800}
}};

struct MillenniumDosPlanetInfoTextPlan {
    bool accepted = false;
    std::string error;
    std::array<MillenniumDosPlanetInfoLabel, 5> labels{};
};

// $741 converts the stream's packed row/column to the EG6 cursor.
[[nodiscard]] inline MillenniumDosEnergyNumberDraw position_millennium_dos_planet_info(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::uint16_t eg6,
    std::uint16_t position) {
    MillenniumDosEnergyNumberDraw out;
    out.error = "Planet information position requires owned $741 and EG6 state";
    bool admitted = false;
    for (const auto& label : millennium_dos_planet_info_labels) admitted |= label.position == position;
    if (!admitted || !cs || !eg6 || game.size() != 54391 || driver.size() != 2040
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x073cU, 0x42U}, {0x04efU, 0x2aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (byte(cs, 0xda05) != 4 || byte(0, 0x024c) != 0 || byte(0, 0x024d) != 0
        || byte(0, 0x024e) != static_cast<std::uint8_t>(eg6)
        || byte(0, 0x024f) != static_cast<std::uint8_t>(eg6 >> 8U)) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), eg6, eg6, 0});
        const auto handler = session.profile().handler_offsets[3];
        for (unsigned i = 0; i < 17; ++i) if (byte(eg6, handler + i) != driver[handler + i]) return out;
        const auto cursor = static_cast<std::uint16_t>((position >> 8U) * 640U);
        const auto call = session.observe_call({1, eg6, handler, 3, 0, cursor, 0});
        out.effects = {"millennium-planet-position-" + std::to_string(memory.revision()), true, {}};
        for (const auto& w : call.writes) out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
            w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, w.value});
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

// $843c selects GX $0c and may add $21+ sprites before $8477 calls $68a
// with $d0. Only the source-zero, fewer-than-two-sprites branch is admitted.
[[nodiscard]] inline MillenniumDosPlanetInfoTextPlan plan_millennium_dos_planet_info_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::uint16_t data,
    std::uint16_t instruction, std::uint16_t target, std::uint16_t ax) {
    MillenniumDosPlanetInfoTextPlan out;
    out.error = "Planet information requires the owned $8477 caller and English $d0 stream";
    if (!cs || !data || instruction != 0x8477 || target != 0x068a || ax != 0xd0
        || game.size() != 54391 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x843cU, 0x4aU}, {0x068aU, 0x1cU}, {0x05f1U, 0x20U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (word(cs, 0x0116) != data || byte(cs, 0xda05) != 4 || word(cs, 0xda20) != 0x12cc
        || byte(cs, 0x12e5) != 0 || !byte(cs, 0x12d4) || *byte(cs, 0x12d4) >= 2
        || byte(cs, 0x75a8) != 1 || word(cs, 0x75a6) != 0x306f
        || word(data, 0x1a0) != 0x0d4e) return out;
    for (unsigned at = 0x0d4e; at <= 0x0d98; ++at) if (byte(data, at) != bank[at]) return out;
    if (bank[0x0d4e] != 0x10 || bank[0x0d4f] != 14 || bank[0x0d50] != 0x11 || bank[0x0d51] != 0
        || bank[0x0d98] != 0) return out;
    for (const auto& label : millennium_dos_planet_info_labels) {
        const unsigned p = label.offset - 3U;
        if (bank[p] != 0x16 || (bank[p + 1U] | (static_cast<unsigned>(bank[p + 2U]) << 8U)) != label.position)
            return out;
        for (unsigned i = 0; i < 11; ++i) if (bank[label.offset + i] < 0x20 || bank[label.offset + i] >= 0x80) return out;
    }
    out.labels = millennium_dos_planet_info_labels; out.accepted = true; out.error.clear(); return out;
}

// One transparent EG6 glyph. Capture the full preimage before the first
// glyph so localized presentation can restore the underlying native pixels.
[[nodiscard]] inline MillenniumDosEnergyNumberDraw draw_millennium_dos_planet_info_glyph(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t cs,
    std::uint16_t data, std::uint16_t eg6, unsigned label_index, unsigned glyph_index) {
    MillenniumDosEnergyNumberDraw out;
    out.error = "Planet information glyph requires the owned label and cursor";
    if (label_index >= 5 || glyph_index >= 11) return out;
    const auto plan = plan_millennium_dos_planet_info_text(game, bank, memory, cs, data, 0x8477, 0x068a, 0xd0);
    if (!plan.accepted) { out.error = plan.error; return out; }
    const auto& label = plan.labels[label_index];
    const auto byte = [&](std::uint16_t seg, unsigned at) {
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto lo = byte(eg6, 0x20), hi = byte(eg6, 0x21);
    const auto bglo = byte(eg6, 0x68a), bghi = byte(eg6, 0x68b);
    const unsigned cursor = (label.position >> 8U) * 640U + glyph_index * 2U;
    if (!lo || !hi || (*lo | (static_cast<unsigned>(*hi) << 8U)) != cursor || bglo != 8 || bghi != 6) return out;
    auto draw = draw_millennium_dos_energy_ega_glyph(game, driver, memory, vga, cs, eg6,
        bank[label.offset + glyph_index], true);
    if (!draw.accepted) return draw;
    if (!glyph_index) {
        draw.background_pixels.reserve(176U * 8U);
        for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < 22; ++x) {
            std::array<std::optional<std::uint8_t>, 4> planes;
            for (unsigned p = 0; p < 4; ++p) planes[p] = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                static_cast<std::uint16_t>(p), cursor + y * 80U + x});
            for (const auto& plane : planes) if (!plane) { out.error = "Planet label preimage is not owned"; return out; }
            for (unsigned bit = 0; bit < 8; ++bit) {
                std::uint8_t pixel = 0;
                for (unsigned p = 0; p < 4; ++p) pixel |= static_cast<std::uint8_t>(((*planes[p] >> (7U - bit)) & 1U) << p);
                draw.background_pixels.push_back(pixel);
            }
        }
    }
    return draw;
}

} // namespace eon

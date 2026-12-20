#pragma once

#include "engine/millennium_dos_energy_numbers.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

namespace eon {

struct MillenniumDosEnergyNumberDraw {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
    std::vector<std::uint8_t> background_pixels;
};

// $741 positions the cursor for the fixed numeric rows and $83b4 label.
// Only these source positions are admitted. The driver owns the cursor.
[[nodiscard]] inline MillenniumDosEnergyNumberDraw position_millennium_dos_energy_number(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, std::uint16_t game_segment, std::uint16_t driver_segment,
    std::uint16_t position) {
    MillenniumDosEnergyNumberDraw out;
    out.error = "Energy numeric position requires owned $741 and EG6 state";
    const bool row = (position & 0xffU) == 7U && (position >> 8U) >= 14U && (position >> 8U) <= 23U;
    if ((!row && position != 0x0700 && position != 0x0907 && position != 0x090c
            && position != 0x0b07 && position != 0x0b0c)
        || !game_segment || !driver_segment || game.size() != 54391 || driver.size() != 2040
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x073cU, 0x42U}, {0x04efU, 0x2aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(game_segment, start + i) != game[start - 0x100U + i]) return out;
    if (byte(game_segment, 0xda05) != 4 || byte(0, 0x024c) != 0 || byte(0, 0x024d) != 0
        || byte(0, 0x024e) != static_cast<std::uint8_t>(driver_segment)
        || byte(0, 0x024f) != static_cast<std::uint8_t>(driver_segment >> 8U)) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto handler = session.profile().handler_offsets[3];
        for (unsigned i = 0; i < 17; ++i) if (byte(driver_segment, handler + i) != driver[handler + i]) return out;
        const auto cursor = static_cast<std::uint16_t>((position >> 8U) * 640U + (position & 0xffU) * 2U);
        const auto call = session.observe_call({1, driver_segment, handler, 3, 0, cursor, 0});
        out.effects = {"millennium-energy-number-position-" + std::to_string(memory.revision()), true, {}};
        for (const auto& w : call.writes) out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
            w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, w.value});
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

// $68a selects transparent text (INT 93h AH=2). The source-zero path selects
// $5c and twice selects $3f for the unit. These fixed streams are admitted.
[[nodiscard]] inline MillenniumDosEnergyNumberDraw draw_millennium_dos_energy_label_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t game_segment,
    std::uint16_t bank_segment, std::uint16_t driver_segment, std::uint16_t source_offset,
    std::uint8_t repeat_index, bool unit) {
    MillenniumDosEnergyNumberDraw out;
    out.error = "Energy label text requires owned $68a/$77e, bank and EG6 state";
    if (!game_segment || !bank_segment || !driver_segment || game.size() != 54391 || bank.size() != 12494
        || driver.size() != 2040 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed
        || !(unit ? (source_offset >= 0x05be && source_offset < 0x05c0 && !repeat_index)
            : ((source_offset >= 0x06c3 && source_offset < 0x06cc && !repeat_index)
                || (source_offset == 0x06cc && repeat_index < 5)))) return out;
    constexpr unsigned required = (1U << 1U) | (1U << 5U) | (1U << 8U);
    if (vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (vga.ega_mode_graphics_controller_known_mask & required) != required
        || vga.ega_mode_graphics_controller_registers[1] || (vga.ega_mode_graphics_controller_registers[5] & 0x0bU)
        || vga.ega_mode_graphics_controller_registers[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto matches = [&](std::uint16_t seg, unsigned at, std::span<const std::uint8_t> bytes) {
        for (unsigned i = 0; i < bytes.size(); ++i) if (byte(seg, at + i) != bytes[i]) return false;
        return true;
    };
    const unsigned label_start = unit ? 0x05beU : 0x06c3U;
    const unsigned label_size = unit ? 2U : 9U;
    if (word(game_segment, 0x0116) != bank_segment || word(bank_segment, unit ? 0x7e : 0xb8) != label_start
        || byte(game_segment, 0x05c8) != 1 || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment
        || !matches(bank_segment, label_start, bank.subspan(label_start, unit ? 3U : 13U))
        || !matches(game_segment, 0x068a, game.subspan(0x58a, 0x1c))
        || !matches(game_segment, 0x077e, game.subspan(0x67e, 0x3f))
        || !matches(driver_segment, 0, driver.first(31))
        || !matches(driver_segment, 0x27, driver.subspan(0x27, 20))) return out;
    const auto cursor = word(driver_segment, 0x20), page = word(driver_segment, 0x22);
    const auto fg = word(driver_segment, 0x688), bg = word(driver_segment, 0x68a);
    if (!cursor || *cursor > 15438 || !page || fg != 0x0678 || bg != 0x0608) return out;
    const unsigned advance = 2U * (source_offset == 0x06cc ? 9U + repeat_index : source_offset - label_start);
    const unsigned first_cursor = unit ? 72U * 80U + 24U : 56U * 80U;
    if (*cursor != first_cursor + advance && !(unit && *cursor == 88U * 80U + 24U + advance)) return out;
    const auto glyph = source_offset == 0x06cc ? bank[0x06ce] : bank[source_offset];
    if (glyph < 0x20 || glyph >= 0x80) return out;
    const unsigned source = 0x58U + (glyph - 0x20U) * 16U;
    if (source + 16U > driver.size() || !matches(driver_segment, source, driver.subspan(source, 16))) return out;
    try {
        if (source_offset == label_start) {
            if (unit ? (*cursor != 72U * 80U + 24U && *cursor != 88U * 80U + 24U)
                     : *cursor != 56U * 80U) return out;
            out.background_pixels.reserve(label_size * 16U * 8U);
            for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < label_size * 2U; ++x) {
                std::array<std::optional<std::uint8_t>, 4> planes;
                for (unsigned p = 0; p < 4; ++p)
                    planes[p] = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                        static_cast<std::uint16_t>(p), *cursor + y * 80U + x});
                for (const auto& plane : planes) if (!plane) return out;
                for (unsigned bit = 0; bit < 8; ++bit) {
                    std::uint8_t pixel = 0;
                    for (unsigned p = 0; p < 4; ++p)
                        pixel |= static_cast<std::uint8_t>(((*planes[p] >> (7U - bit)) & 1U) << p);
                    out.background_pixels.push_back(pixel);
                }
            }
        }
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto handler = session.profile().handler_offsets[2];
        if (handler + 17U > driver.size() || !matches(driver_segment, handler, driver.subspan(handler, 17))) return out;
        MillenniumDosInt93EgaDrawObservation draw;
        draw.sequence = 1; draw.handler_segment = driver_segment; draw.handler_offset = handler;
        draw.ah = 2; draw.al = glyph; draw.cursor_word = *cursor;
        for (unsigned p = 0; p < 4; ++p) {
            const auto f = word(driver_segment, *fg + p * 2U), b = word(driver_segment, *bg + p * 2U);
            if (!f || !b) return out;
            draw.foreground_plane_words[p] = *f; draw.background_plane_words[p] = *b;
        }
        for (unsigned y = 0; y < 8; ++y) {
            const unsigned at = *cursor + y * 80U;
            const auto lo = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at});
            const auto hi = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at + 1U});
            if (!lo || !hi) return out;
            draw.read_plane0_words[y] = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        }
        const auto rendered = session.observe_ega_draw(draw);
        out.effects = {"millennium-energy-label-glyph-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& w : rendered.driver_writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
            w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
        for (const auto& w : rendered.plane_writes) put({NativeRuntimeAddressSpace::ega_planar, w.plane, w.offset},
            MemoryTransferElementWidth::word, w.value);
        out.ports = rendered.port_writes;
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

[[nodiscard]] inline MillenniumDosEnergyNumberDraw draw_millennium_dos_energy_batteries_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t game_segment,
    std::uint16_t bank_segment, std::uint16_t driver_segment, std::uint16_t source_offset,
    std::uint8_t repeat_index) {
    return draw_millennium_dos_energy_label_text(game, bank, driver, memory, vga, game_segment,
        bank_segment, driver_segment, source_offset, repeat_index, false);
}

[[nodiscard]] inline MillenniumDosEnergyNumberDraw draw_millennium_dos_energy_unit_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t game_segment,
    std::uint16_t bank_segment, std::uint16_t driver_segment, std::uint16_t source_offset) {
    return draw_millennium_dos_energy_label_text(game, bank, driver, memory, vga, game_segment,
        bank_segment, driver_segment, source_offset, 0, true);
}

// $5e9 selects opaque text (AH=1), and $5f1 selects transparent text (AH=2).
// Draw after the position and colour operations have been committed.
[[nodiscard]] inline MillenniumDosEnergyNumberDraw draw_millennium_dos_energy_ega_glyph(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t game_segment, std::uint16_t driver_segment, std::uint8_t glyph,
    bool transparent = false, std::optional<std::uint8_t> expected_foreground = 14) {
    MillenniumDosEnergyNumberDraw out;
    out.error = "Energy numeric glyph requires owned $77e and EG6 state";
    if (glyph < 0x20 || glyph >= 0x80 || !game_segment || !driver_segment
        || game.size() != 54391 || driver.size() != 2040 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed) return out;
    constexpr unsigned required = (1U << 1U) | (1U << 5U) | (1U << 8U);
    if (vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (vga.ega_mode_graphics_controller_known_mask & required) != required
        || vga.ega_mode_graphics_controller_registers[1] || (vga.ega_mode_graphics_controller_registers[5] & 0x0bU)
        || vga.ega_mode_graphics_controller_registers[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto matches = [&](std::uint16_t seg, unsigned at, std::span<const std::uint8_t> bytes) {
        for (unsigned i = 0; i < bytes.size(); ++i) if (byte(seg, at + i) != bytes[i]) return false;
        return true;
    };
    if (byte(game_segment, 0x05c8) != (transparent ? 1 : 0) || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment
        || !matches(game_segment, 0x077e, game.subspan(0x67e, 0x3f))
        || !matches(driver_segment, 0, driver.first(31))
        || !matches(driver_segment, 0x27, driver.subspan(0x27, 20))) return out;
    const auto cursor = word(driver_segment, 0x20), page = word(driver_segment, 0x22);
    const auto fg = word(driver_segment, 0x688), bg = word(driver_segment, 0x68a);
    if (!cursor || *cursor > 15438 || !page || !fg || !bg || *fg < 0x608 || *fg > 0x680
        || (*fg - 0x608U) % 8U || (expected_foreground && *fg != 0x0608U + *expected_foreground * 8U)
        || *bg < 0x608 || *bg > 0x680 || (*bg - 0x608U) % 8U) return out;
    const unsigned source = 0x58U + (glyph - 0x20U) * 16U;
    if (source + 16U > driver.size() || !matches(driver_segment, source, driver.subspan(source, 16))) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto handler = session.profile().handler_offsets[transparent ? 2 : 1];
        if (handler + 17U > driver.size() || !matches(driver_segment, handler, driver.subspan(handler, 17))) return out;
        MillenniumDosInt93EgaDrawObservation draw;
        draw.sequence = 1; draw.handler_segment = driver_segment; draw.handler_offset = handler;
        draw.ah = transparent ? 2 : 1; draw.al = glyph; draw.cursor_word = *cursor;
        for (unsigned p = 0; p < 4; ++p) {
            const auto f = word(driver_segment, *fg + p * 2U), b = word(driver_segment, *bg + p * 2U);
            if (!f || !b) return out;
            draw.foreground_plane_words[p] = *f; draw.background_plane_words[p] = *b;
        }
        if (transparent) for (unsigned y = 0; y < 8; ++y) {
            const unsigned at = *cursor + y * 80U;
            const auto lo = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at});
            const auto hi = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at + 1U});
            if (!lo || !hi) return out;
            draw.read_plane0_words[y] = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        }
        const auto rendered = session.observe_ega_draw(draw);
        out.effects = {"millennium-energy-number-glyph-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& w : rendered.driver_writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
            w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
        for (const auto& w : rendered.plane_writes) put({NativeRuntimeAddressSpace::ega_planar, w.plane, w.offset},
            MemoryTransferElementWidth::word, w.value);
        out.ports = rendered.port_writes;
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

[[nodiscard]] inline MillenniumDosEnergyNumberDraw draw_millennium_dos_energy_number(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t game_segment, std::uint16_t driver_segment, std::uint8_t glyph,
    bool transparent = false) {
    if (glyph != ' ' && (glyph < '0' || glyph > '9')) {
        MillenniumDosEnergyNumberDraw out; out.error = "Energy decimal glyph is outside the admitted range"; return out;
    }
    return draw_millennium_dos_energy_ega_glyph(game, driver, memory, vga,
        game_segment, driver_segment, glyph, transparent);
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_f4_selected_record.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

#include <algorithm>
#include <array>

namespace eon {

struct MillenniumDosF4SelectedTextCall {
    std::uint16_t segment = 0, offset = 0, size = 0;
    std::uint16_t position = 0, index = 0;
    // The first stream only sets the background. Subsequent calls use $068a.
    bool position_first = false, bank_index = false;
};

struct MillenniumDosF4SelectedTextPlan {
    bool accepted = false;
    std::string error;
    std::array<MillenniumDosF4SelectedTextCall, 4> calls{};
    std::uint16_t return_instruction = 0;
};

// $bb12–$bb5e. The plan describes the source calls, including the control
// bytes in the bank streams. The caller must execute each stream and position
// operation before continuing. Other flag branches remain unadmitted.
[[nodiscard]] inline MillenniumDosF4SelectedTextPlan plan_millennium_dos_f4_selected_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t segment,
    std::uint16_t instruction, std::uint16_t target) {
    MillenniumDosF4SelectedTextPlan out;
    out.error = "F4 selected text requires the owned $bb18 caller and English text bank";
    if (!segment || instruction != 0xbb18 || target != 0x05f1 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t seg, std::uint16_t at) { return memory.read_dos_owned_byte(seg, at); };
    const auto word = [&](std::uint16_t seg, std::uint16_t at) -> std::optional<std::uint16_t> {
        if (at == 0xffffU) return std::nullopt;
        const auto lo = byte(seg, at), hi = byte(seg, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xbb12U, 0x4dU}, {0x05f1U, 0x20U},
             {0x068aU, 0x1cU}, {0x073cU, 0x42U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(segment, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto data = word(segment, 0x0116), index = word(segment, 0xbad7), position = word(segment, 0xbacf);
    const auto value = byte(segment, 0xbada);
    const auto body = index && *index >= 8 && *index <= 45
        ? word(segment, static_cast<std::uint16_t>(0x5f9aU + (*index - 8U) * 2U)) : std::nullopt;
    const auto flags = body && *body < 0xffffU ? byte(segment, static_cast<std::uint16_t>(*body + 1U)) : std::nullopt;
    if (byte(segment, 0xda05) != 4 || byte(segment, 0xda13) != 7 || byte(segment, 0xda1e) != 9
        || !data || !*data || !index || *index < 8 || *index > 45 || position != 0x060d
        || word(segment, 0xbacd) != 0 || !value || *value >= 100 || !flags
        || (*value && (*flags & 0x40U) && !(*flags & 0x80U))) return out;
    constexpr std::array<std::uint16_t, 4> sizes{3, 14, 0, 0};
    out.calls[0] = {segment, 0xbacc, sizes[0], 0, 0, false, false};
    const std::array<std::uint16_t, 3> indices{0x130, *index, static_cast<std::uint16_t>(*value ? 0x13e : 0x13d)};
    const std::array<std::uint16_t, 3> positions{0x060d, 0x0130, 0x070d};
    for (unsigned n = 0; n < indices.size(); ++n) {
        const auto at = static_cast<std::size_t>(indices[n]) * 2U;
        if (at + 1U >= bank.size()) return out;
        const auto offset = static_cast<std::uint16_t>(bank[at] | (static_cast<unsigned>(bank[at + 1U]) << 8U));
        if (word(*data, static_cast<std::uint16_t>(at)) != offset || offset >= bank.size()) return out;
        const auto limit = std::min<std::size_t>(bank.size() - offset, 64U);
        std::size_t length = 0;
        while (length < limit) {
            const auto code = bank[offset + length];
            if (byte(*data, static_cast<std::uint16_t>(offset + length)) != code) return out;
            ++length;
            if (!code) break;
            if (code == 0x10 || code == 0x11) {
                if (length >= limit || byte(*data, static_cast<std::uint16_t>(offset + length)) != bank[offset + length]) return out;
                ++length;
            }
        }
        if (!length || length == limit || bank[offset + length - 1U] != 0) return out;
        out.calls[n + 1U] = {*data, offset, static_cast<std::uint16_t>(length), positions[n], indices[n], true, true};
    }
    out.return_instruction = 0xbaa5;
    out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosF4SelectedTextStep {
    bool accepted = false, complete = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
    std::uint16_t next_offset = 0;
};

[[nodiscard]] inline MillenniumDosF4SelectedTextStep prelude_millennium_dos_f4_selected_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, std::uint16_t game_segment, std::uint16_t driver_segment) {
    MillenniumDosF4SelectedTextStep out;
    out.error = "F4 selected text prelude requires the owned $bacc control stream";
    if (!game_segment || !driver_segment || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2040 || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x05f1U, 0x20U}, {0x06c3U, 0x0cU}, {0xbaccU, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(game_segment, start + i) != game[start - 0x100U + i]) return out;
    if (game[0xbaccU - 0x100U] != 0x10 || game[0xbacdU - 0x100U] || game[0xbaceU - 0x100U]
        || byte(0, 0x024c) != 0 || byte(0, 0x024d) != 0
        || byte(0, 0x024e) != static_cast<std::uint8_t>(driver_segment)
        || byte(0, 0x024f) != static_cast<std::uint8_t>(driver_segment >> 8U)) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto handler = session.profile().handler_offsets[4];
        if (handler + 17U > driver.size()) return out;
        for (unsigned i = 0; i < 17; ++i) if (byte(driver_segment, handler + i) != driver[handler + i]) return out;
        const auto call = session.observe_call({1, driver_segment, handler, 4, 0, 0, 0, 0});
        out.effects = {"millennium-f4-selected-prelude-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        put({NativeRuntimeAddressSpace::dos_segmented, game_segment, 0x05c8}, MemoryTransferElementWidth::byte, 1);
        put({NativeRuntimeAddressSpace::dos_segmented, game_segment, 0x011e}, MemoryTransferElementWidth::byte, 0);
        for (const auto& w : call.writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
            w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
        put({NativeRuntimeAddressSpace::dos_segmented, game_segment, 0x05ca}, MemoryTransferElementWidth::word, 0xbacf);
        put({NativeRuntimeAddressSpace::dos_segmented, game_segment, 0x05cc}, MemoryTransferElementWidth::word, game_segment);
        out.accepted = out.complete = true; out.next_offset = 0xbacf; out.error.clear(); return out;
    } catch (const std::exception&) { return out; }
}

// $073c converts the packed row/column for mode $04, then calls INT 93h
// function 3. This operation does not draw a glyph.
[[nodiscard]] inline MillenniumDosF4SelectedTextStep position_millennium_dos_f4_selected_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, std::uint16_t game_segment, std::uint16_t driver_segment,
    std::uint16_t position, bool analysis = false, bool energy = false, bool resource = false,
    bool research = false) {
    MillenniumDosF4SelectedTextStep out;
    out.error = "F4 selected text position requires the owned EGA coordinate and driver";
    constexpr std::array<std::uint16_t, 15> energy_positions{
        0x0600, 0x0900, 0x0b00, 0x0d00, 0x0d04, 0x0e01, 0x0f01, 0x1001,
        0x1101, 0x1201, 0x1301, 0x1401, 0x1501, 0x1601, 0x1701};
    if (!game_segment || !driver_segment || (research
            ? ((position >> 8U) >= 25U || (position >> 8U) * 640U + (position & 255U) * 2U > 15438U) : resource
            ? !((position >> 8U) >= 6U && (position >> 8U) <= 20U
                && ((position & 255U) == 0x14U || (position & 255U) == 0x1eU
                    || (position & 255U) == 0x23U)) : energy
            ? std::ranges::find(energy_positions, position) == energy_positions.end() : analysis
            ? (position != 0x0c10 && position != 0x0d10 && position != 0x0d1a)
            : (position != 0x060d && position != 0x0130 && position != 0x070d))
        || game.size() != 54391 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2040 || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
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
        if (handler + 17U > driver.size()) return out;
        for (unsigned i = 0; i < 17; ++i)
            if (byte(driver_segment, handler + i) != driver[handler + i]) return out;
        const auto cursor = static_cast<std::uint16_t>((position >> 8U) * 8U * 80U + (position & 0xffU) * 2U);
        const auto call = session.observe_call({1, driver_segment, handler, 3, 0, cursor, 0, 0});
        out.effects = {"millennium-f4-selected-position-" + std::to_string(memory.revision()), true, {}};
        for (const auto& w : call.writes) out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
            w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, w.value});
        out.accepted = true; out.complete = true; out.error.clear(); return out;
    } catch (const std::exception&) { return out; }
}

// One $05f7/$077e operation in an admitted $068a bank stream. The caller
// positions the text cursor and enters $05f1 before the first operation.
// Port writes must be committed separately before the next glyph.
[[nodiscard]] inline MillenniumDosF4SelectedTextStep step_millennium_dos_f4_selected_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t game_segment,
    std::uint16_t bank_segment, std::uint16_t driver_segment, std::uint16_t index,
    std::uint16_t offset, bool analysis = false, bool energy = false, std::uint8_t repeat_index = 0,
    bool planet = false, bool resource = false, bool resource_status = false, bool research = false,
    bool secondary_special = false, std::optional<std::uint16_t> industry_stream_start = std::nullopt,
    bool base_slot = false) {
    MillenniumDosF4SelectedTextStep out;
    out.error = "F4 selected text requires owned bank, driver and EGA state";
    out.error = "F4 selected text media identity or mode differs";
    if (!game_segment || !bank_segment || !driver_segment || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || driver.size() != 2040 || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed
        || (secondary_special && index != 0x6e && index != 0x62 && index != 0x6f
            && index != 0x5d && index != 0x5f && index != 0x5e && index != 0x10f
            && index != 0x16c && index != 0x16d && index != 0x108 && index != 0x109
            && index != 0x182 && index != 0x183 && (index < 8 || index > 45))
        || (base_slot && (index < 0xa8 || index > 0xaf) && index != 0xb9)
        || (!secondary_special && !research && !base_slot && index != 0x130 && index != 0x13d && index != 0x13e && index != 0xbf && index != 0xd5
            && !(energy && (index == 0xd1 || index == 0xd2)) && !(planet && index == 0xf1)
            && !(resource && index >= 0xe1 && index <= 0xef)
            && !(resource_status && (index == 0xc4 || index == 0xc5))
            && !(analysis && (index == 0x43 || index == 0x45 || index == 0x47))
            && (index < 8 || index > 45))) return out;
    constexpr unsigned required = (1U << 1U) | (1U << 5U) | (1U << 8U);
    out.error = "F4 selected EGA registers mask=" + std::to_string(vga.ega_mode_graphics_controller_known_mask)
        + " gc=" + std::to_string(vga.ega_mode_graphics_controller_registers[1]) + "/"
        + std::to_string(vga.ega_mode_graphics_controller_registers[5]) + "/"
        + std::to_string(vga.ega_mode_graphics_controller_registers[8]);
    if (vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (vga.ega_mode_graphics_controller_known_mask & required) != required
        || vga.ega_mode_graphics_controller_registers[1] || (vga.ega_mode_graphics_controller_registers[5] & 3U)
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
    const auto matches = [&](std::uint16_t seg, unsigned at, std::span<const std::uint8_t> expected) {
        for (std::size_t i = 0; i < expected.size(); ++i)
            if (byte(seg, at + static_cast<unsigned>(i)) != expected[i]) return false;
        return true;
    };
    out.error = "F4 selected text code or vector detached";
    if (word(game_segment, 0x0116) != bank_segment || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment
        || byte(game_segment, 0x05c8) != (resource_status || secondary_special ? 0 : 1) || !matches(game_segment, 0x05f1, game.subspan(0x4f1, 0x20))
        || !matches(game_segment, 0x077e, game.subspan(0x67e, 0x3f))
        || !matches(driver_segment, 0, driver.first(31)) || !matches(driver_segment, 0x27, driver.subspan(0x27, 20))) return out;
    out.error = "F4 selected text stream detached index=" + std::to_string(index) + " offset=" + std::to_string(offset);
    const auto at = static_cast<unsigned>(index) * 2U;
    if (at + 1U >= bank.size()) return out;
    auto start = static_cast<std::uint16_t>(bank[at] | (static_cast<unsigned>(bank[at + 1U]) << 8U));
    if (industry_stream_start) {
        constexpr std::array<std::uint16_t, 4> starts{0x14d9, 0x14f2, 0x1503, 0x1516};
        if (!research || !resource_status || index != 0x12a
            || std::ranges::find(starts, *industry_stream_start) == starts.end()
            || word(game_segment, 0x05ca) != *industry_stream_start
            || word(game_segment, 0x05cc) != bank_segment
            || !matches(game_segment, 0x05ce, game.subspan(0x4ce, 0x13))) return out;
        start = *industry_stream_start;
    }
    const auto indexed_start = static_cast<std::uint16_t>(bank[at] | (static_cast<unsigned>(bank[at + 1U]) << 8U));
    if (word(bank_segment, at) != indexed_start || offset < start || offset >= bank.size()
        || static_cast<unsigned>(offset - start) >= (research && index == 0x12e ? 192U : energy || research ? 128U : 64U)) return out;
    // Verify the exact operation boundary, including control operands.
    unsigned cursor = start;
    while (cursor < offset) {
        const auto op = bank[cursor];
        if (!op) return out;
        cursor += (op == 0x10 || op == 0x11) ? 2U
            : ((energy && (op == 0x16 || op == 0x12)) || ((planet || resource_status || research || secondary_special || base_slot) && op == 0x16)
                || (research && (op == 0x1a || op == 0x12))) ? 3U : 1U;
    }
    if (cursor != offset || byte(bank_segment, offset) != bank[offset]) return out;
    const auto raw = bank[offset];
    auto op = raw;
    bool repeated = false;
    if (energy && raw == 0x12) {
        if (offset + 2U >= bank.size() || byte(bank_segment, offset + 1U) != bank[offset + 1U]
            || byte(bank_segment, offset + 2U) != bank[offset + 2U] || !bank[offset + 1U]
            || repeat_index >= bank[offset + 1U]) return out;
        op = bank[offset + 2U];
        repeated = true;
    } else if (repeat_index) return out;
    out.effects = {"millennium-f4-selected-text-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation location, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U, location, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (!op) { out.accepted = out.complete = true; out.next_offset = static_cast<std::uint16_t>(offset + 1U); out.error.clear(); return out; }
    out.error = "F4 selected text driver state or glyph detached opcode=" + std::to_string(op);
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto cursor_word = word(driver_segment, 0x20), page = word(driver_segment, 0x22);
        const auto fg = word(driver_segment, 0x688), bg = word(driver_segment, 0x68a);
        if (!cursor_word || !page || !fg || !bg) return out;
        if ((planet || resource_status || research || secondary_special || base_slot) && op == 0x16) {
            if (offset + 2U >= bank.size() || byte(bank_segment, offset + 1U) != bank[offset + 1U]
                || byte(bank_segment, offset + 2U) != bank[offset + 2U]) return out;
            const auto position = static_cast<std::uint16_t>(bank[offset + 1U]
                | (static_cast<unsigned>(bank[offset + 2U]) << 8U));
            if (research || secondary_special || base_slot ? ((position >> 8U) >= 25U || (position >> 8U) * 640U + (position & 255U) * 2U > 15438U)
                : resource_status ? (position != 0x0504 && position != 0x0804)
                : (position != 0x091e && position != 0x0a1e)) return out;
            const auto handler = session.profile().handler_offsets[3];
            if (handler + 17U > driver.size() || !matches(driver_segment, handler, driver.subspan(handler, 17))) return out;
            const auto cursor = static_cast<std::uint16_t>((position >> 8U) * 640U + (position & 255U) * 2U);
            const auto call = session.observe_call({1, driver_segment, handler, 3, 0, cursor, *page});
            for (const auto& w : call.writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
            out.next_offset = static_cast<std::uint16_t>(offset + 3U);
        } else if (op == 7 || op == 8 || op == 0x10 || op == 0x11) {
            const auto ah = static_cast<std::uint8_t>(op == 0x10 ? 4 : op == 0x11 ? 5 : op);
            const auto colour = (op == 0x10 || op == 0x11) ? byte(bank_segment, offset + 1U) : std::optional<std::uint8_t>{0};
            if (!colour || ((op == 0x10 || op == 0x11) && (offset + 1U >= bank.size() || *colour != bank[offset + 1U]))) return out;
            const auto handler = session.profile().handler_offsets[ah];
            // AH=8 is the final 13-byte handler in EG6TXT; its complete
            // hash-bound span ends at the driver boundary.
            if (handler >= driver.size() || !matches(driver_segment, handler,
                driver.subspan(handler, std::min<std::size_t>(17U, driver.size() - handler)))) return out;
            const auto call = session.observe_call({1, driver_segment, handler, ah, *colour, 0, *cursor_word, *page});
            if (op == 0x10 || op == 0x11)
                put({NativeRuntimeAddressSpace::dos_segmented, game_segment, static_cast<unsigned>(0x11eU + ah - 4U)},
                    MemoryTransferElementWidth::byte, *colour);
            for (const auto& w : call.writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
            out.next_offset = static_cast<std::uint16_t>(offset + ((op == 0x10 || op == 0x11) ? 2U : 1U));
        } else {
            if (op < 0x20 || *cursor_word > 15438 || *fg < 0x608 || *fg > 0x680 || (*fg - 0x608U) % 8U
                || *bg < 0x608 || (*bg > 0x680 && !(analysis && *bg == 0x798)) || (*bg - 0x608U) % 8U) return out;
            const auto handler = session.profile().handler_offsets[resource_status || secondary_special ? 1 : 2];
            if (handler + 17U > driver.size() || !matches(driver_segment, handler, driver.subspan(handler, 17))) return out;
            MillenniumDosInt93EgaDrawObservation draw;
            draw.sequence = 1; draw.handler_segment = driver_segment; draw.handler_offset = handler;
            draw.ah = resource_status || secondary_special ? 1 : 2; draw.al = op; draw.cursor_word = *cursor_word;
            const unsigned glyph = 0x58U + (op < 0x80U ? op - 0x20U : op - 0x25U) * 16U;
            if (glyph + 16U > driver.size() || !matches(driver_segment, glyph, driver.subspan(glyph, 16))) return out;
            if (*bg == 0x798 && !matches(driver_segment, 0x798, driver.subspan(0x798, 8))) return out;
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto f = word(driver_segment, *fg + plane * 2U), b = word(driver_segment, *bg + plane * 2U);
                if (!f || !b) return out;
                draw.foreground_plane_words[plane] = *f; draw.background_plane_words[plane] = *b;
            }
            if (!resource_status && !secondary_special) for (unsigned row = 0; row < 8; ++row) {
                const unsigned at = *cursor_word + row * 80U;
                const auto lo = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at});
                const auto hi = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at + 1U});
                if (!lo || !hi) return out;
                draw.read_plane0_words[row] = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            }
            const auto rendered = session.observe_ega_draw(draw);
            for (const auto& w : rendered.driver_writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
            for (const auto& w : rendered.plane_writes) put({NativeRuntimeAddressSpace::ega_planar, w.plane, w.offset},
                MemoryTransferElementWidth::word, w.value);
            out.ports = rendered.port_writes;
            out.next_offset = static_cast<std::uint16_t>(repeated
                ? (repeat_index + 1U == bank[offset + 1U] ? offset + 3U : offset) : offset + 1U);
        }
        out.accepted = true; out.error.clear();
    } catch (const std::exception& exception) { out.error = exception.what(); out.effects = {}; out.ports.clear(); }
    return out;
}

} // namespace eon

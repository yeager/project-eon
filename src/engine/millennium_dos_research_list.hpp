#pragma once

#include "engine/millennium_dos_f4_list_drawing.hpp"
#include "engine/millennium_dos_f4_list_navigation.hpp"
#include "engine/millennium_dos_research_projects.hpp"

namespace eon {

// The common list code is shared with F4, but mode 1 has five records,
// different layout and a distinct entry. The outline at $4c89 must be
// completed by the video service before this prefix can be admitted.
struct MillenniumDosResearchListPrefix {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    MillenniumDosF4DrawCursor cursor;
};

[[nodiscard]] inline MillenniumDosResearchListPrefix prepare_millennium_dos_research_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction, std::uint16_t returned_target) {
    MillenniumDosResearchListPrefix out;
    out.error = "Research list requires the owned outline return and mode-one layout";
    if (instruction != 0x9dd5 || returned_target != 0x4c89
        || !detail::millennium_f4_draw_source(game, memory, segment)) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) { return detail::millennium_f4_draw_word(memory, segment, at); };
    for (unsigned i = 0; i < 10; ++i)
        if (byte(static_cast<std::uint16_t>(0x9dd5U + i)) != game[0x9cd5U + i]) return out;
    if (byte(0xda13) != 1 || word(0x2800) != 0x281c || word(0x2802) != 5) return out;
    constexpr std::array<std::uint16_t, 6> layout{14, 7, 14, 13, 8, 0x0607};
    for (unsigned i = 0; i < layout.size(); ++i)
        if (word(static_cast<std::uint16_t>(0x976eU + 2U * i)) != layout[i]) return out;
    out.effects = {"millennium-research-list-prefix-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, std::uint16_t value, MemoryTransferElementWidth width) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto w = MemoryTransferElementWidth::word, b = MemoryTransferElementWidth::byte;
    put(0x9726, 1, w); put(0x972a, 0x281c, w); put(0x972e, 5, w);
    for (unsigned i = 0; i < 5; ++i) put(static_cast<std::uint16_t>(0x9758U + 2U * i), layout[i], w);
    put(0x7c13, layout[5], w); put(0x9ccf, 7, b); put(0x9cd0, 20, b); put(0x7c16, 15, b);
    out.cursor = {MillenniumDosF4DrawCall::template_stream, segment, 0, 0x05f7, 0x7c12, 0x9e30};
    out.accepted = true; out.error.clear(); return out;
}

// The same $9e30..$9ea6 loop as F4, restricted to mode 1. Calls to
// $05f7/$0666 are requests for real rendering, never completed here.
[[nodiscard]] inline MillenniumDosF4DrawResult advance_millennium_dos_research_list_drawing(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosF4DrawCursor& previous, std::uint16_t target, std::uint16_t instruction) {
    MillenniumDosF4DrawResult out;
    out.error = "Research list draw requires the owned mode-one call";
    const auto segment = previous.segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) { return detail::millennium_f4_draw_word(memory, segment, at); };
    if (!detail::millennium_f4_draw_source(game, memory, segment)
        || previous.target != target || previous.return_instruction != instruction
        || byte(0xda13) != 1 || word(0x972a) != 0x281c || word(0x972e) != 5
        || word(0x975c) != 14 || word(0x975e) != 13 || word(0x9760) != 8
        || word(0x9ccf) != 0x1407 || word(0x7c13) == std::nullopt) return out;
    out.effects = {"millennium-research-list-draw-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, std::uint16_t value, MemoryTransferElementWidth width) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto row = [&](std::uint16_t index) {
        if (index >= 5) return false;
        const auto record = static_cast<std::uint16_t>(0x281cU + index * 0x1cU);
        const auto value = byte(static_cast<std::uint16_t>(record + 7U));
        if (!value) return false;
        const unsigned color_index = *value == 0 ? 4U : *value < 100 ? 5U : *value == 100 ? 6U : 0U;
        const auto color = byte(static_cast<std::uint16_t>(0x9730U + color_index));
        if (!color) return false;
        put(0x7c13, static_cast<std::uint16_t>(((7U + index) << 8U) | 7U), MemoryTransferElementWidth::word);
        put(0x7c16, *color, MemoryTransferElementWidth::byte);
        out.cursor = {MillenniumDosF4DrawCall::template_stream, segment, index, 0x05f7, 0x7c12, 0x9e7b};
        return true;
    };
    switch (previous.call) {
    case MillenniumDosF4DrawCall::template_stream:
        if (target != 0x05f7) return out;
        if (instruction == 0x9e30) {
            if (previous.argument != 0x7c12 || previous.index || !row(0)) return out;
        } else {
            if (instruction != 0x9e7b || previous.argument != 0x7c12 || previous.index >= 5) return out;
            const auto graphics = word(static_cast<std::uint16_t>(0x281eU + previous.index * 0x1cU));
            if (!graphics || *graphics > 0x7fff) return out;
            out.cursor = {MillenniumDosF4DrawCall::graphics, segment, previous.index, 0x0666, *graphics, 0x9e7f};
        }
        break;
    case MillenniumDosF4DrawCall::graphics:
        if (target != 0x0666 || instruction != 0x9e7f || previous.index >= 5) return out;
        if (previous.index == 4) {
            put(0x9726, 0, MemoryTransferElementWidth::word);
            put(0xda1e, 1, MemoryTransferElementWidth::byte);
            out.cursor = {MillenniumDosF4DrawCall::wait, segment, 5, 0x0b76, 0, 0x9ea6};
        } else if (!row(static_cast<std::uint16_t>(previous.index + 1U))) return out;
        break;
    default: return out;
    }
    out.accepted = true; out.error.clear(); return out;
}

// $9ece polls $09fa. When the left button is up it reaches $a0d6.
// The common hit test uses the live layout initialized by $9dd5.
[[nodiscard]] inline MillenniumDosF4ListNavigation navigate_millennium_dos_research_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction, std::uint16_t caller) {
    MillenniumDosF4ListNavigation out;
    out.error = "Research navigation requires the owned mode-one list and mouse coordinates";
    if (instruction != 0xa0d6 || caller != 0x9ed5 || !segment || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) { return detail::millennium_f4_draw_word(memory, segment, at); };
    for (const auto& [start, count] : {std::pair{0xa0d6U, 0x6eU}, {0x9eceU, 11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto x = word(0x07da), y = word(0x07dc), selected = word(0x9726);
    if (byte(0xda13) != 1 || byte(0xda1e) != 1 || word(0x972a) != 0x281c
        || word(0x972e) != 5 || word(0x9758) != 14 || word(0x975a) != 7
        || word(0x975c) != 14 || word(0x975e) != 13 || word(0x9760) != 8
        || !x || !y || !selected || *selected > 5) return out;
    out.selected = *selected;
    out.effects = {"millennium-research-list-navigation-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dy = static_cast<std::uint16_t>((*y >> 3U) - 7U);
    if (dy < 8) {
        const auto dx = static_cast<std::uint16_t>((*x >> 2U) - 14U);
        if (dx / 28U > 255U) return out; // $a0fe DIV CL
        const auto index = static_cast<std::uint16_t>((dx / 28U) * 13U + dy);
        if (index >= 5) {
            out.selected = 0; out.draw_clear = true; put(0x9726, 0);
        } else if (index + 1U != *selected) {
            const auto record = static_cast<std::uint16_t>(0x281cU + index * 0x1cU);
            const auto draw = word(static_cast<std::uint16_t>(record + 2U));
            if (!draw || *draw > 0x7fff) return out;
            out.selected = static_cast<std::uint16_t>(index + 1U);
            out.draw_clear = true; out.draw_record = *draw;
            put(0x9726, out.selected); put(0x972c, record);
        }
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

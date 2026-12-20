#pragma once

#include "engine/millennium_dos_research_completed_list.hpp"

namespace eon {

enum class MillenniumDosCompletedDrawPhase { template_stream, graphics, wait, cursor_wait, cursor_show, complete };

struct MillenniumDosCompletedDrawCursor {
    MillenniumDosCompletedDrawPhase phase = MillenniumDosCompletedDrawPhase::complete;
    std::uint16_t segment = 0, index = 0, target = 0, argument = 0, return_instruction = 0;
};

struct MillenniumDosCompletedDrawStep {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    MillenniumDosCompletedDrawCursor cursor;
};

// Each request must be serviced before advancing. $05f7 sets the drawing
// position and colour; $0666 draws the record's indexed graphics. Text in
// those graphics remains subject to the normal source and localization guards.
[[nodiscard]] inline MillenniumDosCompletedDrawStep advance_millennium_dos_completed_list_draw(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosCompletedDrawCursor& previous, std::uint16_t returned_target,
    std::uint16_t return_instruction) {
    MillenniumDosCompletedDrawStep out;
    const auto cs = previous.segment;
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || previous.target != returned_target || previous.return_instruction != return_instruction)
        return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0xeeU; ++i)
        if (byte(static_cast<std::uint16_t>(0x9cddU + i)) != game[0x9bddU + i]) return out;
    const auto count = word(0x2aa0);
    if (!count || !*count || *count > 23 || word(0x972a) != 0x9a22 || word(0x972e) != count
        || byte(0xda13) != 0 || byte(0x7c12) != 0x16) return out;
    out.effects = {"millennium-completed-list-draw-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto row = [&](std::uint16_t index) {
        if (index >= *count) return false;
        const auto progress = byte(static_cast<std::uint16_t>(0x9a28U + index * 0x1cU));
        if (!progress) return false;
        const unsigned color_index = *progress == 0 ? 4U : *progress < 100 ? 5U : 6U;
        const auto color = byte(static_cast<std::uint16_t>(0x9730U + color_index));
        if (!color) return false;
        const auto position = static_cast<std::uint16_t>(
            ((9U + index % 13U) << 8U) | (4U + (index / 13U) * 16U));
        put(0x7c13, MemoryTransferElementWidth::word, position);
        put(0x7c16, MemoryTransferElementWidth::byte, *color);
        out.cursor = {MillenniumDosCompletedDrawPhase::template_stream, cs, index, 0x05f7, 0x7c12, 0x9da5};
        return true;
    };
    switch (previous.phase) {
    case MillenniumDosCompletedDrawPhase::template_stream: {
        if (returned_target != 0x05f7 || return_instruction != 0x9da5 || previous.argument != 0x7c12
            || previous.index >= *count) return out;
        const auto graphics = word(static_cast<std::uint16_t>(0x9a24U + previous.index * 0x1cU));
        if (!graphics || *graphics > 0x7fff) return out;
        out.cursor = {MillenniumDosCompletedDrawPhase::graphics, cs, previous.index, 0x0666, *graphics, 0x9da9};
        break;
    }
    case MillenniumDosCompletedDrawPhase::graphics:
        if (returned_target != 0x0666 || return_instruction != 0x9da9 || previous.index >= *count
            || word(static_cast<std::uint16_t>(0x9a24U + previous.index * 0x1cU)) != previous.argument) return out;
        if (previous.index + 1U < *count) {
            if (!row(static_cast<std::uint16_t>(previous.index + 1U))) return out;
        } else {
            put(0x9726, MemoryTransferElementWidth::word, 0);
            put(0xda1e, MemoryTransferElementWidth::byte, 2);
            out.cursor = {MillenniumDosCompletedDrawPhase::wait, cs, *count, 0x0b76, 0, 0x9dca};
        }
        break;
    case MillenniumDosCompletedDrawPhase::wait:
        if (returned_target != 0x0b76 || return_instruction != 0x9dca || previous.index != *count
            || word(0x9726) != 0 || byte(0xda1e) != 2) return out;
        out.cursor = {MillenniumDosCompletedDrawPhase::cursor_wait, cs, *count, 0x0b76, 0, 0x76ec};
        break;
    case MillenniumDosCompletedDrawPhase::cursor_wait:
        if (returned_target != 0x0b76 || return_instruction != 0x76ec || previous.index != *count
            || byte(0xda1e) != 2) return out;
        out.cursor = {MillenniumDosCompletedDrawPhase::cursor_show, cs, *count, 0x0bdf, 0, 0x76ef};
        break;
    case MillenniumDosCompletedDrawPhase::cursor_show:
        if (returned_target != 0x0bdf || return_instruction != 0x76ef || previous.index != *count
            || byte(0xda1e) != 2) return out;
        out.cursor = {MillenniumDosCompletedDrawPhase::complete, cs, *count, 0, 0, 0x76ef};
        break;
    default: return out;
    }
    out.accepted = true;
    return out;
}

// $9d71 starts the loop after the list-copy phase. The first call is
// returned explicitly so the caller can service it through the text driver.
[[nodiscard]] inline MillenniumDosCompletedDrawStep begin_millennium_dos_completed_list_draw(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t cs, const MillenniumDosCompletedListStep& prepared) {
    MillenniumDosCompletedDrawStep out;
    if (!prepared.accepted || prepared.next_instruction != 0x9d71 || prepared.next_target || !cs
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto lo = byte(0x2aa0), hi = byte(0x2aa1), color = byte(0x9734);
    if (!lo || !*lo || *lo > 23 || hi != 0 || !color || byte(0x7c12) != 0x16
        || byte(0xda13) != 0 || byte(0xda1e) != 0
        || byte(0x972a) != 0x22 || byte(0x972b) != 0x9a || byte(0x972e) != lo || byte(0x972f) != 0)
        return out;
    for (unsigned i = 0; i < 0xeeU; ++i)
        if (byte(static_cast<std::uint16_t>(0x9cddU + i)) != game[0x9bddU + i]) return out;
    out.effects = {"millennium-completed-list-first-row-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x7c13}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0x0904},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x7c16}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, *color}}};
    // The first row uses the same colour classification as subsequent rows.
    const auto progress = byte(0x9a28);
    if (!progress) return {};
    const unsigned color_index = *progress == 0 ? 4U : *progress < 100 ? 5U : 6U;
    const auto row_color = byte(static_cast<std::uint16_t>(0x9730U + color_index));
    if (!row_color) return {};
    out.effects.effects[1].value = *row_color;
    out.cursor = {MillenniumDosCompletedDrawPhase::template_stream, cs, 0, 0x05f7, 0x7c12, 0x9da5};
    out.accepted = true;
    return out;
}

} // namespace eon

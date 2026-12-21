#pragma once

#include "engine/millennium_dos_research_object_list.hpp"

namespace eon {

// Resume mode-five $9e30–$9ea6 after one real template, graphics or
// cursor call. Rendering remains the caller's responsibility.
[[nodiscard]] inline MillenniumDosSecondaryListStep advance_millennium_dos_research_object_list_rows(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosF4DrawCursor& previous, std::uint16_t target, std::uint16_t instruction) {
    MillenniumDosSecondaryListStep out;
    const auto cs = previous.segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto word = [&](std::uint16_t at) { return detail::millennium_f4_draw_word(memory, cs, at); };
    if (!detail::millennium_f4_draw_source(game, memory, cs) || previous.target != target
        || previous.return_instruction != instruction || byte(0xda13) != 5
        || word(0x972a) != 0x2aa6 || word(0x972e) != 39 || word(0x975c) != 10
        || word(0x975e) != 13 || word(0x9760) != 13 || word(0x9ccf) != 0x1508) return out;
    out.effects = {"millennium-research-object-list-row-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value, MemoryTransferElementWidth width) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto row = [&](unsigned index) {
        if (index >= 39) return false;
        const auto value = byte(static_cast<std::uint16_t>(0x2aa6U + index * 0x1cU + 7U));
        if (!value) return false;
        const unsigned color_index = *value == 0 ? 4U : *value < 100 ? 5U : *value == 100 ? 6U : 0U;
        const auto color = byte(static_cast<std::uint16_t>(0x9730U + color_index));
        if (!color) return false;
        put(0x7c13, static_cast<std::uint16_t>(((8U + index % 13U) << 8U) | (5U + index / 13U * 10U)),
            MemoryTransferElementWidth::word);
        put(0x7c16, *color, MemoryTransferElementWidth::byte);
        out.cursor = {MillenniumDosF4DrawCall::template_stream, cs, static_cast<std::uint16_t>(index),
            0x05f7, 0x7c12, 0x9e7b};
        return true;
    };
    if (previous.call == MillenniumDosF4DrawCall::template_stream && target == 0x05f7
        && previous.argument == 0x7c12) {
        if (instruction == 0x9e30 && previous.index == 0)
            out.cursor = {MillenniumDosF4DrawCall::graphics, cs, 0, 0x0666, 0xb6, 0x9e3f};
        else if (instruction == 0x9e7b && previous.index < 39) {
            const auto graphics = word(static_cast<std::uint16_t>(0x2aa8U + previous.index * 0x1cU));
            if (!graphics || *graphics > 0x7fff) return {};
            out.cursor = {MillenniumDosF4DrawCall::graphics, cs, previous.index, 0x0666, *graphics, 0x9e7f};
        } else return {};
    } else if (previous.call == MillenniumDosF4DrawCall::graphics && target == 0x0666) {
        if (instruction == 0x9e3f && previous.index == 0 && previous.argument == 0xb6) {
            if (!row(0)) return {};
        } else if (instruction == 0x9e7f && previous.index < 39
            && word(static_cast<std::uint16_t>(0x2aa8U + previous.index * 0x1cU)) == previous.argument) {
            if (previous.index < 38) { if (!row(previous.index + 1U)) return {}; }
            else {
                put(0x9726, 0, MemoryTransferElementWidth::word);
                put(0xda1e, 1, MemoryTransferElementWidth::byte);
                out.cursor = {MillenniumDosF4DrawCall::wait, cs, 39, 0x0b76, 0, 0x9ea6};
            }
        } else return {};
    } else if (previous.call == MillenniumDosF4DrawCall::wait && target == 0x0b76
        && instruction == 0x9ea6 && previous.index == 39 && word(0x9726) == 0 && byte(0xda1e) == 1) {
        for (unsigned i = 0; i < 0x0b; ++i)
            if (byte(static_cast<std::uint16_t>(0xb060U + i)) != game[0xaf60U + i]) return {};
        put(0xda1e, 5, MemoryTransferElementWidth::byte);
        out.cursor = {MillenniumDosF4DrawCall::complete, cs, 39, 0, 0, 0xb063};
    } else return {};
    out.accepted = true;
    return out;
}

} // namespace eon

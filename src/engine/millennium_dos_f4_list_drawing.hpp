#pragma once

#include "engine/millennium_dos_f4_list_prefix.hpp"

namespace eon {

enum class MillenniumDosF4DrawCall { graphics, template_stream, wait, complete };

struct MillenniumDosF4DrawCursor {
    MillenniumDosF4DrawCall call = MillenniumDosF4DrawCall::graphics;
    std::uint16_t segment = 0, index = 0;
    std::uint16_t target = 0, argument = 0, return_instruction = 0;
};

struct MillenniumDosF4DrawResult {
    bool accepted = false;
    std::string error;
    MillenniumDosF4DrawCursor cursor;
    NativeRuntimeEffectBatch effects;
};

namespace detail {
inline bool millennium_f4_draw_source(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t segment) {
    if (!segment || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    for (const auto& [start, count] : {std::pair{0x9e30U, 0x77U}, {0xba6cU, 11U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return false;
    return true;
}

inline std::optional<std::uint16_t> millennium_f4_draw_word(const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t offset) {
    if (offset == 0xffffU) return std::nullopt;
    const auto lo = memory.read_dos_owned_byte(segment, offset);
    const auto hi = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(offset + 1U));
    if (!lo || !hi) return std::nullopt;
    return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
}
} // namespace detail

// Begin only after the actual $05f7 return from the prefix. Each subsequent
// advance requires the corresponding real call to have completed.
[[nodiscard]] inline MillenniumDosF4DrawResult begin_millennium_dos_f4_list_drawing(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t returned_target, std::uint16_t return_instruction) {
    MillenniumDosF4DrawResult out;
    out.error = "F4 drawing requires the owned first template return and layout";
    const auto word = [&](std::uint16_t at) {
        return detail::millennium_f4_draw_word(memory, segment, at);
    };
    if (returned_target != 0x05f7 || return_instruction != 0x9e30
        || !detail::millennium_f4_draw_source(game, memory, segment)
        || memory.read_dos_owned_byte(segment, 0xda13) != 7
        || word(0x972a) != 0x2aa6 || word(0x972e) != 38 || word(0x9726) != 7
        || word(0x975c) != 10 || word(0x975e) != 13 || word(0x9760) != 13
        || word(0x9ccf) != 0x1508 || word(0x7c13) != 0x0705) return out;
    out.cursor = {MillenniumDosF4DrawCall::graphics, segment, 0, 0x0666, 0x00b8, 0x9e3f};
    out.accepted = true;
    out.error.clear();
    return out;
}

[[nodiscard]] inline MillenniumDosF4DrawResult advance_millennium_dos_f4_list_drawing(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosF4DrawCursor& previous, std::uint16_t returned_target,
    std::uint16_t return_instruction) {
    MillenniumDosF4DrawResult out;
    out.error = "F4 drawing requires the owned pending call and original list";
    const auto segment = previous.segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) {
        return detail::millennium_f4_draw_word(memory, segment, at);
    };
    if (!detail::millennium_f4_draw_source(game, memory, segment)
        || previous.target != returned_target || previous.return_instruction != return_instruction
        || byte(0xda13) != 7 || word(0x972a) != 0x2aa6 || word(0x972e) != 38
        || word(0x975c) != 10 || word(0x975e) != 13 || word(0x9760) != 13
        || word(0x9ccf) != 0x1508) return out;
    out.effects = {"millennium-dos-f4-draw-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, std::uint16_t value, MemoryTransferElementWidth width) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto row = [&](std::uint16_t index) {
        if (index >= 38) return false;
        const auto record = static_cast<std::uint16_t>(0x2aa6U + index * 0x1cU);
        const auto value = byte(static_cast<std::uint16_t>(record + 7U));
        if (!value) return false;
        const unsigned color_index = *value == 0 ? 4U : *value < 100 ? 5U : *value == 100 ? 6U : 0U;
        const auto color = byte(static_cast<std::uint16_t>(0x9730U + color_index));
        if (!color) return false;
        // $9e84–$9e94 advances DH and wraps it after thirteen rows.
        const auto position = static_cast<std::uint16_t>(
            ((8U + index % 13U) << 8U) | (5U + (index / 13U) * 10U));
        put(0x7c13, position, MemoryTransferElementWidth::word);
        put(0x7c16, *color, MemoryTransferElementWidth::byte);
        out.cursor = {MillenniumDosF4DrawCall::template_stream, segment, index, 0x05f7, 0x7c12, 0x9e7b};
        return true;
    };
    switch (previous.call) {
    case MillenniumDosF4DrawCall::graphics:
        if (previous.target != 0x0666) return out;
        if (previous.return_instruction == 0x9e3f) {
            if (previous.argument != 0x00b8 || previous.index != 0 || !row(0)) return out;
        } else if (previous.return_instruction == 0x9e7f && previous.index < 38) {
            if (previous.index == 37) {
                put(0x9726, 0, MemoryTransferElementWidth::word);
                put(0xda1e, 1, MemoryTransferElementWidth::byte);
                out.cursor = {MillenniumDosF4DrawCall::wait, segment, 38, 0x0b76, 0, 0x9ea6};
            } else if (!row(static_cast<std::uint16_t>(previous.index + 1U))) return out;
        } else return out;
        break;
    case MillenniumDosF4DrawCall::template_stream: {
        if (previous.target != 0x05f7 || previous.return_instruction != 0x9e7b
            || previous.argument != 0x7c12 || previous.index >= 38) return out;
        const auto record = static_cast<std::uint16_t>(0x2aa6U + previous.index * 0x1cU);
        const auto draw = word(static_cast<std::uint16_t>(record + 2U));
        if (!draw || *draw > 0x7fffU) return out;
        out.cursor = {MillenniumDosF4DrawCall::graphics, segment, previous.index, 0x0666, *draw, 0x9e7f};
        break;
    }
    case MillenniumDosF4DrawCall::wait:
        if (previous.target != 0x0b76 || previous.return_instruction != 0x9ea6 || previous.index != 38
            || word(0x9726) != 0 || byte(0xda1e) != 1) return out;
        put(0xda1e, 9, MemoryTransferElementWidth::byte);
        put(0x75a9, 0, MemoryTransferElementWidth::byte);
        out.cursor = {MillenniumDosF4DrawCall::complete, segment, 38, 0, 0, 0xba76};
        break;
    case MillenniumDosF4DrawCall::complete:
        return out;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_f4_list_prefix.hpp"

namespace eon {

// $a0d6 selects a list record and requests two drawing operations. The
// caller must perform those operations before admitting the next poll.
struct MillenniumDosF4ListNavigation {
    bool accepted = false;
    std::string error;
    bool draw_clear = false;
    std::uint16_t draw_record = 0, selected = 0;
    NativeRuntimeEffectBatch effects;
};

// $a134 saves the selected graphics index, calls $0666 with AX=$2f,
// and calls $0666 again with the saved index only when it is nonzero.
// This cursor describes the calls without interpreting their graphics streams.
struct MillenniumDosF4NavigationDraw {
    std::uint16_t segment = 0, selected = 0, record_graphics = 0;
    std::uint16_t target = 0, argument = 0, return_instruction = 0;
};

[[nodiscard]] inline std::optional<MillenniumDosF4NavigationDraw> begin_millennium_dos_f4_navigation_draw(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, const MillenniumDosF4ListNavigation& navigation) {
    if (!navigation.accepted || !navigation.draw_clear || !segment || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        if (at == 0xffffU) return std::nullopt;
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x6eU; ++i)
        if (byte(static_cast<std::uint16_t>(0xa0d6U + i)) != game[0x9fd6U + i]) return std::nullopt;
    if (byte(0xda1e) != 9 || word(0x9726) != navigation.selected || word(0x972a) != 0x2aa6
        || word(0x972e) != 38 || navigation.selected > 38) return std::nullopt;
    if (navigation.selected) {
        const auto record = static_cast<std::uint16_t>(0x2aa6U + (navigation.selected - 1U) * 0x1cU);
        if (word(0x972c) != record || word(static_cast<std::uint16_t>(record + 2U)) != navigation.draw_record)
            return std::nullopt;
    } else if (navigation.draw_record) return std::nullopt;
    return MillenniumDosF4NavigationDraw{segment, navigation.selected, navigation.draw_record, 0x0666, 0x2f, 0xa13b};
}

// A zero target means the $a143 return is ready. A detached return is rejected.
[[nodiscard]] inline std::optional<MillenniumDosF4NavigationDraw> advance_millennium_dos_f4_navigation_draw(
    const MillenniumDosF4NavigationDraw& previous, std::uint16_t target, std::uint16_t instruction) {
    if (!previous.segment || previous.target != 0x0666 || target != previous.target
        || instruction != previous.return_instruction) return std::nullopt;
    auto next = previous;
    if (instruction == 0xa13b && previous.argument == 0x2f) {
        next.target = previous.record_graphics ? 0x0666 : 0;
        next.argument = previous.record_graphics;
        next.return_instruction = 0xa143;
    } else if (instruction == 0xa143 && previous.argument == previous.record_graphics
        && previous.record_graphics) {
        next.target = 0;
        next.return_instruction = 0xa143;
    } else return std::nullopt;
    return next;
}

[[nodiscard]] inline MillenniumDosF4ListNavigation navigate_millennium_dos_f4_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction, std::uint16_t caller) {
    MillenniumDosF4ListNavigation out;
    out.error = "F4 navigation requires the owned list, mouse and $ba82 jump";
    const bool secondary = caller == 0x9fe1;
    if (!segment || instruction != 0xa0d6 || (!secondary && caller != 0xba82) || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        if (at == 0xffffU) return std::nullopt;
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xa0d6U, 0x6eU},
             secondary ? std::pair{0x9fe1U, 0x0dU} : std::pair{0xba77U, 0x0eU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return out;
    const auto mode = byte(0xda13), state = byte(0xda1e);
    const auto list = word(0x972a), count = word(0x972e), selected = word(0x9726);
    const auto x = word(0x07da), y = word(0x07dc);
    const auto left = word(0x9758), top = word(0x975a), cell = word(0x975c);
    const auto stride = word(0x975e), rows = word(0x9760);
    if (mode != (secondary ? 6 : 7) || state != (secondary ? 10 : 9)
        || list != 0x2aa6 || count != 38 || !selected
        || !x || !y || left != 8 || top != 8 || cell != 10 || stride != 13 || rows != 13)
        return out;
    out.selected = *selected;
    out.effects = {"millennium-dos-f4-navigation-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dy = static_cast<std::uint16_t>((*y >> 3U) - *top);
    if (dy < *rows) {
        const auto dx = static_cast<std::uint16_t>((*x >> 2U) - *left);
        const auto divisor = static_cast<std::uint8_t>(*cell << 1U);
        if (!divisor || dx / divisor > 255U) {
            out.error = "List navigation reaches the unverified $a0fe divide-overflow boundary";
            return out;
        }
        const auto index = static_cast<std::uint16_t>((dx / divisor) * *stride + dy);
        if (index >= *count) {
            out.selected = 0;
            out.draw_clear = true;
            put(0x9726, 0);
        } else if (index + 1U != *selected) {
            const auto record = static_cast<std::uint16_t>(*list + index * 0x1cU);
            const auto draw = word(static_cast<std::uint16_t>(record + 2U));
            if (!draw || (*draw && *draw > 0x7fffU)) return out;
            out.selected = static_cast<std::uint16_t>(index + 1U);
            out.draw_clear = true;
            out.draw_record = *draw;
            put(0x9726, out.selected);
            put(0x972c, record);
        }
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

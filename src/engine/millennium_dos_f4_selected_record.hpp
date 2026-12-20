#pragma once

#include "engine/native_runtime_memory.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosF4SelectionRectangle {
    std::uint16_t top = 0, left = 0, height = 0, width = 0;
    std::uint8_t colour = 0;
};

// $ba92 calls $4d36 with AX=$1c. The EGA branch expands the
// rectangle by four units at each edge before the two driver calls.
// This describes those calls without claiming their pixels were drawn.
[[nodiscard]] inline std::optional<MillenniumDosF4SelectionRectangle>
millennium_dos_f4_selection_rectangle(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t segment, std::uint16_t instruction,
    std::uint16_t target) {
    if (!segment || instruction != 0xba98 || target != 0x4d36 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (byte(0xda05) != 4 || byte(0xda13) != 7 || byte(0xda1e) != 9 || byte(0x07d8) != 0
        || word(0x9726) == 0 || !word(0x9726)) return std::nullopt;
    for (const auto& [start, count] : {std::pair{0xba90U, 0x08U}, {0x4d36U, 0x40U},
             {0x4e17U, 0x38U}, {0x04d8U, 0x16U}, {0x0498U, 0x20U}, {0x06cfU, 0x0cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return std::nullopt;
    constexpr std::uint16_t row = 0x4982U + 0x1cU * 12U;
    const auto top = word(row), left = word(row + 2U), height = word(row + 4U), width = word(row + 6U);
    const auto colour = word(row + 8U), pattern = word(row + 10U);
    if (top != 40 || left != 96 || height != 144 || width != 200 || colour != 15 || pattern != 0)
        return std::nullopt;
    for (unsigned i = 0; i < 12; ++i)
        if (byte(static_cast<std::uint16_t>(row + i)) != game[row - 0x100U + i]) return std::nullopt;
    return MillenniumDosF4SelectionRectangle{static_cast<std::uint16_t>(*top - 4U),
        static_cast<std::uint16_t>(*left - 4U), static_cast<std::uint16_t>(*height + 8U),
        static_cast<std::uint16_t>(*width + 8U), static_cast<std::uint8_t>(*colour)};
}

struct MillenniumDosF4SelectedRecordPrefix {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t record = 0, graphics_index = 0, body_record = 0;
    std::uint16_t next_instruction = 0, next_target = 0;
};

// $ba92 draws the selection rectangle first. Admit only the following
// $ba98/$badd prefix, after that call has returned. Text and subsequent
// drawing calls remain separate boundaries.
[[nodiscard]] inline MillenniumDosF4SelectedRecordPrefix prepare_millennium_dos_f4_selected_record(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction, std::uint16_t target) {
    MillenniumDosF4SelectedRecordPrefix out;
    out.error = "F4 selected record requires the owned $ba98 return and celestial table";
    if (!segment || instruction != 0xba98 || target != 0x4d36 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        if (at == 0xffffU) return std::nullopt;
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xba90U, 0x15U}, {0xbaddU, 0x32U},
             {0x4d36U, 0x35U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto selected = word(0x9726), record = word(0x972c);
    if (byte(0xda13) != 7 || byte(0xda1e) != 9 || word(0x972a) != 0x2aa6
        || word(0x972e) != 38 || !selected || !*selected || *selected > 38 || !record
        || *record != 0x2aa6U + (*selected - 1U) * 0x1cU) return out;
    const auto index = word(static_cast<std::uint16_t>(*record + 2U));
    const auto value = byte(static_cast<std::uint16_t>(*record + 7U));
    if (!index || *index < 8 || *index > 45 || !value) return out;
    const auto body = word(static_cast<std::uint16_t>(0x5f9aU + (*index - 8U) * 2U));
    if (!body || !*body || *body > 0xfff6U) return out;
    const auto type = byte(static_cast<std::uint16_t>(*body + 8U));
    const auto flags = byte(static_cast<std::uint16_t>(*body + 9U));
    if (!type || !flags) return out;
    out.effects = {"millennium-f4-selected-prefix-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t v) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
            NativeRuntimeByteOrder::little_endian, v});
    };
    put(0xbacf, MemoryTransferElementWidth::word, 0x060d);
    put(0xbad7, MemoryTransferElementWidth::word, *index);
    put(0xbad9, MemoryTransferElementWidth::byte, *type);
    put(0xbadb, MemoryTransferElementWidth::word, *flags);
    put(0xbada, MemoryTransferElementWidth::byte, *value);
    out.record = *record; out.graphics_index = *index; out.body_record = *body;
    out.next_instruction = 0xbb18; out.next_target = 0x05f1;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

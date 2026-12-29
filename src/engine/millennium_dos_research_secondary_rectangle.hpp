#pragma once

#include "engine/millennium_dos_research_secondary_start.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"

namespace eon {

struct MillenniumDosSecondaryRectangleCall {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t si = 0, ax = 0, return_instruction = 0, target = 0;
};

// $4d36 skips the $4b70 screen copy. With the mouse disabled, $0bd7
// returns immediately. The common path sets colour and calls $4e4f
// for row six. Rectangle rendering remains a separate operation.
[[nodiscard]] inline MillenniumDosSecondaryRectangleCall
begin_millennium_dos_secondary_rectangle(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint64_t generation, std::uint16_t cs,
    const MillenniumDosSecondaryStart& caller, std::span<const std::uint8_t> text,
    std::uint16_t text_segment) {
    MillenniumDosSecondaryRectangleCall out;
    out.error = "Secondary rectangle requires the owned $4d36 caller and text driver";
    if (!generation || !cs || !text_segment || !caller.accepted || caller.ax != 6
        || caller.target != 0x4d36 || caller.return_instruction != 0x9fcd
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || !((text.size() == 2040 && to_hex(sha256(text))
            == "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20")
            || (text.size() == 1024 && to_hex(sha256(text))
            == "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"))) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x9fc2U, 0x1fU}, {0x4d36U, 0x29U},
             {0x0bd7U, 8U}, {0x06cfU, 0x0cU}, {0x0131U, 0x0dU}, {0x49caU, 12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    constexpr std::array<std::uint16_t, 6> row{52, 32, 120, 256, 0, 1};
    for (unsigned i = 0; i < row.size(); ++i)
        if (byte(cs, 0x49caU + 2U*i) != static_cast<std::uint8_t>(row[i])
            || byte(cs, 0x49cbU + 2U*i) != static_cast<std::uint8_t>(row[i] >> 8U)) return out;
    if (byte(cs, 0xda13) != 6 || byte(cs, 0x07d8) != 0
        || byte(0, 0x024c) != 0 || byte(0, 0x024d) != 0
        || byte(0, 0x024e) != static_cast<std::uint8_t>(text_segment)
        || byte(0, 0x024f) != static_cast<std::uint8_t>(text_segment >> 8U)) return out;
    try {
        const bool mcga = text.size() == 1024;
        MillenniumDosInt93TextSession session(text, mcga ? MillenniumDosTextDriverKind::vga : MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text)), text_segment, text_segment, 0});
        const auto handler = session.profile().handler_offsets[5];
        const unsigned length = mcga ? 5U : 17U;
        if (handler + length > text.size()) return out;
        for (unsigned i = 0; i < length; ++i)
            if (byte(text_segment, handler + i) != text[handler + i]) return out;
        const auto color = session.observe_call({1, text_segment, handler, 5, 0, 0, 0});
        out.effects = {"millennium-secondary-rectangle-" + std::to_string(generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t segment, unsigned at, MemoryTransferElementWidth width,
                             std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        put(cs, 0x011f, MemoryTransferElementWidth::byte, 0);
        for (const auto& write : color.writes)
            put(write.segment, write.offset, write.width_bytes == 1
                ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, write.value);
    } catch (const std::exception&) { out.effects = {}; return out; }
    out.si = 0x49ca; out.ax = 1; out.return_instruction = 0x4d5f; out.target = 0x4e4f;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

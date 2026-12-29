#pragma once

#include "engine/millennium_dos_colony_list_service.hpp"

namespace eon {

// $0666 selects a word pointer from DS:[AX*2] and calls $05f7.
// Retain the caller because $0666 restores AX, SI and DS.
struct MillenniumDosColonyIndexedTextCursor {
    MillenniumDosPostGxSequenceCheckpoint caller, stream;
    std::uint16_t index = 0, start = 0, end = 0;
};

[[nodiscard]] inline std::optional<MillenniumDosColonyIndexedTextCursor>
begin_millennium_dos_colony_indexed_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const NativeRuntimeMemory& memory,
    const MillenniumDosColonyListCursor& list,
    const MillenniumDosPostGxSequenceCheckpoint& caller) {
    if (list.phase != MillenniumDosColonyListPhase::text || list.instruction != 0x72f3
        || list.target != 0x0666 || list.index >= list.count
        || !detail::colony_list_source(game, memory, list.cs, list.count)
        || caller.generation != list.generation || caller.game_segment != list.cs
        || !caller.eon_owned || caller.original_execution_observed || !caller.map_navigation
        || caller.cx != 0x71ca || caller.next_instruction != 0x72f3
        || caller.next_target != 0x0666 || caller.ax != list.ax
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return std::nullopt;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto record = 0x1386U + 0xc0U * list.index;
    const auto index = word(list.cs, record), segment = word(list.cs, 0x0116);
    if (!index || *index != list.ax || !segment || !*segment || byte(list.cs, 0x05c8) != 0
        || static_cast<unsigned>(*index) * 2U + 1U >= bank.size()) return std::nullopt;
    const unsigned table = static_cast<unsigned>(*index) * 2U;
    const auto start = word(*segment, table);
    if (!start || *start != static_cast<unsigned>(bank[table] | (bank[table + 1U] << 8U)))
        return std::nullopt;
    unsigned end = *start;
    // Control codes require their own source-backed services.
    while (end < bank.size() && end - *start <= 80U && bank[end] >= 0x20 && bank[end] < 0x80)
        ++end;
    if (end >= bank.size() || end - *start > 80U || bank[end] != 0) return std::nullopt;
    for (unsigned at = table; at <= table + 1U; ++at)
        if (byte(*segment, at) != bank[at]) return std::nullopt;
    for (unsigned at = *start; at <= end; ++at)
        if (byte(*segment, at) != bank[at]) return std::nullopt;
    MillenniumDosColonyIndexedTextCursor out;
    out.caller = caller; out.stream = caller;
    out.index = list.index; out.start = *start; out.end = static_cast<std::uint16_t>(end);
    out.stream.next_instruction = 0x067b; out.stream.next_target = 0x05f7;
    out.stream.helper_segment = *segment; out.stream.helper_offset = *start;
    out.stream.remaining = 1; out.stream.stream_call_depth = 0;
    return out;
}

struct MillenniumDosColonyIndexedTextStep {
    MillenniumDosPostGxSequenceResult result;
    MillenniumDosColonyIndexedTextCursor cursor;
    bool complete = false;
};

[[nodiscard]] inline MillenniumDosColonyIndexedTextStep
advance_millennium_dos_colony_indexed_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosColonyListCursor& list,
    const MillenniumDosColonyIndexedTextCursor& cursor) {
    MillenniumDosColonyIndexedTextStep out;
    out.result.error = "Colony text requires its owned indexed stream";
    const auto initial = begin_millennium_dos_colony_indexed_text(game, bank, memory, list, cursor.caller);
    if (!initial || cursor.index != initial->index || cursor.start != initial->start
        || cursor.end != initial->end || cursor.stream.generation != initial->stream.generation
        || cursor.stream.game_segment != initial->stream.game_segment || cursor.stream.cx != 0x71ca
        || cursor.stream.ax != list.ax || !cursor.stream.map_navigation
        || cursor.stream.helper_segment != initial->stream.helper_segment
        || cursor.stream.helper_offset < cursor.start || cursor.stream.helper_offset > cursor.end
        || cursor.stream.remaining != 1 || cursor.stream.stream_call_depth
        || (driver.size() != 2040 && driver.size() != 1024) || to_hex(sha256(driver))
            != (driver.size() == 1024 ? "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"
                : "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"))
        return out;
    out.result = advance_millennium_dos_post_gx_stream(game, cursor.stream, memory,
        driver, driver_segment, &vga);
    if (!out.result.accepted) return out;
    out.cursor = cursor;
    if (cursor.stream.helper_offset == cursor.end) {
        // The shared renderer's outer-loop continuation is unrelated to
        // $0666. Its effects save $05ca/$05cc; restore the actual caller.
        out.complete = true;
        out.result.checkpoint = cursor.caller;
    } else {
        if (out.result.checkpoint.helper_offset != cursor.stream.helper_offset + 1U) {
            out.result = {};
            out.result.error = "Colony text returned an unexpected stream step";
            return out;
        }
        out.cursor.stream = out.result.checkpoint;
    }
    return out;
}

} // namespace eon

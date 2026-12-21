#pragma once

#include "engine/millennium_dos_home_order_redraw.hpp"

namespace eon {

// $ae89 makes two successive $0666 calls. Keep the caller while the
// existing $05f7 renderer advances the stream. $aec5 remains a separate
// boundary because it restores DS and starts the next drawing service.
struct MillenniumDosHomeOrderTextCursor {
    MillenniumDosPostGxSequenceCheckpoint caller, stream;
    std::uint16_t index = 0, start = 0, end = 0;
};

struct MillenniumDosHomeOrderTextStep {
    MillenniumDosPostGxSequenceResult result;
    MillenniumDosHomeOrderTextCursor cursor;
    bool complete = false;
};

[[nodiscard]] inline std::optional<MillenniumDosHomeOrderTextCursor>
begin_millennium_dos_home_order_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& caller) {
    const bool first = caller.next_instruction == 0xaebd && caller.next_target == 0x0666
        && caller.ax == 0x3b;
    const bool second = caller.next_instruction == 0xaec5 && caller.next_target == 0x0666;
    if ((!first && !second) || !caller.generation || !caller.game_segment || !caller.eon_owned
        || caller.original_execution_observed || !caller.map_navigation || caller.helper_segment
        || caller.helper_offset || caller.remaining || caller.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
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
    const auto cs = caller.game_segment;
    for (const auto& [start, count] : {std::pair{0xae89U, 0x3cU}, {0x0666U, 0x1cU}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return std::nullopt;
    const auto pool = word(cs, 0x0114), segment = word(cs, 0x0116);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || !segment || !*segment
        || word(cs, 0xda2a) != caller.si || caller.si < 4 || (caller.si - 4U) % 0x50U
        || (caller.si - 4U) / 0x50U >= 32 || word(*pool, caller.si + 0x1aU) != 14
        || word(*pool, caller.si + 0x10U) != 45 || word(*pool, caller.si + 0x12U) != 0
        || byte(cs, 0xda39) != byte(*pool, caller.si + 0x0eU)
        || !byte(cs, 0x05c8) || (!first && byte(cs, 0x05c8) != 0))
        return std::nullopt;
    const auto type = byte(*pool, caller.si);
    // These names already have stable localization keys. Other types remain
    // a presentation boundary until their visible names are registered.
    if (!type || (*type != 1 && *type != 6)) return std::nullopt;
    const auto index = static_cast<std::uint16_t>(first ? 0x3bU : *type + 0x41U);
    if (second && caller.ax != index) return std::nullopt;
    const unsigned table = 2U * index;
    const auto start = word(*segment, table);
    if (!start || table + 1U >= bank.size()
        || *start != static_cast<unsigned>(bank[table] | (bank[table + 1U] << 8U))
        || *start >= bank.size()) return std::nullopt;
    // $077e consumes the operands of these commands, including zero bytes.
    // Stop at the first unconsumed zero, with a bound on the entire stream.
    unsigned end = *start;
    while (end < bank.size() && end - *start <= 80U && bank[end]) {
        const auto op = bank[end];
        unsigned width = 1;
        if (op == 0x10 || op == 0x11) width = 2;
        else if (op == 0x16 || op == 0x12) width = 3;
        else if (op < 0x20 || op >= 0x80) return std::nullopt;
        if (end + width > bank.size()) return std::nullopt;
        end += width;
    }
    if (end >= bank.size() || end - *start > 80U || bank[end]) return std::nullopt;
    for (unsigned at = table; at <= table + 1U; ++at)
        if (byte(*segment, at) != bank[at]) return std::nullopt;
    for (unsigned at = *start; at <= end; ++at)
        if (byte(*segment, at) != bank[at]) return std::nullopt;
    MillenniumDosHomeOrderTextCursor out;
    out.caller = caller; out.stream = caller; out.index = index; out.start = *start;
    out.end = static_cast<std::uint16_t>(end);
    out.stream.next_instruction = 0x067b; out.stream.next_target = 0x05f7;
    out.stream.helper_segment = *segment; out.stream.helper_offset = *start;
    out.stream.remaining = 1;
    return out;
}

[[nodiscard]] inline MillenniumDosHomeOrderTextStep
finish_millennium_dos_home_order_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const NativeRuntimeMemory& memory,
    const MillenniumDosHomeOrderTextCursor& cursor) {
    MillenniumDosHomeOrderTextStep out;
    out.result.error = "Home order text requires its owned terminal stream";
    const auto initial = begin_millennium_dos_home_order_text(game, bank, memory, cursor.caller);
    const auto& stream = cursor.stream;
    if (!initial || cursor.index != initial->index || cursor.start != initial->start || cursor.end != initial->end
        || stream.generation != initial->stream.generation || stream.game_segment != initial->stream.game_segment
        || stream.next_instruction != 0x067b || stream.next_target != 0x05f7
        || stream.helper_segment != initial->stream.helper_segment || stream.helper_offset != cursor.end
        || stream.remaining != 1 || stream.stream_call_depth || stream.ax != cursor.caller.ax
        || !stream.eon_owned || stream.original_execution_observed || !stream.map_navigation) return out;
    out.result.effects = {"millennium-home-order-text-return-" + std::to_string(stream.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, stream.game_segment, 0x05ca},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(cursor.end + 1U)},
        {2, {NativeRuntimeAddressSpace::dos_segmented, stream.game_segment, 0x05cc},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, stream.helper_segment}}};
    out.result.checkpoint = cursor.caller;
    out.result.checkpoint.next_target = 0;
    out.result.accepted = true; out.result.error.clear(); out.complete = true; out.cursor = cursor;
    return out;
}

[[nodiscard]] inline MillenniumDosHomeOrderTextStep
advance_millennium_dos_home_order_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosHomeOrderTextCursor& cursor) {
    MillenniumDosHomeOrderTextStep out;
    out.result.error = "Home order text requires its owned indexed stream";
    const auto initial = begin_millennium_dos_home_order_text(game, bank, memory, cursor.caller);
    const auto& stream = cursor.stream;
    if (!initial || cursor.index != initial->index || cursor.start != initial->start || cursor.end != initial->end
        || stream.generation != initial->stream.generation || stream.game_segment != initial->stream.game_segment
        || stream.next_instruction != 0x067b || stream.next_target != 0x05f7
        || stream.helper_segment != initial->stream.helper_segment || stream.helper_offset < cursor.start
        || stream.helper_offset > cursor.end || stream.remaining != 1 || stream.stream_call_depth
        || stream.ax != cursor.caller.ax || !stream.eon_owned || stream.original_execution_observed
        || !stream.map_navigation) return out;
    if (stream.helper_offset == cursor.end)
        return finish_millennium_dos_home_order_text(game, bank, memory, cursor);
    out.result = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
    if (!out.result.accepted) return out;
    const auto& next = out.result.checkpoint;
    if (next.next_instruction != 0x067b || next.next_target != 0x05f7
        || next.helper_segment != stream.helper_segment || next.helper_offset <= stream.helper_offset
        || next.helper_offset > cursor.end || next.stream_call_depth) {
        out.result = {};
        out.result.error = "Home order text returned an unexpected stream step";
        return out;
    }
    out.cursor = cursor; out.cursor.stream = next;
    return out;
}

// $aebd restores the saved AX and indexes the object name before the
// second $0666. $0666 clears the text mode before entering $05f7.
// Enter the first $0666 call. Its mode clear precedes the stream renderer.
[[nodiscard]] inline MillenniumDosHomeOrderTextStep
start_millennium_dos_home_order_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& caller) {
    MillenniumDosHomeOrderTextStep out;
    out.result.error = "Home order text requires the owned first call";
    if (caller.next_instruction != 0xaebd) return out;
    const auto cursor = begin_millennium_dos_home_order_text(game, bank, memory, caller);
    if (!cursor) return out;
    out.result.effects = {"millennium-home-order-text-start-" + std::to_string(caller.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, caller.game_segment, 0x05c8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    out.cursor = *cursor; out.result.checkpoint = cursor->stream;
    out.result.accepted = true; out.result.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult
begin_millennium_dos_home_order_name(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& returned) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Home order name requires the first text return";
    if (returned.next_instruction != 0xaebd || returned.next_target || returned.ax != 0x3b
        || !returned.generation || !returned.game_segment) return out;
    const auto word = [&](std::uint16_t seg, std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = memory.read_dos_owned_byte(seg, at);
        const auto hi = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = returned.game_segment;
    auto first_call = returned;
    first_call.next_target = 0x0666;
    const auto first = begin_millennium_dos_home_order_text(game, bank, memory, first_call);
    const auto pool = word(cs, 0x0114), end = word(cs, 0x05ca), segment = word(cs, 0x05cc);
    if (!first || !pool || !*pool || !end || *end != first->end + 1U
        || !segment || segment != word(cs, 0x0116)) return out;
    const auto type = memory.read_dos_owned_byte(*pool, returned.si);
    if (!type || (*type != 1 && *type != 6)) return out;
    // Verify that the first indexed stream really returned at its terminator.
    auto next = returned;
    next.next_instruction = 0xaec5; next.next_target = 0x0666;
    next.ax = static_cast<std::uint16_t>(*type + 0x41U);
    if (!begin_millennium_dos_home_order_text(game, bank, memory, next)) return out;
    out.effects = {"millennium-home-order-name-" + std::to_string(next.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05c8}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    out.checkpoint = next; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

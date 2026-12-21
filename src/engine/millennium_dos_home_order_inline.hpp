#pragma once

#include "engine/millennium_dos_home_order_text.hpp"

namespace eon {

// $aec5 saves the object segment and calls $05c2. The latter takes its
// stream from the return address at $aecb, then returns past its terminator.
struct MillenniumDosHomeOrderInlineCursor {
    MillenniumDosPostGxSequenceCheckpoint caller, stream;
};

struct MillenniumDosHomeOrderInlineStep {
    MillenniumDosPostGxSequenceResult result;
    MillenniumDosHomeOrderInlineCursor cursor;
    bool complete = false;
};

[[nodiscard]] inline std::optional<MillenniumDosHomeOrderInlineCursor>
begin_millennium_dos_home_order_inline(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& caller) {
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || !caller.map_navigation || caller.next_instruction != 0xaec5 || caller.next_target
        || (caller.ax != 0x42 && caller.ax != 0x47) || caller.helper_segment || caller.helper_offset
        || caller.remaining || caller.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(caller.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0xaec5U, 0x0aU}, {0x05c2U, 6U}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return std::nullopt;
    // The inline stream is a glyph, a foreground command and its operand,
    // followed by the terminator. Check these boundaries against the image.
    if (game[0xaecb - 0x100] != 0x3a || game[0xaecc - 0x100] != 0x10
        || game[0xaece - 0x100] != 0) return std::nullopt;
    MillenniumDosHomeOrderInlineCursor out{caller, caller};
    out.stream.next_instruction = 0x067b; out.stream.next_target = 0x05f7;
    out.stream.helper_segment = caller.game_segment; out.stream.helper_offset = 0xaecb;
    out.stream.remaining = 1;
    return out;
}

[[nodiscard]] inline MillenniumDosHomeOrderInlineStep
advance_millennium_dos_home_order_inline(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosHomeOrderInlineCursor& cursor) {
    MillenniumDosHomeOrderInlineStep out;
    out.result.error = "Home order inline stream is detached";
    const auto initial = begin_millennium_dos_home_order_inline(game, memory, cursor.caller);
    const auto& stream = cursor.stream;
    if (!initial || stream.generation != cursor.caller.generation
        || stream.game_segment != cursor.caller.game_segment || !stream.eon_owned
        || stream.original_execution_observed || !stream.map_navigation || stream.ax != cursor.caller.ax
        || stream.next_instruction != 0x067b || stream.next_target != 0x05f7
        || stream.helper_segment != stream.game_segment || stream.remaining != 1 || stream.stream_call_depth
        || (stream.helper_offset != 0xaecb && stream.helper_offset != 0xaecc && stream.helper_offset != 0xaece))
        return out;
    if (stream.helper_offset != 0xaece) {
        out.result = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
        if (!out.result.accepted) return out;
        const auto expected = stream.helper_offset == 0xaecb ? 0xaecc : 0xaece;
        if (out.result.checkpoint.helper_offset != expected || out.result.checkpoint.stream_call_depth) {
            out.result = {}; out.result.error = "Unexpected home order inline command"; return out;
        }
        out.cursor = cursor; out.cursor.stream = out.result.checkpoint;
        return out;
    }
    out.result.effects = {"millennium-home-order-inline-return-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, stream.game_segment, 0x05ca},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0xaecf},
        {2, {NativeRuntimeAddressSpace::dos_segmented, stream.game_segment, 0x05cc},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, stream.game_segment}}};
    out.result.checkpoint = cursor.caller;
    out.result.checkpoint.next_instruction = 0xaecf;
    out.result.accepted = true; out.result.error.clear(); out.complete = true; out.cursor = cursor;
    return out;
}

} // namespace eon

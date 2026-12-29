#pragma once

#include "engine/millennium_dos_target_order_object.hpp"

namespace eon {

struct MillenniumDosTargetOrderStatusResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
};

// $aed8 increments BX after selecting $6a. The indexed stream only
// positions the cursor, selects a foreground and invokes $69 (spaces).
// Return at $aede before consuming the saved DX for the next text call.
[[nodiscard]] inline MillenniumDosTargetOrderStatusResult
render_millennium_dos_target_order_status_prefix(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& caller) {
    MillenniumDosTargetOrderStatusResult out;
    out.error = "Target order status requires the owned state-three object return";
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || !caller.map_navigation || caller.next_instruction != 0xaed8 || caller.next_target
        || (caller.ax != 0x42 && caller.ax != 0x47) || caller.helper_segment || caller.helper_offset || caller.remaining
        || caller.stream_call_depth || game.size() != 54391 || bank.size() != 12494
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = caller.game_segment;
    for (const auto& [start, count] : {std::pair{0xaed8U, 0x0aU}, {0x0666U, 0x1cU},
             {0x05f7U, 27U}, {0x0653U, 0x13U}, {0x07bdU, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto pool = word(cs, 0x0114), bank_segment = word(cs, 0x0116);
    out.error = "Target status object differs";
    if (word(cs, 0x0112) != 4 || !pool || !*pool || !bank_segment || !*bank_segment
        || word(cs, 0xda2a) != caller.si || caller.si < 4 || (caller.si - 4U) % 0x50U
        || (caller.si - 4U) / 0x50U >= 32
        || (byte(*pool, caller.si) != 1 && byte(*pool, caller.si) != 6)
        || caller.ax != byte(*pool, caller.si).value_or(0) + 0x41U
        || word(*pool, caller.si + 0x1aU) != 3 || !word(cs, 0xada6)
        || word(cs, 0xada6) != byte(*pool, caller.si + 0x0fU)
        || caller.cx != (0x0300U | *word(cs, 0xada6))
        || word(*pool, caller.si + 0x10U) != word(cs, 0xada8)
        || word(*pool, caller.si + 0x12U) != word(cs, 0xadaa)
        || word(cs, 0x05cc) != *pool || byte(cs, 0x05c8) != 0) return out;
    // The type-one name is a variable-length, zero-terminated object field.
    // $05f7 leaves $05ca just past its terminator. Type six ends at +9.
    if (byte(*pool, caller.si) == 6) {
        if (word(cs, 0x05ca) != caller.si + 0x0aU) return out;
    } else {
        unsigned end = 1;
        for (; end <= 11; ++end) {
            const auto ch = byte(*pool, caller.si + end);
            if (!ch) return out;
            if (!*ch) break;
        }
        if (end > 11 || word(cs, 0x05ca) != caller.si + end + 1U) return out;
    }
    out.error = "Target status bank differs";
    // These are the only two streams admitted for this call. Verify the
    // table entries and every command/operand against the original bank.
    for (const auto& [index, start, size] : {std::tuple{0x6aU, 0x772U, 12U}, {0x69U, 0x76eU, 4U}}) {
        if (word(*bank_segment, index * 2U) != start
            || static_cast<unsigned>(bank[index * 2U] | (bank[index * 2U + 1U] << 8U)) != start)
            return out;
        for (unsigned i = 0; i < size; ++i)
            if (byte(*bank_segment, start + i) != bank[start + i]) return out;
    }
    auto memory = initial;
    auto stream = caller;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7; stream.ax = 0x6a;
    stream.helper_segment = *bank_segment; stream.helper_offset = 0x772; stream.remaining = 1;
    for (unsigned budget = 0; budget < 32; ++budget) {
        const auto op = memory.read_dos_owned_byte(stream.helper_segment, stream.helper_offset);
        if (!op) return out;
        if (!*op && !stream.stream_call_depth) {
            if (stream.helper_segment != *bank_segment || stream.helper_offset != 0x77d) return out;
            NativeRuntimeEffectBatch effects{"target-order-status-return-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, 0x77e},
                {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, *bank_segment}}};
            if (!memory.apply(effects).accepted) return out;
            out.checkpoint = caller; out.checkpoint.next_instruction = 0xaede; out.checkpoint.ax = 0x6a;
            out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
        }
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
        if (!step.accepted || step.checkpoint.next_instruction != 0x067b
            || step.checkpoint.next_target != 0x05f7 || step.checkpoint.stream_call_depth > 1) {
            out.error = step.error; return out;
        }
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
        stream = step.checkpoint;
    }
    out.error = "Target order status exceeded its stream budget";
    return out;
}

} // namespace eon

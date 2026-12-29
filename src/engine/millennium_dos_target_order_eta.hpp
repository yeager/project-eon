#pragma once

#include "engine/millennium_dos_target_order_date.hpp"

namespace eon {

struct MillenniumDosTargetOrderEtaResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::string drawn;
};

// $af2d loads two words. The upper word is divided by 365, and
// $700/$6ec/$6f6 print the quotient, remainder and high byte of the
// first word. Stop before the tail jump that prints its low byte.
[[nodiscard]] inline MillenniumDosTargetOrderEtaResult
render_millennium_dos_target_order_eta_prefix(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& caller) {
    MillenniumDosTargetOrderEtaResult out;
    out.error = "Target order ETA requires the owned date return";
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || !caller.map_navigation || caller.next_instruction != 0xaf2d || caller.next_target
        || caller.ax != 0x6c || !caller.dx || caller.helper_segment || caller.helper_offset
        || caller.remaining || caller.stream_call_depth || game.size() != 54391 || bank.size() != 12494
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
    out.error = "Target order ETA code differs";
    for (const auto& [start, count] : {std::pair{0xaf2dU, 0x23U}, {0x06ecU, 0x50U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    out.error = "Target order ETA object or format state differs";
    const auto pool = word(cs, 0x0114), bank_segment = word(cs, 0x0116), object = word(cs, 0xda2a);
    const auto flag = byte(cs, 0x06db);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || !bank_segment || !*bank_segment || !object
        || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || caller.si != *object + 0x10U) return out;
    out.error = "Target order ETA object fields differ";
    if ((byte(*pool, *object) != 1 && byte(*pool, *object) != 6)
        || word(*pool, *object + 0x1aU) != 3) return out;
    out.error = "Target order ETA text state differs";
    if (byte(cs, 0x05c8) != 0 || word(cs, 0x05ca) != 0x7b1
        || word(cs, 0x05cc) != *bank_segment || !flag || *flag > 2) return out;
    const auto category = byte(*pool, *object + 0x0fU);
    if (!category || *category < 8 || *category >= 46 || caller.cx != (0x0300U | *category)) return out;

    // $715 emits spaces or zeros according to $6db. Each units digit
    // clears the flag at $70c. The final low-byte group is pending.
    std::uint8_t format = *flag;
    std::string glyphs;
    const auto number = [&](unsigned value, std::initializer_list<unsigned> divisors) {
        for (const auto divisor : divisors) {
            const auto digit = value / divisor; value %= divisor;
            if (digit) { format = 1; glyphs.push_back(static_cast<char>('0' + digit)); }
            else if (format != 2) glyphs.push_back(format ? '0' : ' ');
        }
        glyphs.push_back(static_cast<char>('0' + value));
        format = 0;
    };
    const unsigned upper = *word(*pool, *object + 0x12U);
    const unsigned lower = *word(*pool, *object + 0x10U);
    if (upper / 365U > 99 || caller.dx != static_cast<std::uint16_t>(
            static_cast<std::uint8_t>(lower + (lower >> 8U)) + upper)) return out;
    number(upper / 365U, {10});
    number(upper % 365U, {1000, 100, 10});
    number(lower >> 8U, {100, 10});
    out.error = "Target order ETA glyph lacks owned source";
    auto memory = initial;
    for (const auto glyph : glyphs) {
        // $77e accepts AL directly. Reuse the owned stream glyph renderer
        // with an existing bank byte of the same value as its input carrier.
        // No bank bytes are changed and no stream return is committed.
        const auto found = std::find(bank.begin(), bank.end(), static_cast<std::uint8_t>(glyph));
        if (found == bank.end()) return out;
        const auto at = static_cast<std::uint16_t>(found - bank.begin());
        if (memory.read_dos_owned_byte(*bank_segment, at) != static_cast<std::uint8_t>(glyph)) return out;
        auto stream = caller;
        stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
        stream.helper_segment = *bank_segment; stream.helper_offset = at; stream.remaining = 1;
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
        if (!step.accepted || step.checkpoint.helper_offset != at + 1U) { out.error = step.error; return out; }
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
        out.drawn.push_back(glyph);
    }
    NativeRuntimeEffectBatch reset{"target-order-eta-format-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    if (!memory.apply(reset).accepted) return out;
    out.checkpoint = caller; out.checkpoint.next_instruction = 0xaf4d;
    out.checkpoint.ax = static_cast<std::uint8_t>(lower); out.checkpoint.si += 4;
    out.checkpoint.cx = 0; out.checkpoint.dx = 0;
    out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

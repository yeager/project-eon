#pragma once

#include "engine/millennium_dos_target_order_eta.hpp"

namespace eon {

struct MillenniumDosTargetOrderEtaTailResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::string drawn;
};

// $af4d tail-jumps to $6f6 with the low byte of the first word.
// $715 emits the hundreds and tens, then $70c clears the format
// flag before $712 jumps to $77e for the units digit. The caller's
// return address is still required after that final glyph.
[[nodiscard]] inline MillenniumDosTargetOrderEtaTailResult
advance_millennium_dos_target_order_eta_tail(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& caller) {
    MillenniumDosTargetOrderEtaTailResult out;
    out.error = "Target order ETA tail requires its owned decimal prefix";
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || !caller.map_navigation || caller.next_instruction != 0xaf4d || caller.next_target
        || caller.ax > 255 || caller.cx || caller.dx || caller.helper_segment || caller.helper_offset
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
    for (const auto& [start, count] : {std::pair{0xaf4dU, 3U}, {0x06f6U, 0x46U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto pool = word(cs, 0x0114), bank_segment = word(cs, 0x0116), object = word(cs, 0xda2a);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || !bank_segment || !*bank_segment || !object
        || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || caller.si != *object + 0x14U || (byte(*pool, *object) != 1 && byte(*pool, *object) != 6)
        || !word(*pool, *object + 0x10U) || static_cast<std::uint8_t>(*word(*pool, *object + 0x10U)) != caller.ax
        || word(*pool, *object + 0x1aU) != 3
        || byte(cs, 0x05c8) != 0 || byte(cs, 0x06db) != 0
        || word(cs, 0x05ca) != 0x7b1 || word(cs, 0x05cc) != *bank_segment) return out;
    const auto category = byte(*pool, *object + 0x0fU);
    if (!category || *category < 8 || *category >= 46 || caller.cx != 0) return out;

    auto memory = initial;
    unsigned remainder = caller.ax;
    std::string glyphs;
    bool started = false;
    for (const unsigned divisor : {100U, 10U}) {
        const unsigned digit = remainder / divisor;
        remainder %= divisor;
        if (digit || started) { glyphs.push_back(static_cast<char>('0' + digit)); started = true; }
        else glyphs.push_back(' ');
    }
    for (const char glyph : glyphs) {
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
    // $70a converts the remainder to ASCII and $70c resets $6db.
    // The final glyph is still pending at the source jump.
    NativeRuntimeEffectBatch reset{"target-order-eta-tail-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    if (!memory.apply(reset).accepted) return out;
    out.checkpoint = caller; out.checkpoint.next_instruction = 0x0712;
    out.checkpoint.ax = static_cast<std::uint16_t>('0' + remainder); out.checkpoint.cx = 0;
    out.checkpoint.dx = static_cast<std::uint16_t>(remainder);
    out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

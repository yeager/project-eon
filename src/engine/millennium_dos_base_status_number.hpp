#pragma once

#include "engine/millennium_dos_analysis_short.hpp"

namespace eon {

struct MillenniumDosBaseStatusNumber {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
};

// $06f6 prints the unsigned low byte selected at $a1e5. The following
// $a1ec call prints index zero (one space). The next indexed call is pending.
[[nodiscard]] inline MillenniumDosBaseStatusNumber render_millennium_dos_base_status_number(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosBaseStatusNumber out;
    out.error = "Base status number requires the owned $a1ec EGA caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x85d4 || prior.next_instruction != 0xa1ec
        || prior.next_target != 0x06f6 || prior.ax > 0xff || prior.remaining || prior.stream_call_depth
        || !driver_segment || initial_vga.checkpoint().generation != prior.generation
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || driver.size() != 2040 || to_hex(sha256(driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xa1d1U, 0x2bU}, {0x06f6U, 0x46U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto data = word(cs, 0x0116), record = word(cs, 0xda20);
    if (!data || !*data || !record || !*record || *record > 0xff52
        || word(*data, 0) != 0x0366 || bank[0x0366] != 0x20 || bank[0x0367] != 0
        || byte(*data, 0x0366) != 0x20 || byte(*data, 0x0367) != 0
        || byte(cs, 0x05c8) != 1 || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment)
        return out;
    const auto damage = word(cs, *record + 0xa8U);
    const auto flag = byte(cs, 0x06db);
    if (!damage || !*damage || static_cast<std::uint8_t>(*damage) != prior.ax || !flag || *flag > 2)
        return out;
    auto memory = initial;
    auto vga = initial_vga;
    const auto store_flag = [&](std::uint8_t value) {
        NativeRuntimeEffectBatch effects{"base-status-number-flag-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value}}};
        return memory.apply(effects).accepted;
    };
    const auto glyph = [&](std::uint8_t ch) {
        const auto draw = draw_millennium_dos_analysis_digit(game, driver, memory, vga.checkpoint(),
            cs, driver_segment, ch);
        if (!draw.accepted) { out.error = draw.error; return false; }
        const auto ports = vga.execute_ega_f4_selected_text_ports(driver, draw.ports, prior.generation);
        if (!ports.accepted) { out.error = ports.error; return false; }
        const auto applied = memory.apply(draw.effects);
        if (!applied.accepted) { out.error = applied.error; return false; }
        return true;
    };
    // $6f6 divides by 100, then $700 divides the remainder by 10.
    // $715 suppresses zero digits only when the leading flag is 2.
    unsigned leading = *flag;
    const unsigned value = static_cast<std::uint8_t>(prior.ax);
    for (const unsigned digit : {value / 100U, (value / 10U) % 10U}) {
        if (digit) {
            if (!store_flag(1) || !glyph(static_cast<std::uint8_t>('0' + digit))) return out;
            leading = 1;
        } else if (leading != 2 && !glyph(leading ? '0' : ' ')) return out;
    }
    if (!store_flag(0) || !glyph(static_cast<std::uint8_t>('0' + value % 10U)) || !glyph(' '))
        return out;
    // $a1ee invokes $068a with index zero. Its sole space advances the
    // cursor, and $05f7 saves DS:SI just beyond the terminating zero.
    NativeRuntimeEffectBatch finish{"base-status-number-space-return-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0x0368},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, *data}}};
    if (!memory.apply(finish).accepted) return out;
    out.checkpoint = prior;
    out.checkpoint.ax = static_cast<std::uint16_t>(0x1a2U + (*damage >> 8U));
    out.checkpoint.next_instruction = 0xa1fc; out.checkpoint.next_target = 0x068a;
    out.memory = std::move(memory); out.vga = std::move(vga);
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

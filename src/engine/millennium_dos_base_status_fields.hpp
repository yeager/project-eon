#pragma once

#include "engine/millennium_dos_base_status_graphics.hpp"
#include "engine/millennium_dos_analysis_short.hpp"

namespace eon {

// $a265 sets the background, positions and prints the two bounded
// percentages. $a293 selects the next status path and $a29f returns.
// The caller's $a1a8 work is a separate drawing boundary.
[[nodiscard]] inline MillenniumDosBaseStatusGraphics render_millennium_dos_base_status_fields(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosBaseStatusGraphics out;
    out.error = "Base status fields require the owned EGA heading return";
    const bool active = prior.status_update_dispatch && prior.next_instruction == 0xa265;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || (!active && (!prior.map_navigation || prior.cx != 0x85d4)) || prior.next_instruction != 0xa265
        || prior.next_target || prior.ax != 0xc8 || prior.remaining || prior.stream_call_depth
        || !driver_segment || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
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
    for (const auto& [start, count] : {std::pair{0xa265U, 0x3aU}, {0x06cfU, 12U},
             {0x0700U, 0x3cU}, {0x073cU, 0x42U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto record = word(cs, 0xda20);
    const auto flag = byte(cs, 0x06db);
    if (!record || !*record || *record > 0xffe5U || !flag || *flag > 2
        || byte(cs, 0xda05) != 4 || byte(cs, 0x05c8) != 0
        || (!active && (word(cs, 0x75a6) != 0x30cf || byte(cs, 0x75a8) != 3))
        || (active && (byte(cs, 0xda30) != 1 || byte(cs, 0x07d8) != 0))) return out;
    const auto kind = byte(cs, *record + 0x1aU);
    const auto first = word(cs, *record + 0x22U), second = word(cs, *record + 0x20U);
    if (!kind || !first || !second) return out;
    auto memory = initial;
    auto vga = initial_vga;
    const auto put_flag = [&](std::uint8_t value) {
        NativeRuntimeEffectBatch effects{"base-status-decimal-flag-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value}}};
        return memory.apply(effects).accepted;
    };
    const auto apply = [&](const NativeRuntimeEffectBatch& effects) {
        return effects.effects.empty() || memory.apply(effects).accepted;
    };
    const auto color = set_millennium_dos_analysis_color(game, driver, memory, cs, driver_segment, true, 1);
    if (!color.accepted || !apply(color.effects)) { out.error = color.error; return out; }
    const auto position = [&](std::uint16_t pos) {
        const auto step = position_millennium_dos_f4_selected_text(game, driver, memory, cs, driver_segment,
            pos, false, false, false, true);
        if (!step.accepted) { out.error = step.error; return false; }
        return apply(step.effects);
    };
    const auto glyph = [&](std::uint8_t ch) {
        const auto step = draw_millennium_dos_analysis_digit(game, driver, memory, vga.checkpoint(),
            cs, driver_segment, ch, false, true);
        if (!step.accepted) { out.error = step.error; return false; }
        const auto ports = vga.execute_ega_opaque_text_ports(driver, step.ports, prior.generation);
        if (!ports.accepted) { out.error = ports.error; return false; }
        return apply(step.effects);
    };
    const auto decimal = [&](std::uint16_t value) {
        const unsigned n = std::min<unsigned>(value, 99U);
        const unsigned tens = n / 10U;
        const auto current = memory.read_dos_owned_byte(cs, 0x06db);
        if (!current || *current > 2) return false;
        // $0715 suppresses the tens glyph when the flag is 2.
        if (tens) {
            if (!put_flag(1) || !glyph(static_cast<std::uint8_t>('0' + tens))) return false;
        } else if (*current != 2 && !glyph(*current ? '0' : ' ')) return false;
        return put_flag(0) && glyph(static_cast<std::uint8_t>('0' + n % 10U));
    };
    if (!position(0x1208) || !decimal(*first) || !position(0x121e) || !decimal(*second)) return out;
    NativeRuntimeEffectBatch finish{"base-status-flags-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda30}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(*kind == 1 ? 1 : 0)}}};
    if (!apply(finish)) return out;
    out.checkpoint = prior; out.checkpoint.next_instruction = active ? 0xa35b : 0x8603;
    // $a248 returns to its caller; $a35b next calls $a1a8.
    out.checkpoint.next_target = active ? 0xa1a8 : 0;
    out.checkpoint.ax = static_cast<std::uint16_t>(*kind == 1 ? 1 : 0);
    out.memory = std::move(memory); out.vga = std::move(vga);
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

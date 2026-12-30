#pragma once

#include "engine/millennium_dos_status_inline_stream.hpp"
#include "engine/millennium_dos_analysis_short.hpp"
#include "engine/millennium_dos_energy_number_draw.hpp"

namespace eon {

struct MillenniumDosStatusInlineNumber {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
};

// $a383 calls the word formatter at $06f6. Stop at $a386 before
// the counter/animation branch, retaining the actual digit effects.
[[nodiscard]] inline MillenniumDosStatusInlineNumber render_millennium_dos_status_inline_number(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::span<const std::uint8_t> driver, std::uint16_t driver_segment) {
    MillenniumDosStatusInlineNumber out;
    out.error = "Status number requires owned $a380 word formatter";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.next_instruction != 0xa380 || prior.next_target
        || prior.remaining || prior.stream_call_depth || !driver_segment
        || initial_vga.checkpoint().generation != prior.generation || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xa380U, 6U}, {0x06f6U, 0x46U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (initial.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    const auto lo = initial.read_dos_owned_byte(cs, 0xa19e), hi = initial.read_dos_owned_byte(cs, 0xa19f);
    const auto flag = initial.read_dos_owned_byte(cs, 0x06db);
    if (!lo || !hi || !flag || *flag > 2 || initial.read_dos_owned_byte(cs, 0x05c8) != 0) return out;
    const auto value = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    if (value != prior.ax || value > 999) return out;
    auto memory = initial;
    auto vga = initial_vga;
    const auto glyph = [&](std::uint8_t ch) {
        if (vga.checkpoint().current_mode == 0x13) {
            const auto draw = step_millennium_dos_mcga_analysis_text(game, driver, memory,
                vga.checkpoint(), cs, driver_segment, 1, ch);
            if (!draw.accepted) { out.error = draw.error; return false; }
            return draw.effects.effects.empty() || memory.apply(draw.effects).accepted;
        }
        const auto draw = draw_millennium_dos_energy_ega_glyph(game, driver, memory, vga.checkpoint(),
            cs, driver_segment, ch, false, std::nullopt);
        if (!draw.accepted) { out.error = draw.error; return false; }
        const auto ports = draw.ports.size() == 66
            ? vga.execute_ega_opaque_text_ports(driver, draw.ports, prior.generation)
            : vga.execute_ega_f4_selected_text_ports(driver, draw.ports, prior.generation);
        if (!ports.accepted) { out.error = ports.error; return false; }
        return memory.apply(draw.effects).accepted;
    };
    const auto set_flag = [&](unsigned f) {
        return memory.apply({"status-inline-number-flag-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(f)}}}).accepted;
    };
    unsigned leading = *flag;
    for (const unsigned digit : {value / 100U, (value / 10U) % 10U}) {
        if (digit) {
            if (!set_flag(1) || !glyph(static_cast<std::uint8_t>('0' + digit))) return out;
            leading = 1;
        } else if (leading != 2 && !glyph(leading ? '0' : ' ')) return out;
    }
    if (!set_flag(0) || !glyph(static_cast<std::uint8_t>('0' + value % 10U))) return out;
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xa386; out.checkpoint.next_target = 0;
    out.memory = std::move(memory); out.vga = std::move(vga);
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

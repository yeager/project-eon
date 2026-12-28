#pragma once

#include "engine/millennium_dos_industry_panel_detail.hpp"
#include "engine/millennium_dos_energy_number_draw.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

// Complete one decimal or literal character call on staged state.
[[nodiscard]] inline bool draw_millennium_dos_industry_panel_number(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    NativeRuntimeMemory& memory, MillenniumDosVirtualVgaEonCompatibilityService& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::string& error) {
    error = "Industry number requires an owned formatter call";
    const auto bx = prior.next_instruction == 0x7550
        ? std::optional<std::uint16_t>{prior.industry_panel_saved_bx} : std::nullopt;
    if (!advance_millennium_dos_industry_panel_detail(game, memory, prior, bx).accepted) return false;
    const auto flag = memory.read_dos_owned_byte(prior.game_segment, 0x06db);
    if (!flag || *flag > 2 || memory.read_dos_owned_byte(prior.game_segment, 0x05c8) != 0) return false;
    std::vector<std::uint8_t> glyphs;
    if (prior.next_target == 0x06e2 || prior.next_target == 0x06dc) {
        const auto format = static_cast<std::uint8_t>(prior.next_target == 0x06dc ? 2 : *flag);
        const auto digits = format_millennium_dos_energy_decimal(prior.ax, format, true);
        if (!digits.count) return false;
        glyphs.assign(digits.glyphs.begin(), digits.glyphs.begin() + digits.count);
    } else if (prior.next_target == 0x070a && prior.ax <= 9) {
        glyphs.push_back(static_cast<std::uint8_t>('0' + prior.ax));
    } else if (prior.next_target == 0x077e && (prior.ax == 0x2e || prior.ax == 0x25)) {
        glyphs.push_back(static_cast<std::uint8_t>(prior.ax));
    } else return false;
    for (const auto glyph : glyphs) {
        if (vga.checkpoint().current_mode == 0x13) {
            const auto transparent = memory.read_dos_owned_byte(prior.game_segment, 0x05c8);
            if (!transparent || *transparent > 1) return false;
            const auto draw = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                prior.game_segment, driver_segment, *transparent ? 2 : 1, glyph);
            if (!draw.accepted) { error = draw.error; return false; }
            if (!draw.effects.effects.empty() && !memory.apply(draw.effects).accepted) return false;
            continue;
        }
        const auto draw = draw_millennium_dos_energy_ega_glyph(game, driver, memory, vga.checkpoint(),
            prior.game_segment, driver_segment, glyph, false, std::nullopt);
        if (!draw.accepted) { error = draw.error; return false; }
        const auto ports = draw.ports.size() == 66
            ? vga.execute_ega_opaque_text_ports(driver, draw.ports, prior.generation)
            : vga.execute_ega_f4_selected_text_ports(driver, draw.ports, prior.generation);
        if (!ports.accepted) { error = ports.error; return false; }
        if (!memory.apply(draw.effects).accepted) return false;
    }
    if (prior.next_target != 0x077e && !memory.apply({
        "millennium-industry-decimal-flag-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x06db},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}}).accepted) return false;
    error.clear();
    return true;
}

} // namespace eon

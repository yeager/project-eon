#pragma once

#include "engine/millennium_dos_industry_panel_detail.hpp"
#include "engine/millennium_dos_f4_ega_screen_restore.hpp"
#include "engine/millennium_dos_research_secondary_services.hpp"
#include "engine/millennium_dos_mcga_map_screen.hpp"

namespace eon {

struct MillenniumDosIndustryInput {
    bool accepted = false, down = false;
};

// $0b9d first waits for release, then a new press. The host retains the
// release observation across polls without advancing the source return.
[[nodiscard]] inline MillenniumDosIndustryInput poll_millennium_dos_industry_input(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosIndustryInput out;
    if (prior.next_instruction != 0x7593 || prior.next_target != 0x0b9d
        || !advance_millennium_dos_industry_panel_detail(game, memory, prior).accepted) return out;
    for (unsigned i = 0; i < 0x3a; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x0b9dU + i))
            != game[0x0a9dU + i]) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return out;
    if (*keyboard) {
        const auto first = byte(0x2f36), second = byte(0x2f23);
        if (!first || !second) return out;
        out.down = *first || *second;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return out;
        out.down = (mouse->buttons & 1U) != 0;
    }
    out.accepted = true;
    return out;
}

[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch> restore_millennium_dos_industry_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosPostGxSequenceCheckpoint& prior,
    MillenniumDosF4SavedScreen saved, std::uint64_t generation, std::string_view hash) {
    const bool mcga = vga.current_mode == 0x13;
    if (prior.next_instruction != 0x7596 || prior.next_target != 0x4bf7 || generation != prior.generation
        || !advance_millennium_dos_industry_panel_detail(game, memory, prior).accepted
        || !vga.function_zero_complete || (!mcga && vga.current_mode != 0x0e) || vga.original_bios_observed
        || vga.generation != generation
        || (!mcga && vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults))
        return std::nullopt;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if (!mcga && ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff)) return std::nullopt;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto matches_word = [&](std::uint16_t at, std::uint16_t value) {
        return byte(at) == static_cast<std::uint8_t>(value)
            && byte(static_cast<std::uint16_t>(at + 1U)) == static_cast<std::uint8_t>(value >> 8U);
    };
    if (!matches_word(0x10a, saved.offset) || !matches_word(0x10c, saved.segment)
        || !matches_word(0x107, 0xa000) || byte(0xda05) != (mcga ? 1 : 4) || byte(0x07d8) != 0) return std::nullopt;
    for (unsigned i = 0; i < 0x70; ++i)
        if (byte(static_cast<std::uint16_t>(0x4bf7U + i)) != game[0x4af7U + i]) return std::nullopt;
    const auto actual = fingerprint_millennium_dos_secondary_screen(memory, saved.segment, saved.offset);
    if (!actual || *actual != hash) return std::nullopt;
    return mcga ? copy_millennium_dos_mcga_map_screen(memory, {generation, saved.segment, saved.offset}, true)
        : copy_millennium_dos_ega_saved_planes(memory, saved);
}

} // namespace eon

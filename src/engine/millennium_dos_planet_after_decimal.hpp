#pragma once

#include "engine/millennium_dos_planet_decimal.hpp"
#include "engine/millennium_dos_map_high_gx_geometry.hpp"

namespace eon {

// The initial life type selects $5ab3 with AX=0, which maps to GX $44.
// The optional $15d text branch and other life types remain boundaries.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult prepare_millennium_dos_planet_life_gx(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> gx, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Planet life graphic requires the owned $84e9/$8503 source-zero path";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_planet_panel || prior.planet_decimal_field != 2
        || prior.planet_life_index < 0x70 || prior.planet_life_index > 0x76
        || prior.planet_indexed_drawn[1]
            != millennium_dos_planet_life_text[prior.planet_life_index - 0x70U].size
        || (prior.planet_indexed_drawn[0] != 4
            && prior.planet_indexed_drawn[0] != 18)
        || gx.size() != 312748 || to_hex(sha256(gx))
            != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto data = word(0x0116);
    if (!data || !*data || byte(0x12cd) != 0 || byte(0x12d2) != 0
        || word(0x7c13) != 0x180c || byte(0x7c16) != 4) return out;
    const auto plan = plan_millennium_dos_planet_info_numbers(
        game, bank, memory, prior.game_segment, *data, 0x8477, 0x068a, 0xd0);
    if (!plan.accepted || (plan.calls[3].argument != 0xf1 && plan.calls[3].argument != 0xeb)
        || plan.calls[5].argument < 0x70 || plan.calls[5].argument > 0x76
        || prior.planet_life_index != plan.calls[5].argument) return out;
    for (const auto& [start, count] : {std::pair{0x84e9U, 0x2eU}, {0x5ab3U, 9U}, {0x5b1fU, 0x1bU},
             {0x55b0U + 0x44U * 6U, 6U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    constexpr unsigned descriptor = 0x55b0U + 0x44U * 6U;
    const auto geometry = millennium_dos_map_high_gx_geometry(0x44);
    if (!geometry || word(descriptor) != geometry->x || word(descriptor + 2U) != geometry->y
        || word(descriptor + 4U) != 0 || word(0x105c) != 180) return out;
    constexpr unsigned entry = 0x4bd3cU + 0x44U * 12U;
    const std::uint32_t at = gx[entry] | (static_cast<std::uint32_t>(gx[entry + 1U]) << 8U)
        | (static_cast<std::uint32_t>(gx[entry + 2U]) << 16U)
        | (static_cast<std::uint32_t>(gx[entry + 3U]) << 24U);
    const auto gx_word = [&](unsigned offset) {
        return static_cast<unsigned>(gx[at + offset]) | (static_cast<unsigned>(gx[at + offset + 1U]) << 8U);
    };
    if (at > gx.size() - 28U || gx[at + 4U] != 2 || gx_word(0x16) != geometry->rows
        || gx_word(0x18) != geometry->columns) return out;
    out.checkpoint = prior;
    if (prior.next_instruction == 0x84e9 && !prior.next_target && prior.ax == plan.calls[9].argument) {
        out.checkpoint.ax = 0; out.checkpoint.next_instruction = 0x8503; out.checkpoint.next_target = 0x5ab3;
    } else if (prior.next_instruction == 0x8503 && prior.next_target == 0x5ab3 && !prior.ax) {
        out.checkpoint.ax = 0x44; out.checkpoint.next_instruction = 0x5ab8; out.checkpoint.next_target = 0x5b1f;
    } else return out;
    out.accepted = true; out.error.clear(); return out;
}

// $5b1f returns to the caller of $5ab3. The next instruction at $8506
// selects sound; no sound or cursor operation has been performed here.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult return_millennium_dos_planet_life_gx(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxEgaReturnCheckpoint& ega, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Planet life graphic return requires the owned $5ab3 caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_planet_panel || prior.planet_decimal_field != 2
        || prior.next_instruction != 0x5ab8 || prior.next_target != 0x5b1f || prior.ax != 0x44
        || ega.generation != prior.generation || ega.game_segment != prior.game_segment
        || !ega.eon_owned || ega.original_execution_observed || ega.ax != 1
        || ega.value_changed != (ega.ax != ega.previous_value)
        || (ega.value_changed ? (ega.next_instruction != 0xd52c || !video || !video->eon_owned
                || video->original_interrupt_observed || video->generation != prior.generation
                || video->game_segment != prior.game_segment || !video->driver_segment
                || video->returned_ax != 0x34 || video->next_address != 0xd52b || video->driver_boundary)
            : (ega.next_instruction != 0x5b94 || video != nullptr))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0x8503U, 0x14U}, {0x5ab3U, 9U}, {0x5b3aU, 0x4bU}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x8506; out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

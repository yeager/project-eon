#pragma once

#include "engine/millennium_dos_file_access_error_services.hpp"
#include "engine/millennium_dos_file_panel_init.hpp"
#include "engine/millennium_dos_file_panel_init_rectangle.hpp"

namespace eon {

// $c672 jumps to $c980. The jump does not create the $742b return
// frame used on initial entry. Keep the existing logical caller intact.
struct MillenniumDosFileErrorReinitStep {
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::uint16_t ds = 0, es = 0;
};

[[nodiscard]] inline bool millennium_dos_file_error_reinit_caller(std::uint16_t cx) {
    return cx == 0x7511 || cx == 0x7519;
}

[[nodiscard]] inline std::optional<MillenniumDosFileErrorReinitStep>
begin_millennium_dos_file_error_reinit(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosFileErrorInputPoll& input) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !millennium_dos_file_error_reinit_caller(prior.cx) || prior.next_instruction != 0xc980
        || prior.next_target || input.phase != MillenniumDosFileErrorInputPhase::complete
        || input.next.instruction != 0xc980 || input.next.target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xc669U, 0x0cU}, {0xc980U, 0x2cU}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return std::nullopt;
    auto next = prior;
    next.next_instruction = 0xc989; next.next_target = 0x4d36; next.ax = 0x23;
    return MillenniumDosFileErrorReinitStep{next, cs, cs};
}

// A service completion is supplied by the caller only after publishing its
// effects. The first three transitions reuse the ordinary init decoder.
[[nodiscard]] inline std::optional<MillenniumDosFileErrorReinitStep>
resume_millennium_dos_file_error_reinit(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosFileErrorReinitStep& prior,
    std::uint16_t call, std::uint16_t target, std::uint16_t returned_to) {
    const auto& p = prior.checkpoint;
    if (!p.generation || !p.eon_owned || p.original_execution_observed || !p.map_navigation
        || !millennium_dos_file_error_reinit_caller(p.cx) || !p.game_segment
        || prior.ds != p.game_segment || prior.es != p.game_segment
        || p.next_instruction != call || p.next_target != target) return std::nullopt;
    const auto init = resume_millennium_dos_file_panel_init(game, memory, p.game_segment, call, target, returned_to);
    auto next = p;
    if (init.accepted && ((call == 0xc989 && p.ax == 0x23) || (call == 0xc98f && p.ax == 0x27)
            || (call == 0xc995 && p.ax == 0x12e))) {
        next.next_instruction = init.instruction; next.next_target = init.target; next.ax = init.ax;
        return MillenniumDosFileErrorReinitStep{next, prior.ds, prior.es};
    }
    if (call != 0xc9a4 || target != 0x0666 || returned_to != 0xc9a7
        || (p.ax != 0x184 && p.ax != 0x185) || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (unsigned at = 0xc980; at < 0xc9ac; ++at)
        if (memory.read_dos_owned_byte(p.game_segment, static_cast<std::uint16_t>(at))
            != game[at - 0x100U]) return std::nullopt;
    next.next_instruction = 0xc9a9; next.next_target = 0x06cf; next.ax = 7;
    return MillenniumDosFileErrorReinitStep{next, prior.ds, prior.es};
}

// The error jump retains the save/load callback CX. Validate the reentry
// state without changing it into the initial callback's CX.
[[nodiscard]] inline MillenniumDosFilePanelDraw draw_millennium_dos_file_error_reinit_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosFileErrorReinitStep& step,
    std::span<const std::uint8_t> video, std::uint16_t video_segment) {
    const auto& p = step.checkpoint;
    const bool owned = millennium_dos_file_error_reinit_caller(p.cx) && p.game_segment
        && step.ds == p.game_segment && step.es == p.game_segment;
    return detail::draw_millennium_dos_file_panel_init_rectangle_owned(
        game, memory, vga, p, video, video_segment, owned);
}

} // namespace eon

#pragma once
#include "engine/deuteros_atari_post_wait_dispatch.hpp"
#include "engine/deuteros_atari_state0_initial_sprites.hpp"
#include "engine/deuteros_atari_state0_initial_payload.hpp"
#include "engine/deuteros_atari_state0_initial_palette.hpp"

namespace eon {
struct AtariPostWaitRightTransition {
    std::uint32_t saved_vbl_clock;
    std::uint32_t vbl_slot_4;
    bool waiting_for_right_release;
    DeuterosAtariState0InitialPayload payload;
};

// $139c8 through $13a80 for selection 0→1. The source's $151a2
// is zero here, so no fade occurs. The caller owns the VBL clock
// change and the installed queue slot. No host interrupts are changed.
inline std::optional<AtariPostWaitRightTransition> project_atari_post_wait_right(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> disk,
    const DeuterosAtariState0InitialPayload& previous,
    const AtariPostWaitDispatch& dispatch, std::uint32_t clock_before,
    std::uint32_t clock_after, std::uint32_t& vbl_slot_4,
    std::span<std::uint8_t> workspace, bool right_held) {
    const auto setup = project_deuteros_atari_state0_palette(previous);
    if (!setup || previous.logical_offset != 0x16800
        || !previous.generation || dispatch.address != 0x139c8
        || !(dispatch.latch & 1U)
        || clock_before == clock_after || vbl_slot_4 != 0x14a8e
        || workspace.size() != 0x358) return std::nullopt;
    // The source sound pointer at $151a2 is header longword $26,
    // relocated only when nonzero.
    const auto bytes = std::span(previous.payload_read);
    if (bytes.size() < 42 || bytes[38] || bytes[39] || bytes[40] || bytes[41])
        return std::nullopt;
    std::array<std::uint8_t, 0x358> next{};
    std::copy(workspace.begin(), workspace.end(), next.begin());
    const auto sprites = advance_deuteros_atari_state0_initial_sprites(game,
        {previous.generation, 1, 0x3de00, true, 0x138ea}, next);
    if (!sprites) return std::nullopt;
    auto payload = read_deuteros_atari_state0_initial_payload(game, disk,
        {previous.generation, 1, 0x3de00, true, 0x138ea});
    if (!payload) return std::nullopt;
    std::copy(next.begin(), next.end(), workspace.begin());
    vbl_slot_4 = 0;
    return AtariPostWaitRightTransition{clock_before, 0, right_held, std::move(*payload)};
}
}

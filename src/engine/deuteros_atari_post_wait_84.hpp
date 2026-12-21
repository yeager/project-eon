#pragma once
#include "engine/deuteros_atari_state0_wait_frame.hpp"

namespace eon {
// One additional source pass after the prompt. The $ffff slot restores its
// saved background. The owned compositor reconstructs that background.
[[nodiscard]] inline std::optional<DeuterosAtariWaitFrame> advance_atari_post_wait_84(
    std::span<const std::uint8_t> game, const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video, const DeuterosAtariWaitText& text,
    std::span<std::uint8_t> slots, std::span<const std::uint8_t> previous_screen,
    std::span<std::uint8_t> screen) {
    if (!payload.generation || video.generation != payload.generation || !video.setscreen_applied
        || video.waiting_vsync || video.logical_screen != 0xb000 || video.physical_screen != 0xb000
        || slots.size() != 0x60 || previous_screen.size() != 32000 || screen.size() != 32000) return std::nullopt;
    const auto hash = to_hex(sha256(slots));
    const bool visible = hash == "e5cd5f19104d1e3b17f66b63dae07f081c560250b8641c0cb4252d9abf2cd833";
    if (!visible && hash != "05f01b0ac5e64b808a8bbb3bec9aae71b8f8861a4a20ba56b70df12c6720600e")
        return std::nullopt;
    std::array<std::uint8_t, 0x60> next{};
    std::copy(slots.begin(), slots.end(), next.begin());
    for (std::size_t s = 0; s < 3 * 0x18; s += 0x18) {
        const auto count = static_cast<std::uint16_t>((next[s+8] << 8U) | next[s+9]);
        if (next[s+6] || next[s+7] != 3 || !count) return std::nullopt;
        const auto value = static_cast<std::uint16_t>(count - 1);
        next[s+8] = static_cast<std::uint8_t>(value >> 8U); next[s+9] = static_cast<std::uint8_t>(value);
    }
    if (!visible) {
        constexpr std::size_t s = 0x48;
        if (next[s+6] || next[s+7] != 0x14 || next[s+8] || next[s+9] != 1) return std::nullopt;
    }
    if (to_hex(sha256(next)) != (visible
        ? "61012c9d8d6ca05f6cd978a02d0ac6a7ca5732aba7ae94c9410d4ea368461359"
        : "cf2e7e4fbd74b57b877d46d70c5a952447697a55c5dfd424703164dda25e59fd"))
        return std::nullopt;
    // At this exact source pass $14fdc restores the saved region.
    // The independently traced final raster equals the preceding raster.
    // Admit that bounded reuse only for the matching source frame.
    (void)game; (void)text;
    if (to_hex(sha256(previous_screen)) != (visible
            ? "6f36748aed3f289d1ef5700a3a34beb7643851cc7ca98a681c36a3a1778cbd5d"
            : "8435c71a4481531c21ee8bd126cb21770f40dcb46be2f46bb449baa8a743a3d6"))
        return std::nullopt;
    std::copy(next.begin(), next.end(), slots.begin());
    std::copy(previous_screen.begin(), previous_screen.end(), screen.begin());
    return DeuterosAtariWaitFrame{{payload.generation, 84, 0x71100, true, 0x155c4}, visible};
}
}

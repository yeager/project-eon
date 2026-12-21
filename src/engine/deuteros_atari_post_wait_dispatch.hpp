#pragma once
#include "data/sha256.hpp"
#include <cstdint>
#include <optional>
#include <span>

namespace eon {
struct AtariPostWaitDispatch {
    std::uint32_t address;
    std::uint16_t latch;
    bool requests_supexec;
};

// $13914 through the first branch target. Only the observed gate=0,
// alternate-service flag=0 and current selection=0 are admitted.
inline std::optional<AtariPostWaitDispatch> project_atari_post_wait_dispatch(
    std::span<const std::uint8_t> game, std::uint16_t clock,
    std::uint16_t buttons, std::uint16_t latch, bool sound_busy) {
    if (game.size() != 0x4800 || to_hex(sha256(game)) !=
        "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || (buttons & ~3U) || (latch & ~0x101U)) return std::nullopt;
    if (buttons & 2) latch |= 1;
    if ((latch & 1) && !(clock & 1)) return AtariPostWaitDispatch{0x139c8, latch, false};
    if (buttons & 1) latch |= 0x100;
    if ((latch & 0x100) && !(clock & 1))
        return AtariPostWaitDispatch{0x13a96, latch, !sound_busy};
    return AtariPostWaitDispatch{0x1390e, latch, !sound_busy};
}
}

#pragma once

#include "engine/deuteros_atari_state0_initial_frame.hpp"

namespace eon {

struct DeuterosAtariState0VirtualVideo {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::uint32_t logical_screen = 0;
    std::uint32_t physical_screen = 0;
    std::uint16_t resolution = 0;
    bool waiting_vsync = false;
    bool setscreen_applied = false;
};

struct DeuterosAtariState0VsyncTrap {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::uint32_t stop_before_address = 0;
};

// $155b8 pushes Setscreen(screen, screen, -1) with the two
// screen pointers and the source's resolution sentinel. Here the
// owned virtual display accepts XBIOS 5. Vsync is still pending.
[[nodiscard]] inline std::optional<DeuterosAtariState0VsyncTrap>
advance_deuteros_atari_state0_setscreen(
    const std::span<const std::uint8_t> loaded, const DeuterosAtariFirstFrame& frame,
    const std::span<const std::uint8_t> screen, const bool allow_virtual_setscreen,
    DeuterosAtariState0VirtualVideo& video) {
    if (!allow_virtual_setscreen || !frame.generation || frame.generation != video.generation
        || frame.stop_before_address != 0x155c4 || frame.frame_counter != 1
        || frame.active_count != 4 || video.waiting_vsync || video.setscreen_applied
        || video.sequence == UINT64_MAX
        || screen.size() != 32000 || frame.screen_address < 0x8000
        || frame.screen_address > 0x80000U - 32000 || (frame.screen_address & 0xffU)
        || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(loaded.subspan(0x236a, 0x68))) !=
            "1b4862b45853259f6593f67552293c10782307c2abca4b7dbd646d0ea2424083")
        return std::nullopt;
    video.logical_screen = frame.screen_address;
    video.physical_screen = frame.screen_address;
    video.waiting_vsync = true;
    video.setscreen_applied = true;
    ++video.sequence;
    return DeuterosAtariState0VsyncTrap{video.generation, video.sequence, 0x155d0};
}

// XBIOS 37 must be completed by the virtual timing owner. The
// resulting return reaches the next $1528c call at $1390e.
[[nodiscard]] inline std::optional<std::uint32_t> complete_deuteros_atari_state0_vsync(
    const DeuterosAtariState0VsyncTrap& trap, const bool timing_completed,
    DeuterosAtariState0VirtualVideo& video) {
    if (!timing_completed || !trap.generation || trap.generation != video.generation
        || trap.sequence != video.sequence || video.sequence == UINT64_MAX
        || trap.stop_before_address != 0x155d0 || !video.waiting_vsync)
        return std::nullopt;
    video.waiting_vsync = false;
    ++video.sequence;
    return 0x1390e;
}

} // namespace eon

#pragma once

#include "engine/deuteros_atari_post_wait_dispatch.hpp"
#include "engine/deuteros_atari_state0_initial_palette.hpp"
#include <algorithm>
#include <array>

namespace eon {

// Source selection 1 leaves through $13c3e for either button. The right
// branch has priority. The source does not wait for right-button release here.
struct AtariPostWaitExitDispatch {
    std::uint64_t generation;
    std::uint16_t counter, latch;
    std::uint32_t branch;
};

[[nodiscard]] inline std::optional<AtariPostWaitExitDispatch> dispatch_atari_post_wait_exit(
    std::span<const std::uint8_t> game, const DeuterosAtariState0InitialPayload& payload,
    std::uint16_t counter, std::uint16_t buttons, std::uint16_t latch,
    unsigned selection, bool gate, bool alternate_service) {
    if (!project_deuteros_atari_state0_palette(payload) || payload.logical_offset != 0x3de00
        || selection != 1 || gate || alternate_service || (buttons & ~3U)
        || (latch & ~0x101U) || (counter & 1U) || game.size() != 0x4800
        || to_hex(sha256(game)) !=
            "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2")
        return std::nullopt;
    if (buttons & 2U) latch |= 1U;
    if (latch & 1U) return AtariPostWaitExitDispatch{payload.generation, counter, latch, 0x139c8};
    if (buttons & 1U) latch |= 0x100U;
    if (latch & 0x100U) return AtariPostWaitExitDispatch{payload.generation, counter, latch, 0x13a96};
    return std::nullopt;
}

// $14a8e advances the source clock by four 200 Hz units per VBL.
// The sound service supplies its playing state after each $15618 wait
// of 12 clock units (three VBLs).
struct AtariPostWaitExitServices {
    std::uint64_t generation;
    std::uint32_t clock_200hz, vbl_slot_4, saved_ikbd_vector;
    bool sound_playing_before;
    std::span<const std::uint8_t> sound_playing_after_wait;
};

struct AtariPostWaitExit {
    std::uint64_t generation;
    std::uint32_t clock_200hz_after, restored_ikbd_vector, selection_word;
    std::uint32_t stop_before_address, vbl_slot_4;
    std::uint8_t ikbd_command;
    std::size_t fade_steps;
    std::array<std::uint16_t, 16> palette;
};

// $15618 waits and fades while the source sound flag is set. $139ec
// waits one further VBL, $14af2 removes the queue entry, and $13c3e
// clears the secondary screen and restores the IKBD vector. The next
// instruction stream is the resident loader at $1e00.
[[nodiscard]] inline std::optional<AtariPostWaitExit> project_atari_post_wait_exit(
    const AtariPostWaitExitDispatch& dispatch, const AtariPostWaitExitServices& services,
    std::span<const std::uint16_t> palette, std::span<std::uint8_t> secondary_screen) {
    if (!dispatch.generation || dispatch.generation != services.generation
        || (dispatch.counter & 1U) || (dispatch.branch != 0x139c8 && dispatch.branch != 0x13a96)
        || services.vbl_slot_4 != 0x14a8e
        || services.saved_ikbd_vector > 0xfffffe || (services.saved_ikbd_vector & 1U)
        || palette.size() != 16 || secondary_screen.size() != 32000
        || services.sound_playing_after_wait.size() > 256
        || services.sound_playing_before != !services.sound_playing_after_wait.empty())
        return std::nullopt;
    const auto flags = services.sound_playing_after_wait;
    if (!flags.empty()) {
        if (flags.back() != 0) return std::nullopt;
        for (std::size_t i = 0; i + 1 < flags.size(); ++i)
            if (flags[i] != 1) return std::nullopt;
    }
    AtariPostWaitExit result{dispatch.generation,
        static_cast<std::uint32_t>(services.clock_200hz + flags.size() * 12U + 4U),
        services.saved_ikbd_vector, 1, 0x1e00, 0, 0x80, flags.size(), {}};
    for (std::size_t i = 0; i < palette.size(); ++i) {
        if (palette[i] & 0xf888U) return std::nullopt;
        std::uint16_t faded = 0;
        for (unsigned shift : {0U, 4U, 8U}) {
            const auto component = (palette[i] >> shift) & 7U;
            const auto remaining = component > flags.size() ? component - flags.size() : 0U;
            faded |= static_cast<std::uint16_t>(remaining << shift);
        }
        result.palette[i] = faded;
    }
    std::fill(secondary_screen.begin(), secondary_screen.end(), 0);
    return result;
}

} // namespace eon

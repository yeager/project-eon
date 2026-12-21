#pragma once

#include "engine/deuteros_atari_state0_script.hpp"
#include "engine/deuteros_atari_state0_general_renderer.hpp"
#include "engine/deuteros_atari_state0_wait_text.hpp"
#include "engine/deuteros_atari_state0_setscreen.hpp"

namespace eon {

// $1529a/$153a6, bounded to the observed transition at passes 82 and 83.
// The source slot hash, payload and gate admit only these two paths.
[[nodiscard]] inline std::optional<bool> project_deuteros_atari_wait_slots(
    const DeuterosAtariState0InitialPayload& payload, unsigned pass,
    std::uint16_t latch, std::uint16_t clock, std::uint8_t& gate,
    std::span<std::uint8_t> slots) {
    if (slots.size() != 0x60 || (latch & ~0x101U) || gate != 1 || (pass != 82 && pass != 83)
        || payload.payload_read.size() != 0x1fc00
        || to_hex(sha256(payload.payload_read)) != "9b3f0f7df943d89b909cf65216fa12a7753d7db0f88b8eb4634d27fcd5fcdbc9")
        return std::nullopt;
    const auto hash = to_hex(sha256(slots));
    constexpr std::string_view before82 = "ed7d2cae9bb9144679e1d2115e18a63b33ce7a02e549585e5d536ea9527ae5d4";
    constexpr std::string_view waiting = "607fa3550620a4d89aa3d15e589b728cb0deb58fa2d41fc729e566820ef6e839";
    constexpr std::string_view showing = "1c1198bca8b8c5e0f88bea7895ad8aa91f13eea1559606db87ef9a808b8bcd6f";
    if ((pass == 82 && hash != before82) || (pass == 83 && hash != waiting && hash != showing))
        return std::nullopt;
    const bool visible = pass == 82 ? latch != 0 : hash == showing;
    if (pass == 83 && visible && clock > 0x44 && clock <= 0x50) return std::nullopt;
    std::array<std::uint8_t, 0x60> next{};
    std::copy(slots.begin(), slots.end(), next.begin());
    const auto word = [&](std::size_t p) -> std::uint16_t {
        return static_cast<std::uint16_t>((payload.payload_read[p] << 8U) | payload.payload_read[p + 1]);
    };
    const auto put = [&](std::size_t p, std::uint16_t v) {
        next[p] = static_cast<std::uint8_t>(v >> 8U); next[p + 1] = static_cast<std::uint8_t>(v);
    };
    const auto ptr = [&](std::size_t p, std::uint32_t v) {
        put(p, static_cast<std::uint16_t>(v >> 16U)); put(p + 2, static_cast<std::uint16_t>(v));
    };
    // Slot 3 is handled below. Its pointer is temporarily disabled while
    // the existing bounded interpreter processes slots 0 through 2.
    std::array<std::uint8_t, 8> last{};
    std::copy_n(next.begin() + 0x48 + 0x10, 8, last.begin());
    ptr(0x48 + 0x10, 0);
    if (pass == 83) {
        if (word(0x54a) != 1 || word(0x54e) != 0x12 || word(0x550) != 3) return std::nullopt;
        // $153a6 changes the sprite key, clears the gate and then waits.
        put(0, word(0x54c));
        ptr(0x10, 0x273a2 + 0x550);
    }
    const auto effects = advance_deuteros_atari_state0_scripts(payload, next);
    if (!effects || effects->count) return std::nullopt;
    std::copy(last.begin(), last.end(), next.begin() + 0x48 + 0x10);
    if (pass == 82) {
        constexpr std::size_t slot = 0x48, start = 0xa8c;
        if (word(start) != 0x14 || word(start + 4) != 0x0f || word(start + 10) != 5)
            return std::nullopt;
        put(slot + 6, 0x14); put(slot + 8, word(start + 2));
        ptr(slot + 0x10, 0x273a2 + start + 4);
        if (visible) {
            const auto target = (static_cast<std::uint32_t>(word(start + 6)) << 16U) | word(start + 8);
            if (target != 0xb3e) return std::nullopt;
            ptr(slot + 0x0c, 0x273a2 + target); put(slot, 0xfe);
            put(slot + 6, 5); put(slot + 8, word(start + 12)); put(slot + 0x0a, word(start + 14));
            ptr(slot + 0x10, 0x273a2 + start + 16);
            if (clock > word(start + 14) && clock <= word(start + 14) + 12U) return std::nullopt;
        }
    }
    const auto expected = pass == 82 ? (visible ? showing : waiting)
        : (visible ? std::string_view{} : std::string_view("197601ce6b3be2ab67eb039e6da5285edcfc3638c28e6ed35260b75bd5dbf316"));
    if (!expected.empty() && to_hex(sha256(next)) != expected) return std::nullopt;
    std::copy(next.begin(), next.end(), slots.begin());
    if (pass == 83) gate = 0;
    return visible;
}

struct DeuterosAtariWaitFrame {
    DeuterosAtariState0Tick tick;
    bool text_visible = false;
};

// Render the admitted $fe text slot after the preceding sprite slots. The
// $14f8a one-shot sprite marks its slot after drawing. No pass after 83 is
// admitted until its background restoration and timing services are owned.
[[nodiscard]] inline std::optional<DeuterosAtariWaitFrame>
advance_deuteros_atari_state0_wait_frame(
    const std::span<const std::uint8_t> game, const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video, unsigned pass, std::uint16_t latch,
    std::uint16_t clock, const DeuterosAtariWaitText& english_text,
    const std::span<std::uint8_t> slots, const std::span<std::uint8_t> scratch,
    DeuterosAtariSpriteCache& cache, std::uint8_t& gate, const std::span<std::uint8_t> screen) {
    if (!payload.generation || video.generation != payload.generation || !video.setscreen_applied
        || video.waiting_vsync || (pass != 82 && pass != 83) || slots.size() != 0x60
        || scratch.size() != 32000 || screen.size() != 32000
        || video.logical_screen != ((pass & 1U) ? 0x71100U : 0xb000U)
        || video.physical_screen != video.logical_screen) return std::nullopt;
    std::array<std::uint8_t, 0x60> next_slots{};
    std::array<std::uint8_t, 32000> next_scratch{}, raster{};
    std::copy(slots.begin(), slots.end(), next_slots.begin());
    std::copy(scratch.begin(), scratch.end(), next_scratch.begin());
    auto next_gate = gate;
    auto next_cache = cache;
    const auto visible = project_deuteros_atari_wait_slots(payload, pass, latch, clock, next_gate, next_slots);
    if (!visible) return std::nullopt;
    auto draw_slots = next_slots;
    if (*visible) {
        if (draw_slots[0x48] != 0 || draw_slots[0x49] != 0xfe) return std::nullopt;
        draw_slots[0x49] = 0xff;
    }
    if (!render_deuteros_atari_state0_general(payload, draw_slots, next_scratch, next_cache, raster)
        || (*visible && !draw_deuteros_atari_wait_original(game, english_text, raster))) return std::nullopt;
    if (pass == 83) {
        if (next_slots[0] != 0xc0 || next_slots[1] != 0x1a) return std::nullopt;
        next_slots[0] = next_slots[1] = 0xff;
    }
    std::copy(next_slots.begin(), next_slots.end(), slots.begin());
    std::copy(next_scratch.begin(), next_scratch.end(), scratch.begin());
    std::copy(raster.begin(), raster.end(), screen.begin());
    cache = next_cache; gate = next_gate;
    return DeuterosAtariWaitFrame{{payload.generation, static_cast<std::uint16_t>(pass),
        (pass & 1U) ? 0xb000U : 0x71100U, true, 0x155c4}, *visible};
}

[[nodiscard]] inline std::optional<DeuterosAtariState0VsyncTrap>
advance_deuteros_atari_state0_wait_setscreen(const DeuterosAtariState0Tick& tick,
    DeuterosAtariState0VirtualVideo& video) {
    if (!tick.generation || tick.generation != video.generation || tick.frame_counter < 82
        || tick.frame_counter > 83 || tick.stop_before_address != 0x155c4
        || tick.screen_address != ((tick.frame_counter & 1U) ? 0xb000U : 0x71100U)
        || !video.setscreen_applied || video.waiting_vsync || video.sequence == UINT64_MAX) return std::nullopt;
    video.logical_screen = video.physical_screen = tick.screen_address;
    video.waiting_vsync = true;
    ++video.sequence;
    return DeuterosAtariState0VsyncTrap{video.generation, video.sequence, 0x155d0};
}

} // namespace eon

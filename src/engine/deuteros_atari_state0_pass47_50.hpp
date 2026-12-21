#pragma once

#include "engine/deuteros_atari_state0_descriptors.hpp"
#include "engine/deuteros_atari_state0_renderer.hpp"
#include "engine/deuteros_atari_state0_setscreen.hpp"

namespace eon {

// The next four passes select sprites 4–7. Pass 50 also invokes
// $1744a with descriptor 18 and its auxiliary $174ee operation.
[[nodiscard]] inline std::optional<DeuterosAtariState0Tick>
advance_deuteros_atari_state0_pass47_50(
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video, unsigned pass,
    bool allow_descriptors, const std::span<std::uint8_t> slots,
    const std::span<std::uint8_t> workspace,
    const std::span<const std::uint8_t> previous_screen,
    const std::span<std::uint8_t> screen,
    const std::span<std::uint8_t> scratch, DeuterosAtariSpriteCache& cache) {
    constexpr const char* previous_hash[] = {
        "34acebd6fd0a4744db5b816e2451a1de3e7d26f9f5597187ec506274c360fa5c",
        "2ff04603869fbb62bc809ccd4cabfc3e1836e28ca73bba2b5daba76ff8050885",
        "acfa873f19f93cb8f5effc495db10abc454396017729560cacdddf757b8d99c8",
        "5075e24bd9c27b00442b153ffe298d3a00922a0cbc053b599c2a7205bedbc905"
    };
    constexpr const char* slot_hash[] = {
        "31a590cd42821436af4f6fa589c108c3d7dfb3907af664b476795a70c3008d02",
        "a95cf45cca313202da6e50dfbb6c6cfdd6a8852e56ec239413240f0d3044fe2b",
        "4e8a0836405a0280f1ab1f69bddedf22707a1422ad7e02c6fb14e5261c419561",
        "f585b544d38100ce148d74a031c065bd1fef1dc5a3dadb57239eb8827681e793"
    };
    constexpr const char* output_hash[] = {
        "2ff04603869fbb62bc809ccd4cabfc3e1836e28ca73bba2b5daba76ff8050885",
        "acfa873f19f93cb8f5effc495db10abc454396017729560cacdddf757b8d99c8",
        "5075e24bd9c27b00442b153ffe298d3a00922a0cbc053b599c2a7205bedbc905",
        "bdcf6106f0cebaa5ea7acb1349d463bc1f8c6fcebc0617f21b30ebec9212c408"
    };
    if (pass < 47 || pass > 50 || !payload.generation || video.generation != payload.generation
        || !video.setscreen_applied || video.waiting_vsync
        || video.logical_screen != ((pass & 1U) ? 0x71100U : 0xb000U)
        || video.physical_screen != video.logical_screen
        || slots.size() != 0x60 || workspace.size() != 0x466 || previous_screen.size() != 32000
        || screen.size() != 32000 || scratch.size() != 0x3020
        || to_hex(sha256(slots)) != slot_hash[pass - 47]
        || to_hex(sha256(previous_screen)) != previous_hash[pass - 47]
        || to_hex(sha256(workspace)) != "182c8eb912f8c0820807e555a92a77e4c67400bc242c5436fff2ff27f2079866")
        return std::nullopt;
    std::array<std::uint8_t, 0x60> next_slots{};
    std::array<std::uint8_t, 0x466> next_workspace{};
    std::array<std::uint8_t, 0x3020> next_scratch{};
    std::array<std::uint8_t, 32000> raster{};
    std::copy(slots.begin(), slots.end(), next_slots.begin());
    std::copy(workspace.begin(), workspace.end(), next_workspace.begin());
    std::copy(scratch.begin(), scratch.end(), next_scratch.begin());
    auto next_cache = cache;
    const auto effects = advance_deuteros_atari_state0_scripts(payload, next_slots);
    if (!effects) return std::nullopt;
    if (pass == 50) {
        if (!allow_descriptors || effects->count != 1
            || effects->entries[0].kind != AtariState0ScriptEffectKind::sprite_descriptors
            || effects->entries[0].first != 18 || effects->entries[0].second != 3
            || !project_deuteros_atari_state0_descriptors(payload, 18, next_workspace))
            return std::nullopt;
    } else if (effects->count) return std::nullopt;
    if (!render_deuteros_atari_state0(payload, next_slots, next_scratch, next_cache, raster)
        || to_hex(sha256(raster)) != output_hash[pass - 47]) return std::nullopt;
    std::copy(next_slots.begin(), next_slots.end(), slots.begin());
    std::copy(next_workspace.begin(), next_workspace.end(), workspace.begin());
    std::copy(next_scratch.begin(), next_scratch.end(), scratch.begin());
    std::copy(raster.begin(), raster.end(), screen.begin());
    cache = next_cache;
    return DeuterosAtariState0Tick{payload.generation, static_cast<std::uint16_t>(pass),
        (pass & 1U) ? 0xb000U : 0x71100U, true, 0x155c4};
}

[[nodiscard]] inline std::optional<DeuterosAtariState0VsyncTrap>
advance_deuteros_atari_state0_pass47_50_setscreen(
    const DeuterosAtariState0Tick& tick, bool allow_virtual_setscreen,
    DeuterosAtariState0VirtualVideo& video) {
    if (!allow_virtual_setscreen || !tick.generation || tick.generation != video.generation
        || tick.frame_counter < 47 || tick.frame_counter > 50 || tick.stop_before_address != 0x155c4
        || tick.screen_address != ((tick.frame_counter & 1U) ? 0xb000U : 0x71100U)
        || !video.setscreen_applied || video.waiting_vsync || video.sequence == UINT64_MAX)
        return std::nullopt;
    video.logical_screen = tick.screen_address;
    video.physical_screen = tick.screen_address;
    video.waiting_vsync = true;
    ++video.sequence;
    return DeuterosAtariState0VsyncTrap{video.generation, video.sequence, 0x155d0};
}

} // namespace eon

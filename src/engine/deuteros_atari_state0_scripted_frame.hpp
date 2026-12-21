#pragma once

#include "engine/deuteros_atari_state0_descriptors.hpp"
#include "engine/deuteros_atari_state0_general_renderer.hpp"
#include "engine/deuteros_atari_state0_setscreen.hpp"

namespace eon {

// Project one admitted $1528c pass from owned state. Services run in
// source order against staged copies. Setscreen and Vsync remain separate.
[[nodiscard]] inline std::optional<DeuterosAtariState0Tick>
advance_deuteros_atari_state0_scripted_frame(
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video, unsigned before,
    bool allow_palette, bool allow_descriptors,
    const std::span<std::uint8_t> slots, const std::span<std::uint8_t> workspace,
    const std::span<std::uint8_t> scratch, DeuterosAtariSpriteCache& cache,
    DeuterosAtariVirtualPaletteMemory& palette, std::uint8_t& gate,
    const std::span<std::uint8_t> screen) {
    if (before < 50 || before >= 81 || !payload.generation || video.generation != payload.generation
        || palette.generation != payload.generation || !video.setscreen_applied || video.waiting_vsync
        || video.logical_screen != ((before & 1U) ? 0xb000U : 0x71100U)
        || video.physical_screen != video.logical_screen || slots.size() != 0x60
        || workspace.size() != 0x466 || scratch.size() != 0x3020 || screen.size() != 32000)
        return std::nullopt;
    std::array<std::uint8_t, 0x60> next_slots{};
    std::array<std::uint8_t, 0x466> next_workspace{};
    std::array<std::uint8_t, 0x3020> next_scratch{};
    std::array<std::uint8_t, 32000> raster{};
    std::copy(slots.begin(), slots.end(), next_slots.begin());
    std::copy(workspace.begin(), workspace.end(), next_workspace.begin());
    std::copy(scratch.begin(), scratch.end(), next_scratch.begin());
    auto next_palette = palette;
    auto next_cache = cache;
    auto next_gate = gate;
    const auto effects = advance_deuteros_atari_state0_scripts(payload, next_slots);
    if (!effects) return std::nullopt;
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || setup->palette_address < 0x273a2) return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    for (std::size_t n = 0; n < effects->count; ++n) {
        const auto& effect = effects->entries[n];
        switch (effect.kind) {
        case AtariState0ScriptEffectKind::palette: {
            if (!allow_palette || next_palette.sequence == UINT64_MAX) return std::nullopt;
            const auto offset = static_cast<std::size_t>(setup->palette_address - 0x273a2)
                + static_cast<std::size_t>(effect.first) * 32;
            if (offset > payload.requested_bytes - 32) return std::nullopt;
            for (std::size_t i = 0; i < next_palette.display_palette.size(); ++i) {
                const auto color = static_cast<std::uint16_t>((bytes[offset + 2 * i] << 8U) | bytes[offset + 2 * i + 1]);
                if (color & 0xf888U) return std::nullopt;
                next_palette.display_palette[i] = color;
            }
            ++next_palette.sequence;
            break;
        }
        case AtariState0ScriptEffectKind::sprite_descriptors:
            if (!allow_descriptors || !project_deuteros_atari_state0_descriptors(payload, effect.first, next_workspace))
                return std::nullopt;
            break;
        case AtariState0ScriptEffectKind::set_gate:
            next_gate = 1;
            break;
        }
    }
    if (!render_deuteros_atari_state0_general(payload, next_slots, next_scratch, next_cache, raster))
        return std::nullopt;
    std::copy(next_slots.begin(), next_slots.end(), slots.begin());
    std::copy(next_workspace.begin(), next_workspace.end(), workspace.begin());
    std::copy(next_scratch.begin(), next_scratch.end(), scratch.begin());
    std::copy(raster.begin(), raster.end(), screen.begin());
    palette = next_palette; cache = next_cache; gate = next_gate;
    const auto pass = before + 1;
    return DeuterosAtariState0Tick{payload.generation, static_cast<std::uint16_t>(pass),
        (pass & 1U) ? 0xb000U : 0x71100U, true, 0x155c4};
}

[[nodiscard]] inline std::optional<DeuterosAtariState0VsyncTrap>
advance_deuteros_atari_state0_scripted_setscreen(
    const DeuterosAtariState0Tick& tick, bool allow, DeuterosAtariState0VirtualVideo& video) {
    if (!allow || !tick.generation || tick.generation != video.generation
        || tick.frame_counter < 51 || tick.frame_counter > 81 || tick.stop_before_address != 0x155c4
        || tick.screen_address != ((tick.frame_counter & 1U) ? 0xb000U : 0x71100U)
        || !video.setscreen_applied || video.waiting_vsync || video.sequence == UINT64_MAX) return std::nullopt;
    video.logical_screen = video.physical_screen = tick.screen_address;
    video.waiting_vsync = true;
    ++video.sequence;
    return DeuterosAtariState0VsyncTrap{video.generation, video.sequence, 0x155d0};
}

} // namespace eon

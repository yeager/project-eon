#pragma once

#include "engine/deuteros_atari_display_return_service.hpp"
#include "engine/deuteros_atari_display_service.hpp"
#include "engine/deuteros_atari_intro_presentation.hpp"

namespace eon {

// Explicit Eon virtual ST display state. The caller owns the initial screen,
// palette, resolution and boot stack word. None are historical observations.
struct DeuterosAtariVirtualDisplay {
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t logical_screen = 0, physical_screen = 0;
    std::uint16_t resolution = 0xffff;
    std::array<std::uint16_t, 16> palette{};
    std::vector<std::uint8_t> screen;
    std::optional<DeuterosAtariDisplayReturnEffects> post_return;
    bool eon_policy = false;
};

// Narrow virtual Setscreen(-1,-1,rez), followed by the source-bound
// post-return palette changes and partial raster. No original TOS return is
// claimed. The caller must independently prove the boot path and stack.
[[nodiscard]] inline std::optional<DeuterosAtariIntroPresentation>
advance_deuteros_atari_virtual_display(std::span<const std::uint8_t> bytes,
    const DeuterosAtariRawRangeLoadPlan& plan,
    const DeuterosAtariState1DisplayServiceBoundary& source,
    const DeuterosAtariDisplayStackWord& stack, DeuterosAtariVirtualDisplay& state) {
    const auto intent = admit_deuteros_atari_display_intent(
        source, stack, state.generation, state.sequence);
    if (!intent || intent->resolution != 0 || state.post_return
        || !state.logical_screen || state.logical_screen != state.physical_screen
        || (state.logical_screen & 255U) || state.logical_screen > 0x1000000U - 32000U
        || state.screen.size() != 32000) return std::nullopt;
    for (const auto colour : state.palette)
        if (colour & 0xf888U) return std::nullopt;
    const auto effects = deuteros_atari_display_return_effects(bytes, plan,
        {state.generation, stack.sequence, state.palette[0], state.palette[15],
            state.physical_screen, true}, state.generation, state.sequence);
    if (!effects) return std::nullopt;
    auto palette = state.palette;
    palette[0] = 0x0777;
    palette[15] = 0;
    const auto raster = raster_deuteros_atari_intro(bytes, plan, state.screen);
    if (!raster) return std::nullopt;
    auto decoded = decode_atari_st_colour_frame(AtariStColourMode::low, raster->screen, palette);
    if (!decoded) return std::nullopt;
    DeuterosAtariIntroPresentation frame{std::move(*decoded), raster->next_relative_offset,
        raster->records, true};
    state.sequence = stack.sequence;
    state.resolution = intent->resolution;
    state.palette = palette;
    state.screen = raster->screen;
    state.post_return = effects;
    state.eon_policy = true;
    return frame;
}

} // namespace eon

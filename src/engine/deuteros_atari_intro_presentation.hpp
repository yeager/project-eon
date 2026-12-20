#pragma once

#include "engine/deuteros_atari_intro_raster.hpp"
#include "platform/atari_st_frame.hpp"

#include <array>
#include <utility>

namespace eon {

// A caller must establish these values independently of the disk bytes.
// In particular Setscreen(-1,-1,mode) does not identify a screen address.
struct DeuterosAtariIntroDisplayState {
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t logical_screen = 0, physical_screen = 0;
    std::uint16_t resolution = 0xffff;
    bool setscreen_returned = false;
    std::array<std::uint16_t, 16> palette{};
};

struct DeuterosAtariIntroPresentation {
    AtariStRgbaFrame frame;
    std::size_t next_relative_offset = 0;
    std::size_t records = 0;
    bool partial = true;
};

// The raster writes four interleaved planes. Only low resolution with a
// proven shared logical/physical screen can be presented by this adapter.
// All inputs are caller-owned snapshots. No OS result or screen is inferred.
[[nodiscard]] inline std::optional<DeuterosAtariIntroPresentation>
present_deuteros_atari_intro(std::span<const std::uint8_t> state1_bytes,
    const DeuterosAtariRawRangeLoadPlan& state1,
    const DeuterosAtariIntroDisplayState& display,
    std::span<const std::uint8_t> owned_screen,
    std::uint64_t generation, std::uint64_t previous_sequence) {
    if (!generation || display.generation != generation
        || display.sequence <= previous_sequence || !display.setscreen_returned
        || display.resolution != 0 || !display.logical_screen
        || display.logical_screen != display.physical_screen
        || (display.logical_screen & 255U) != 0
        || display.logical_screen > 0x1000000U - 32000U
        || owned_screen.size() != 32000) return std::nullopt;
    for (const auto colour : display.palette)
        if (colour & 0xf888U) return std::nullopt;
    const auto raster = raster_deuteros_atari_intro(state1_bytes, state1, owned_screen);
    if (!raster) return std::nullopt;
    auto frame = decode_atari_st_colour_frame(AtariStColourMode::low, raster->screen, display.palette);
    if (!frame) return std::nullopt;
    return DeuterosAtariIntroPresentation{std::move(*frame), raster->next_relative_offset,
        raster->records, true};
}

} // namespace eon

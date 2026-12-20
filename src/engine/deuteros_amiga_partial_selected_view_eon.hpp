#pragma once

#include "engine/deuteros_amiga_selected_view_frame_eon.hpp"

namespace eon {

// An Eon presentation of the known portion of the selected View. An index
// of 0xff denotes an unknown pixel. Unknown pixels have zero RGBA, including
// alpha, and must never be treated as an original color.
struct DeuterosAmigaPartialSelectedViewEon {
    bool accepted = false;
    std::string error;
    DeuterosAmigaLoadViewLinksEonResult links;
    std::uint64_t generation = 0, wait_sequence = 0, palette_sequence = 0;
    std::uint16_t frame_counter = 0;
    std::size_t runtime_memory_revision = 0;
    std::array<std::uint16_t, 16> palette_rgb4{};
    std::vector<std::uint8_t> color_indices, rgba;
    std::size_t known_pixels = 0;
    bool original_execution_observed = false;
};

// Convert only admitted partial frames. The ordinary full-frame recolorer
// rejects 0xff; this path preserves that sentinel and transparent pixels.
[[nodiscard]] inline std::optional<DeuterosAmigaMainStageFrameSnapshot>
make_deuteros_amiga_partial_view_snapshot_eon(
    const DeuterosAmigaPartialSelectedViewEon& partial, std::uint64_t generation) {
    if (!partial.accepted || partial.original_execution_observed || !generation
        || !partial.links.accepted || !partial.wait_sequence || !partial.palette_sequence
        || partial.color_indices.size() != 320U * 200U
        || partial.rgba.size() != 320U * 200U * 4U) return std::nullopt;
    for (const auto rgb : partial.palette_rgb4) if (rgb & 0xf000U) return std::nullopt;
    std::size_t known = 0;
    for (std::size_t i = 0; i < partial.color_indices.size(); ++i) {
        const auto index = partial.color_indices[i];
        if (index == 0xff) {
            if (partial.rgba[4U*i] || partial.rgba[4U*i+1] || partial.rgba[4U*i+2]
                || partial.rgba[4U*i+3]) return std::nullopt;
            continue;
        }
        if (index >= 16) return std::nullopt;
        const auto rgb = partial.palette_rgb4[index];
        if (partial.rgba[4U*i] != ((rgb >> 8U) & 15U) * 17U
            || partial.rgba[4U*i+1] != ((rgb >> 4U) & 15U) * 17U
            || partial.rgba[4U*i+2] != (rgb & 15U) * 17U
            || partial.rgba[4U*i+3] != 255) return std::nullopt;
        ++known;
    }
    // A validated View can have no owned pixels yet. Publishing its
    // transparent surface prevents a stale prior View from being displayed.
    if (known != partial.known_pixels) return std::nullopt;
    DeuterosAmigaMainStageFrameSnapshot frame;
    frame.generation = generation;
    frame.plane_base = partial.links.planes[0];
    frame.selected_view = partial.links.view;
    frame.frame_counter = partial.frame_counter;
    frame.runtime_memory_revision = partial.runtime_memory_revision;
    frame.palette_rgb4 = partial.palette_rgb4;
    frame.color_indices = partial.color_indices;
    frame.rgba = partial.rgba;
    frame.color_indices_sha256 = to_hex(sha256(frame.color_indices));
    frame.rgba_sha256 = to_hex(sha256(frame.rgba));
    // Unknown planar bytes cannot be hashed as though they were original.
    return frame;
}

[[nodiscard]] inline std::optional<DeuterosAmigaMainStageFrameSnapshot>
recolor_deuteros_amiga_partial_view_snapshot_eon(
    const DeuterosAmigaMainStageFrameSnapshot& frame,
    const std::array<std::uint16_t, 16>& palette, std::uint64_t generation) {
    if (!generation || frame.width != 320 || frame.height != 200
        || frame.color_indices.size() != 320U * 200U || frame.rgba.size() != 320U * 200U * 4U
        || to_hex(sha256(frame.color_indices)) != frame.color_indices_sha256
        || to_hex(sha256(frame.rgba)) != frame.rgba_sha256) return std::nullopt;
    for (const auto rgb : palette) if (rgb & 0xf000U) return std::nullopt;
    auto result = frame;
    result.generation = generation;
    result.palette_rgb4 = palette;
    for (std::size_t i = 0; i < result.color_indices.size(); ++i) {
        const auto index = result.color_indices[i];
        if (index == 0xff) {
            for (std::size_t c = 0; c < 4; ++c)
                if (frame.rgba[4U*i+c]) return std::nullopt;
            continue;
        }
        if (index >= 16 || frame.rgba[4U*i+3] != 255) return std::nullopt;
        const auto rgb = palette[index];
        result.rgba[4U*i] = static_cast<std::uint8_t>(((rgb >> 8U) & 15U) * 17U);
        result.rgba[4U*i+1] = static_cast<std::uint8_t>(((rgb >> 4U) & 15U) * 17U);
        result.rgba[4U*i+2] = static_cast<std::uint8_t>((rgb & 15U) * 17U);
    }
    result.rgba_sha256 = to_hex(sha256(result.rgba));
    return result;
}

// The display graph and accepted palette are independent of the drawing
// buffer. A pixel is known only if its byte is owned in all four planes.
[[nodiscard]] inline DeuterosAmigaPartialSelectedViewEon
prepare_deuteros_amiga_partial_selected_view_eon(
    const DeuterosAmigaSchedulerViewPrefixEon& prefix,
    const DeuterosAmigaLoadViewReceipt& receipt,
    const DeuterosAmigaViewportPaletteEon& palette,
    std::uint64_t generation, const NativeRuntimeMemory& memory) {
    DeuterosAmigaPartialSelectedViewEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!prefix.accepted || prefix.original_execution_observed || prefix.generation != generation
        || receipt.generation != generation || receipt.view != prefix.view
        || receipt.library != prefix.library || receipt.call != prefix.call
        || receipt.return_address != prefix.return_address || receipt.vector != prefix.vector)
        return reject("Deuteros partial View receipt differs from scheduler prefix");
    if (!palette.accepted || palette.original_execution_observed || palette.generation != generation
        || palette.library != prefix.library || palette.viewport != prefix.view + 0x12U
        || !palette.sequence || palette.sequence >= receipt.call_sequence)
        return reject("Deuteros partial View has no preceding viewport palette");
    for (const auto color : palette.colors)
        if (color & 0xf000U) return reject("Deuteros partial View palette exceeds RGB4");
    result.links = validate_deuteros_amiga_load_view_links_eon(receipt, generation, prefix.library, memory);
    if (!result.links.accepted) return reject("Deuteros partial View links were not validated");
    const auto counter = memory.read_linear_range(0x21696, 2);
    if (!counter || ((std::uint16_t((*counter)[0]) << 8U) | (*counter)[1]) != prefix.counter)
        return reject("Deuteros partial View counter changed");

    constexpr std::size_t plane_bytes = 8000, pixels = 320 * 200;
    result.color_indices.assign(pixels, 0xff);
    result.rgba.assign(pixels * 4U, 0);
    for (std::size_t byte = 0; byte < plane_bytes; ++byte) {
        std::array<std::uint8_t, 4> planes{};
        bool known = true;
        for (std::size_t plane = 0; plane < planes.size(); ++plane) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt,
                result.links.planes[plane] + byte});
            if (!value) { known = false; break; }
            planes[plane] = *value;
        }
        if (!known) continue;
        for (unsigned bit = 0; bit < 8; ++bit) {
            std::uint8_t index = 0;
            for (unsigned plane = 0; plane < planes.size(); ++plane)
                index = static_cast<std::uint8_t>(index | (((planes[plane] >> (7U - bit)) & 1U) << plane));
            const auto pixel = byte * 8U + bit;
            const auto rgb = palette.colors[index];
            result.color_indices[pixel] = index;
            result.rgba[pixel * 4U] = static_cast<std::uint8_t>(((rgb >> 8U) & 15U) * 17U);
            result.rgba[pixel * 4U + 1U] = static_cast<std::uint8_t>(((rgb >> 4U) & 15U) * 17U);
            result.rgba[pixel * 4U + 2U] = static_cast<std::uint8_t>((rgb & 15U) * 17U);
            result.rgba[pixel * 4U + 3U] = 0xff;
            ++result.known_pixels;
        }
    }
    result.generation = generation;
    result.frame_counter = prefix.counter;
    result.runtime_memory_revision = memory.revision();
    result.wait_sequence = receipt.wait_sequence;
    result.palette_sequence = palette.sequence;
    result.palette_rgb4 = palette.colors;
    result.accepted = true;
    return result;
}

} // namespace eon

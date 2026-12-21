#pragma once

#include "engine/deuteros_amiga_training_control_highlight_eon.hpp"

namespace eon {

// $22584 skips the label redraw for the same identity. Reuse an earlier
// receipt only while its actual pixels and selected source still agree.
[[nodiscard]] inline bool
deuteros_amiga_training_highlight_reusable(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaTrainingControlHighlightEonResult& highlight,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto hit = resolve_deuteros_amiga_training_control(memory, selection.mouse_x, selection.mouse_y);
    struct Source { std::uint32_t address, size; std::string_view hash; };
    static constexpr std::array<Source, 6> sources{{
        {0x1c98b, 14, "839b2bb6851613e5fc431c3eef55dce5e698b57612d6edee6bf18188ce54d9fb"},
        {0x1c99a, 7, "0c0815444ec6dcd8c8e76bf0a94e1f4ed433f9a04d4d93b5d713a196f266f5be"},
        {0x1c9cb, 14, "a6fdb0539bda9df4586dd9323e44dbd82afb677c20de3899d2a58f90c06a1786"},
        {0x1c9da, 8, "9eb0cfdb95f648287090afd524bec2e6341ee76559625a2daac35da5e58fb73a"},
        {0x1c9c3, 15, "e019295143d5d3b253a1184da1df3a7a6265ee4693d56a7fb069fe531d2e3c71"},
        {0x1c9d3, 6, "09a585821aee09a73f2058b0a44339d9ca77dd9facdc723eb80f647727b4dbb2"}}};
    static_assert([] {
        for (const auto& source : sources)
            if (source.hash.size() != 64) return false;
        return true;
    }(), "Training highlight sources require full SHA-256 values");
    if (!selection.accepted || !selection.eon_applied || selection.original_execution_observed
        || !highlight.accepted || !highlight.eon_rendered || highlight.original_execution_observed
        || !graphics.generation || selection.generation != graphics.generation
        || highlight.generation != graphics.generation || !highlight.host_event_count
        || highlight.host_event_count > selection.host_event_count || !hit
        || hit->identity != selection.hit.identity || hit->index != selection.hit.index
        || read(memory, 0x22292, 4) != hit->identity || read(memory, 0x2229e, 2) != hit->index
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || (hit->slot % 2U == 0 ? !(highlight.source == 0x1c98b || highlight.source == 0x1c9cb || highlight.source == 0x1c9c3)
            : !(highlight.source == 0x1c99a || highlight.source == 0x1c9da || highlight.source == 0x1c9d3))
        || highlight.glyph_count == 0 || highlight.glyph_count > 15
        || highlight.cursor_after != highlight.position + highlight.glyph_count
        || highlight.position < graphics.display_base) return false;
    const auto source = std::find_if(sources.begin(), sources.end(), [&highlight](const auto& entry) {
        return entry.address == highlight.source && entry.size == highlight.glyph_count;
    });
    if (source == sources.end() || !matches(memory, source->address, source->size + 1U, source->hash)
        || !matches(memory, 0x1f46e, 0x310, "6603a293fea120d4e5bb2de7f6fa826589e8708e1a27197c4c3c2290b1f397b9"))
        return false;
    const auto offset = highlight.position - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + 30U > 0x28U
        || offset / 0x28U + 8U > 200U) return false;
    const auto text = memory.read_linear_range(highlight.source, highlight.glyph_count);
    const auto font = memory.read_linear_range(0x1f46e, 0x310);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    if (!text || !font || !bg || !fg) return false;
    for (std::uint32_t x = 0; x < 30; ++x) {
        if (x < text->size() && ((*text)[x] < 0x20 || (*text)[x] > 0x81)) return false;
        for (std::uint32_t y = 0; y < 8; ++y) {
            const auto glyph = x < text->size() ? (*font)[(static_cast<std::uint32_t>((*text)[x]) - 0x20U) * 8U + y] : 0U;
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto pixel = ((*bg)[plane * 2U + 1U] & (~glyph & 0xffU)) | ((*fg)[plane * 2U + 1U] & glyph);
                if (read(memory, highlight.position + x + y * 0x28U + plane * 0x1f40U, 1) != pixel)
                    return false;
            }
        }
    }
    return true;
}

} // namespace eon

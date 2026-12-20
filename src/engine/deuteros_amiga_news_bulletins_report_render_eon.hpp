#pragma once

#include "engine/deuteros_amiga_news_bulletins_report_source_eon.hpp"
#include "engine/deuteros_amiga_news_post_panel_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsBulletinsReportRenderEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaHoverTextEonCheckpoint checkpoint;
    std::uint32_t background_width = 0, background_height = 0;
    std::vector<std::uint8_t> background_indices;
};

// Interpret the admitted report's position, foreground and background
// commands, then render the source glyphs into the owned planar display.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsReportRenderEonResult
advance_deuteros_amiga_news_bulletins_report_render(
    const DeuterosAmigaNewsBulletinsReportSourceEonResult& previous,
    const DeuterosAmigaNewsPostPanelEonResult& dispatch,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsReportRenderEonResult result;
    const bool french = previous.text_key == "deuteros.amiga.news.report-french";
    const bool german = previous.text_key == "deuteros.amiga.news.report-german";
    const bool english = previous.text_key == "deuteros.amiga.news.report-english";
    const auto stream = english ? 0x1e321U : french ? 0x1e4adU : 0x1e567U;
    const auto size = english || french ? 20U : 15U;
    if (!previous.accepted || (english ? !previous.eon_existing_source : !previous.eon_materialized)
        || previous.original_execution_observed
        || !previous.selection_sequence || (!french && !german && !english) || previous.stream_address != stream
        || !dispatch.accepted || dispatch.original_execution_observed || dispatch.generation != graphics.generation
        || dispatch.selection_sequence != previous.selection_sequence || dispatch.stream_index != 0x190
        || dispatch.stream_address != stream || dispatch.stop_before_address != 0x1fbde
        || previous.stream_size != size || previous.source_offset != (english ? 0x79328U : french ? 0x15432U : 0x17d6cU)
        || !graphics.generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1c7a2, 2) != (english ? 0x1e9fU : french ? 0x202bU : 0x20e5U)
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e
        || !matches(memory, stream, size, english ? "ed314292c41987cf9ed25802a910e4166e4247617a18aed56273687b355d7714" : french
            ? "386b14f14e06e01d6573d77e24e7490a17f78b3215bb86f4abe02be8e3c43bd5"
            : "4e96356be470c53d72ad32cffcf55d6ed479a0bbf7ad0833789aa1d4f08368e1")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")) {
        result.error = "Deuteros News report lacks its owned stream, code or display"; return result;
    }
    const auto bytes = memory.read_linear_range(stream, size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    if (!bytes || !font || !bg || !fg || (*bytes)[0] != 0x16 || (*bytes)[1] != 0x11
        || (*bytes)[2] != 0x0c || (*bytes)[3] != 0x10 || (*bytes)[4] != 0x0f
        || (*bytes)[5] != 0x11 || (*bytes)[6] != 0 || (*bytes)[size - 1U] != 0) {
        result.error = "Deuteros News report controls are unsupported"; return result;
    }
    constexpr std::uint32_t offset = 12U * 0xa0U + 17U;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset || offset % 0x28U + size - 8U > 0x28U) {
        result.error = "Deuteros News report cursor exceeds the display"; return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-report-render-" + std::to_string(graphics.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // $1fbce enters through $1f9f6, which selects transparent glyphs.
    // $1fc9c preserves destination bits outside each glyph mask.
    add(0x1f98c, MemoryTransferElementWidth::byte, 1);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    const auto length = size - 8U;
    result.background_width = length * 8U;
    result.background_height = 8;
    result.background_indices.resize(result.background_width * result.background_height);
    for (std::uint32_t column = 0; column < length; ++column) {
        const auto glyph = (*bytes)[column + 7U];
        if (glyph < 0x20U || glyph > 0x7eU) {
            result.error = "Deuteros News report glyph is unsupported"; return result;
        }
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros News report pixels are unowned"; return result;
                }
                const auto bits = (*font)[(glyph - 0x20U) * 8U + row];
                const auto old = memory.read_linear_range(address, 1);
                for (std::uint32_t bit = 0; bit < 8; ++bit)
                    result.background_indices[row * result.background_width + column * 8U + bit]
                        |= static_cast<std::uint8_t>((((*old)[0] >> (7U - bit)) & 1U) << plane);
                const auto pixel = ((*old)[0] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                add(address, MemoryTransferElementWidth::byte, static_cast<std::uint32_t>(pixel));
            }
    }
    add(0x1f974, MemoryTransferElementWidth::longword, cursor + length);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint = {graphics.generation, previous.selection_sequence, previous.source_offset, length,
        cursor, cursor + length, 0x39676, previous.text_key, true, false};
    result.accepted = true;
    return result;
}

} // namespace eon

#pragma once

#include "engine/deuteros_amiga_news_bulletins_panel_update_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsBulletinsPanelDrawEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint32_t border_bytes = 0, fill_bytes = 0, stop_before_address = 0;
    bool original_execution_observed = false;
};

// The $3c panel record selects the two horizontal borders and the
// four-plane fill. Preserve their order where the fill meets the border.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsPanelDrawEonResult
advance_deuteros_amiga_news_bulletins_panel_draw(
    const DeuterosAmigaNewsBulletinsPanelUpdateEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsPanelDrawEonResult result;
    if (!previous.accepted || previous.original_execution_observed || !previous.selection_sequence
        || previous.stop_before_address != 0x39664 || !graphics.generation
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x39664, 8, "0f4d008992ae078f1e2344cc52fd791ed41238fc58e97add9297034fe273b023")
        || !matches(memory, 0x2dab4, 0x8a, "134c294ef9140625cf3279b5c719af46eca4156fbcfed20ef851b048a569060d")
        || !matches(memory, 0x2d91c, 12, "d71c1d3e172c66fc593486bad24c9bfd537781c8b12fd84629c6f8a426ae20c9")
        || !matches(memory, 0x2d5e2, 0x5e, "4a5fca84fea79db0b05a63a6129ed00f22bc0bbbe0967751a45656647f4010ad")
        || !matches(memory, 0x2d5c2, 16, "88062ca37e53501ece28791659193592275e33e661628b18dc743578967a25a8")
        || !matches(memory, 0x2dbe0, 4, "08efea1c0957a5a1fe019e6edb21fdc9fbe5de2213487eab7a05e06eca1c9784")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")) {
        result.error = "Deuteros News Bulletins panel draw lacks its owned caller, record or graphics"; return result;
    }
    const auto border = memory.read_linear_range(0x2d5c2, 16);
    const auto fill = memory.read_linear_range(0x2dbe0, 4);
    if (!border || !fill) { result.error = "Deuteros News Bulletins panel colors are unowned"; return result; }
    auto next = memory;
    const auto id = "deuteros-news-bulletins-panel-draw-" + std::to_string(graphics.generation)
        + "-" + std::to_string(previous.selection_sequence);
    NativeRuntimeEffectBatch edges{id + "-edges", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, MemoryTransferElementWidth::longword,
        NativeRuntimeByteOrder::big_endian, 0x1f904}}};
    for (const std::uint32_t y_start : {53U, 149U})
        for (std::uint32_t y = 0; y < 32; ++y)
            for (std::uint32_t x = 0; x < 4; ++x)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = graphics.display_base + (y_start + y) * 0x28U + 7U + x + plane * 0x1f40U;
                    if (!memory.read_linear_range(address, 1)) {
                        result.error = "Deuteros News Bulletins border destination is unowned"; return result;
                    }
                    edges.effects.push_back({edges.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
                        NativeRuntimeByteOrder::big_endian, (*border)[x * 4U + plane]});
                }
    const auto edge_result = next.apply(edges);
    if (!edge_result.accepted) { result.error = edge_result.error; return result; }
    NativeRuntimeEffectBatch body{id + "-fill", true, {}};
    for (std::uint32_t y = 0; y < 96; ++y)
        for (std::uint32_t x = 0; x < 32; ++x)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = graphics.display_base + (57U + y) * 0x28U + 7U + x + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros News Bulletins fill destination is unowned"; return result;
                }
                body.effects.push_back({body.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, (*fill)[plane]});
            }
    const auto fill_result = next.apply(body);
    if (!fill_result.accepted) { result.error = fill_result.error; return result; }
    result.selection_sequence = previous.selection_sequence;
    result.border_bytes = 2U * 32U * 4U * 4U;
    result.fill_bytes = 96U * 32U * 4U;
    result.stop_before_address = 0x3966c;
    result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon

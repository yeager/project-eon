#pragma once

#include "engine/deuteros_amiga_research_turn_first_glyph_eon.hpp"

namespace eon {

struct DeuterosResearchTurnGlyphContinueEon {
    bool accepted = false, terminated = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stream = 0, next_stream = 0, glyph = 0, cursor = 0;
    std::uint32_t cursor_after = 0, stop_before_address = 0;
    std::string_view text_key;
};

namespace deuteros_research_turn_glyph_detail {
[[nodiscard]] inline DeuterosResearchTurnGlyphContinueEon advance(
    std::uint32_t stream, std::uint32_t next_stream, std::uint32_t cursor_after,
    std::uint32_t stop, const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchTurnGlyphContinueEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22;
    const bool french = language == 0x0d0c;
    const std::uint32_t source = french ? 0x1caf8U : german ? 0x1caf3U : 0x1cab0U;
    const std::uint32_t size = (german || french) ? 5U : 8U;
    if ((language != 0x0c33 && !german && !french) || stream != source || next_stream <= source
        || next_stream > source + size || stop != 0x1fac6 || !graphics.generation
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || cursor_after != graphics.display_base + 0x186dU + (next_stream - source)
        || read(memory, 0x1f974, 4) != cursor_after || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f970, 4) != 0x1f8ec || read(memory, 0x1f96c, 4) != 0x1f964
        || !matches(memory, source, size + 1U, french
            ? "1923d07a55c3b51386b28eb992b6ea36ac255ef92c6cadf21754ca0ab7c4f6a7" : german
            ? "b3e03e4d213aa524b60f8e06e58afbc8b8fde8f04e9e1b56eaac845824f8fa43"
            : "559e443c79aaffcfa4fdc6bf3623dd5eb69ab0153896533511de9638e3dee985")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1fabc, 0xa, "4bcd5f10715fb4049923012afc5b0ffa12a9194fde3f1fb335db41e1b50063e2")
        || !matches(memory, 0x1fbe6, 0xc, "847059fae6f594017512bfbf55797330a004c85563ac2ee4ad08871ed7248c48")
        || !matches(memory, 0x1fc22, 0x7a, "14bad66df34c5d4200afe7ba9cef8ac114afaf31d9be133d428c1af727c0fe89")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return reject("Deuteros Research glyph continuation lacks its owned stream or source");
    const auto glyph = read(memory, next_stream, 1);
    if (!glyph || (*glyph && (*glyph < 0x20U || *glyph > 0x7eU))
        || (*glyph == 0 && next_stream != source + size))
        return reject("Deuteros Research glyph continuation byte is unsupported");
    result.stream = source; result.next_stream = next_stream + 1U; result.glyph = *glyph;
    result.cursor = result.cursor_after = cursor_after;
    result.text_key = french ? "deuteros.amiga.production.status-none-french"
        : german ? "deuteros.amiga.production.status-none-german" : "deuteros.amiga.production.status-none";
    if (!*glyph) {
        result.terminated = result.accepted = true;
        result.stop_before_address = 0x1fa26;
        return result;
    }
    const auto offset = cursor_after - graphics.display_base;
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    if (!font || !bg || !fg || offset >= 0x1f40U || offset / 0x28U + 8U > 200U)
        return reject("Deuteros Research glyph continuation exceeds its owned display");
    NativeRuntimeEffectBatch effects{"deuteros-research-turn-continue-" + std::to_string(memory.revision()), true, {}};
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto at = cursor_after + row * 0x28U + plane * 0x1f40U;
            if (!read(memory, at, 1)) return reject("Deuteros Research glyph destination is unowned");
            const auto bits = (*font)[(*glyph - 0x20U) * 8U + row];
            const auto pixel = (static_cast<std::uint8_t>(~bits) & (*bg)[plane * 2U + 1U])
                | (bits & (*fg)[plane * 2U + 1U]);
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, at}, Width::byte,
                NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>(pixel)});
        }
    effects.effects.push_back({effects.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        Width::longword, NativeRuntimeByteOrder::big_endian, cursor_after + 1U});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.cursor_after = cursor_after + 1U; result.stop_before_address = 0x1fac6; result.accepted = true;
    return result;
}
} // namespace deuteros_research_turn_glyph_detail

[[nodiscard]] inline DeuterosResearchTurnGlyphContinueEon advance_deuteros_research_turn_glyph_continue(
    const DeuterosResearchTurnFirstGlyphEon& previous, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    if (!previous.accepted || previous.original_execution_observed) return {};
    return deuteros_research_turn_glyph_detail::advance(previous.stream, previous.next_stream,
        previous.cursor_after, previous.stop_before_address, graphics, memory);
}

[[nodiscard]] inline DeuterosResearchTurnGlyphContinueEon advance_deuteros_research_turn_glyph_continue(
    const DeuterosResearchTurnGlyphContinueEon& previous, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    if (!previous.accepted || previous.terminated || previous.original_execution_observed) return {};
    return deuteros_research_turn_glyph_detail::advance(previous.stream, previous.next_stream,
        previous.cursor_after, previous.stop_before_address, graphics, memory);
}

} // namespace eon

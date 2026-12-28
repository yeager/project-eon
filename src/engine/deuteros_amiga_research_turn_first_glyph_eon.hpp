#pragma once

#include "engine/deuteros_amiga_research_turn_color_eon.hpp"

namespace eon {

struct DeuterosResearchTurnFirstGlyphEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stream = 0, next_stream = 0, glyph = 0, cursor = 0;
    std::uint32_t cursor_after = 0, stop_before_address = 0;
    std::string_view text_key;
};

// The zero descriptor selects $4a through $1fb9a. Render its first
// printable glyph in the normal opaque branch and stop before the next byte.
[[nodiscard]] inline DeuterosResearchTurnFirstGlyphEon advance_deuteros_research_turn_first_glyph(
    const DeuterosResearchTurnModeEntryEon& entry, const DeuterosResearchTurnTextPositionEon& position,
    const DeuterosResearchTurnColorEon& color, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchTurnFirstGlyphEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22;
    const bool french = language == 0x0d0c;
    if (!entry.accepted || entry.original_execution_observed || entry.status_pointer != 0x19dfc
        || !position.accepted || position.original_execution_observed || position.stop_before_address != 0x252ea
        || !color.accepted || color.original_execution_observed || color.stop_before_address != 0x252f4
        || color.background != 0x1f8ec || color.foreground != 0x1f964
        || read(memory, 0x19d24, 4) != entry.status_pointer || read(memory, 0x19dfc, 2) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f970, 4) != color.background || read(memory, 0x1f96c, 4) != color.foreground
        || read(memory, 0x1f974, 4) != position.cursor || read(memory, 0x1f168, 4) != graphics.display_base
        || !graphics.generation || graphics.display_byte_count != 0x7d00
        || (language != 0x0c33 && !german && !french)
        || !matches(memory, 0x252f4, 0x40, "cb2f39592ba4713063df05a7e96cd1fc9470346f5f3ecda27c97545407e67458")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x12, "9f647b677590d35a9302198a015e7145f03ce561a89eacdcfea24360aa40567c")
        || !matches(memory, 0x1fabc, 0xa, "4bcd5f10715fb4049923012afc5b0ffa12a9194fde3f1fb335db41e1b50063e2")
        || !matches(memory, 0x1fbe6, 0xc, "847059fae6f594017512bfbf55797330a004c85563ac2ee4ad08871ed7248c48")
        || !matches(memory, 0x1fc22, 0x7a, "14bad66df34c5d4200afe7ba9cef8ac114afaf31d9be133d428c1af727c0fe89")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return reject("Deuteros Research first glyph lacks its owned zero descriptor or source");
    const auto table_word = read(memory, 0x1c516, 2);
    if (!table_word) return reject("Deuteros Research glyph table is unowned");
    const auto target = static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*table_word);
    const std::uint32_t stream = french ? 0x1caf8U : german ? 0x1caf3U : 0x1cab0U;
    if (target != stream || !matches(memory, stream, (german || french) ? 6U : 8U, french
        ? "1923d07a55c3b51386b28eb992b6ea36ac255ef92c6cadf21754ca0ab7c4f6a7" : german
        ? "b3e03e4d213aa524b60f8e06e58afbc8b8fde8f04e9e1b56eaac845824f8fa43"
        : "660b9f53eff81bb17051d3f9ca222391e178a0cb344bdc14ca2f22488c65ae10"))
        return reject("Deuteros Research glyph stream differs");
    const auto glyph = read(memory, stream, 1);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto background = memory.read_linear_range(color.background, 8);
    const auto foreground = memory.read_linear_range(color.foreground, 8);
    if (!glyph || *glyph < 0x20 || *glyph > 0x8f || !font || !background || !foreground
        || position.cursor < graphics.display_base
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Research glyph inputs are unowned");
    const auto offset = position.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset / 0x28U + 8U > 200U)
        return reject("Deuteros Research glyph exceeds the display");
    NativeRuntimeEffectBatch effects{"deuteros-research-turn-glyph-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, Width::byte, 0);
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto at = position.cursor + row * 0x28U + plane * 0x1f40U;
            if (!read(memory, at, 1)) return reject("Deuteros Research glyph destination is unowned");
            const auto bits = (*font)[(*glyph - 0x20U) * 8U + row];
            const auto pixel = (static_cast<std::uint8_t>(~bits) & (*background)[plane * 2U + 1U])
                | (bits & (*foreground)[plane * 2U + 1U]);
            add(at, Width::byte, pixel);
        }
    add(0x1f974, Width::longword, position.cursor + 1U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.stream = stream; result.next_stream = stream + 1U; result.glyph = *glyph;
    result.cursor = position.cursor; result.cursor_after = position.cursor + 1U;
    result.stop_before_address = 0x1fac6;
    result.text_key = french ? "deuteros.amiga.production.status-none-french"
        : german ? "deuteros.amiga.production.status-none-german" : "deuteros.amiga.production.status-none";
    result.accepted = true;
    return result;
}

} // namespace eon

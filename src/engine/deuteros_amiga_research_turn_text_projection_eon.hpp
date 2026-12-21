#pragma once

#include "engine/deuteros_amiga_research_turn_glyph_continue_eon.hpp"

namespace eon {

struct DeuterosResearchTurnTextProjectionEon {
    std::uint32_t position = 0, glyph_count = 0, source_offset = 0;
    std::string_view text_key;
};

// Recover presentation metadata only when the complete selected label and
// its exact native glyph pixels are still present in the owned display.
[[nodiscard]] inline std::optional<DeuterosResearchTurnTextProjectionEon>
deuteros_research_turn_text_projection(const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto language = read(memory, 0x1c5da, 2);
    if (!language) return std::nullopt;
    const bool en = *language == 0x0c33, fr = *language == 0x0d0c, de = *language == 0x0d22;
    if (!en && !fr && !de) return std::nullopt;
    constexpr std::uint32_t offset = 0x186d;
    const std::uint32_t source = en ? 0x1cab0U : fr ? 0x1caf8U : 0x1caf3U;
    const std::uint32_t length = en ? 8U : 5U;
    const auto hash = en ? "559e443c79aaffcfa4fdc6bf3623dd5eb69ab0153896533511de9638e3dee985"
        : fr ? "1923d07a55c3b51386b28eb992b6ea36ac255ef92c6cadf21754ca0ab7c4f6a7"
             : "b3e03e4d213aa524b60f8e06e58afbc8b8fde8f04e9e1b56eaac845824f8fa43";
    if (!graphics.generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x22d34, 2) != 5 || read(memory, 0x19d24, 4) != 0x19dfc
        || read(memory, 0x19dfc, 2) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x1f974, 4) != graphics.display_base + offset + length
        || read(memory, 0x1f970, 4) != 0x1f8ec || read(memory, 0x1f96c, 4) != 0x1f964
        || !matches(memory, source, length + 1U, hash)
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return std::nullopt;
    const auto text = memory.read_linear_range(source, length), font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    if (!text || !font || !bg || !fg) return std::nullopt;
    const auto cursor = graphics.display_base + offset;
    for (std::uint32_t column = 0; column < length; ++column) {
        const auto glyph = (*text)[column];
        if (glyph < 0x20U || glyph >= 0x7fU) return std::nullopt;
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto bits = (*font)[(glyph - 0x20U) * 8U + row];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                if (read(memory, cursor + column + row * 0x28U + plane * 0x1f40U, 1)
                    != static_cast<std::uint32_t>(pixel)) return std::nullopt;
            }
    }
    return DeuterosResearchTurnTextProjectionEon{cursor, length, en ? 0x77ab0U : fr ? 0x13a76U : 0x162f1U,
        en ? "deuteros.amiga.production.status-none"
            : fr ? "deuteros.amiga.production.status-none-french" : "deuteros.amiga.production.status-none-german"};
}

} // namespace eon

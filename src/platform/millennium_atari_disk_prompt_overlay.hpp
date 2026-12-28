#pragma once

#include "engine/millennium_atari_post_config_entry_session.hpp"
#include "game_text_localization.hpp"
#include "platform/sdl_localized_text_overlay.hpp"

#include <algorithm>
#include <stdexcept>

namespace eon {

// The bytecode renderer writes eight scanlines of interleaved four-plane ST
// pixels. Restore its observed pre-glyph background under translated labels.
[[nodiscard]] inline std::vector<SdlLocalizedTextLabel> make_millennium_atari_disk_prompt_overlay(
    const MillenniumAtariPostConfigEntryCheckpoint& checkpoint,
    std::span<const AdmittedGameText> tokens, std::string_view language,
    const Translator& translator, const std::array<std::uint16_t, 16>& palette) {
    std::vector<SdlLocalizedTextLabel> labels;
    if (checkpoint.state != MillenniumAtariPostConfigEntryState::local_call_trap_boundary
        || checkpoint.local_call_trap_selector != 7U
        || !checkpoint.bytecode_text_foreground_index
        || *checkpoint.bytecode_text_foreground_index >= palette.size()) return labels;
    constexpr std::array<std::string_view, 2> ids{
        "millennium.atari.prompt.insert-disk-2", "millennium.atari.prompt.press-any-key"};
    constexpr std::array<unsigned, 2> widths{144, 120};
    const auto rgba = [](std::uint16_t color) {
        const auto expand = [](unsigned c) { return (c << 5U) | (c << 2U) | (c >> 1U); };
        return (expand((color >> 8U) & 7U) << 24U) | (expand((color >> 4U) & 7U) << 16U)
            | (expand(color & 7U) << 8U) | 255U;
    };
    for (unsigned line = 0; line < ids.size(); ++line) {
        const auto token = std::ranges::find(tokens, ids[line], &AdmittedGameText::id);
        if (token == tokens.end()) return {};
        const auto pointer = checkpoint.bytecode_text_screen_pointers[line];
        if (pointer < 0xf8000U || pointer >= 0xf8000U + 32000U) return {};
        const auto offset = pointer - 0xf8000U;
        const auto remainder = offset % 160U;
        if (remainder % 8U > 1U) return {};
        const auto x = (remainder / 8U) * 16U + (remainder % 8U) * 8U;
        const auto y = offset / 160U;
        if (x + widths[line] > 320U || y + 8U > 200U) return {};
        SdlLocalizedTextLabel label{{}, static_cast<std::uint16_t>(x),
            static_cast<std::uint16_t>(y), static_cast<std::uint16_t>(widths[line]), 8,
            rgba(palette[*checkpoint.bytecode_text_foreground_index]), 0};
        try {
            const auto localized = localize_admitted_game_text(
                Game::millennium, Platform::atari_st, *token, language, translator);
            if (localized.displayed_text == token->original_text) continue;
            label.text = localized.displayed_text;
        } catch (const std::runtime_error&) {
            label.mask_only = true;
        }
        for (unsigned color = 0; color < palette.size(); ++color)
            label.background_palette[color] = rgba(palette[color]);
        label.background_indices.reserve(widths[line] * 8U);
        for (unsigned row = 0; row < 8; ++row) for (unsigned col = 0; col < widths[line]; ++col) {
            const auto px = x + col;
            const auto address = 0xf8000U + (y + row) * 160U + (px / 16U) * 8U
                + (px % 16U) / 8U;
            if (address < checkpoint.local_call_copy_source_address) return {};
            const auto index = address - checkpoint.local_call_copy_source_address;
            if (index + 6U >= checkpoint.local_call_copy_source_bytes.size()) return {};
            unsigned color = 0;
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto byte = checkpoint.local_call_copy_source_bytes[index + plane * 2U];
                color |= ((byte >> (7U - px % 8U)) & 1U) << plane;
            }
            label.background_indices.push_back(static_cast<std::uint8_t>(color));
        }
        labels.push_back(std::move(label));
    }
    return labels;
}

} // namespace eon

#pragma once

#include "engine/deuteros_amiga_callback_hover_text_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"

namespace eon {

// Identity $1f selects the German copy's label, not the pre-copy English
// table. The glyphs are drawn from the owned font in Original mode.
[[nodiscard]] inline DeuterosAmigaHoverTextEonResult
advance_deuteros_amiga_news_bulletins_hover(const DeuterosAmigaHoverHighlightEonCheckpoint& previous,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaHoverTextEonResult result;
    if (!previous.eon_applied || previous.original_execution_observed || !previous.generation
        || previous.generation != graphics.generation || previous.selection_sequence != selection.sequence
        || selection.selector_identity != 31 || selection.selector_index != 6
        || selection.dispatch_target != 0x39632 || previous.stop_before_address != 0x2248c
        || previous.stream != 0x1c7c3) {
        result.error = "Deuteros News Bulletins hover lacks its owned selection or highlight";
        return result;
    }
    if (read(memory, 0x22292, 4) != 31
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f974, 4) != previous.cursor
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1f96c, 4) != 0x1f964
        || read(memory, 0x1f970, 4) != 0x1f8ec || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00) {
        result.error = "Deuteros News Bulletins hover display state differs"
            + std::string(" identity=") + std::to_string(read(memory, 0x22292, 4).value_or(0xffffffffU))
            + " table=" + std::to_string(read(memory, 0x1f97c, 4).value_or(0xffffffffU))
            + " cursor=" + std::to_string(read(memory, 0x1f974, 4).value_or(0xffffffffU))
            + " expected-cursor=" + std::to_string(previous.cursor)
            + " mode=" + std::to_string(read(memory, 0x1f98e, 1).value_or(0xffffffffU))
            + " font=" + std::to_string(read(memory, 0x1f99c, 4).value_or(0xffffffffU))
            + " pitch=" + std::to_string(read(memory, 0x1f9a0, 4).value_or(0xffffffffU))
            + " foreground=" + std::to_string(read(memory, 0x1f96c, 4).value_or(0xffffffffU))
            + " background=" + std::to_string(read(memory, 0x1f970, 4).value_or(0xffffffffU))
            + " display=" + std::to_string(read(memory, 0x1f168, 4).value_or(0xffffffffU))
            + " expected-display=" + std::to_string(graphics.display_base)
            + " size=" + std::to_string(graphics.display_byte_count);
        return result;
    }
    struct SourceSpan { std::uint32_t address, size; const char* hash; };
    constexpr SourceSpan spans[] = {
        {0x2248c, 0x14, "8d502b5f1305218a1c6470f721be3bf1f310a4cbc9ed746de30120fa4878615a"},
        {0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb"},
        {0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e"},
        {0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e"},
        {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
        {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"}
    };
    for (const auto& span : spans) {
        if (!matches(memory, span.address, span.size, span.hash)) {
            result.error = "Deuteros News Bulletins hover source differs at " + std::to_string(span.address);
            return result;
        }
    }
    const auto offset = read(memory, 0x1c4c0, 2);
    // The pre-copy English table and the selected German copy have different
    // offsets. Resolve the live table before admitting either exact source.
    const bool german = offset && *offset == 0x4a3U;
    const bool english = offset && *offset == 0x470U;
    const std::uint32_t stream = german ? 0x1c925U : 0x1c8f2U;
    const std::uint32_t source_offset = german ? 0x16123U : 0x778f2U;
    const std::uint32_t length = german ? 20U : 14U;
    const auto text = memory.read_linear_range(stream, length + 1U);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    if ((!german && !english) || !matches(memory, stream, length + 1U, german
        ? "11309d7bf0b89224c68254f9e9bdc3939ca802dd14bff3bf3f995b9a0b225d52"
        : "ff7ba4780057a5860d2ce755c952d23ce8e2536eae36be71fb0b2fac351d1614")) {
        result.error = "Deuteros News Bulletins table differs, word="
            + std::to_string(offset.value_or(0xffffffffU));
        return result;
    }
    if (!text || (*text)[length] != 0 || !font || !bg || !fg || previous.cursor < graphics.display_base) {
        result.error = "Deuteros News Bulletins buffer differs"
            + std::string(" text=") + std::to_string(text.has_value())
            + " terminator=" + std::to_string(text ? (*text)[length] : 0xffffffffU)
            + " font=" + std::to_string(font.has_value())
            + " bg=" + std::to_string(bg.has_value()) + " fg=" + std::to_string(fg.has_value())
            + " cursor=" + std::to_string(previous.cursor)
            + " base=" + std::to_string(graphics.display_base);
        return result;
    }
    const auto offset_bytes = previous.cursor - graphics.display_base;
    if (offset_bytes >= 0x1f40U || offset_bytes % 0x28U + length > 0x28U
        || offset_bytes / 0x28U + 8U > 200U) {
        result.error = "Deuteros News Bulletins hover exceeds the display";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-bulletins-hover-" + std::to_string(previous.generation)
        + "-" + std::to_string(selection.sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    for (std::uint32_t column = 0; column < length; ++column) {
        const auto ch = (*text)[column];
        if (ch < 0x20U || ch > 0x7eU) {
            result.error = "Deuteros News Bulletins contains an unsupported glyph";
            return result;
        }
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.cursor + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros News Bulletins pixels are unowned"; return result;
                }
                const auto bits = (*font)[(ch - 0x20U) * 8U + row];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                add(address, MemoryTransferElementWidth::byte, static_cast<std::uint32_t>(pixel));
            }
    }
    add(0x1f974, MemoryTransferElementWidth::longword, previous.cursor + length);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint = {previous.generation, selection.sequence, source_offset, length, previous.cursor,
        previous.cursor + length, 0x1fbae,
        german ? "deuteros.amiga.title.news-bulletins" : "deuteros.amiga.title.news-bulletins-english", true, false};
    result.accepted = true;
    return result;
}

struct DeuterosAmigaNewsBulletinsActionEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t draw_value = 0, draw_detail = 0;
    bool eon_applied = false, original_execution_observed = false;
};

// $39632 calls $36498, which clears ten longwords and tail-jumps to
// $23ef8. The graphics draw at $41a68 remains a separate service boundary.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsActionEonResult
advance_deuteros_amiga_news_bulletins_action(const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsActionEonResult result;
    if (!selection.sequence || selection.selector_identity != 31 || selection.selector_index != 6
        || selection.dispatch_target != 0x39632 || dispatch.sequence != selection.sequence
        || dispatch.selector_identity != 31 || dispatch.selector_index != 6 || dispatch.action_target != 0x39632
        || dispatch.mode_word != 4 || dispatch.stop_before_address != 0x2238e || dispatch.original_action_call_executed
        || read(memory, 0x22292, 4) != 31 || read(memory, 0x2229e, 2) != 6
        || read(memory, 0x3f7be, 2) != dispatch.flags_after || read(memory, 0x3f752, 1) != 0
        || read(memory, 0x212b0 + 6U * 4U, 4) != 0x39632
        || !matches(memory, 0x22354, 60, "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c")
        || !matches(memory, 0x39632, 12, "99b7841168c7d615192c0863bcd933677539db2628131b2a391df0742f80cdac")
        || !matches(memory, 0x36498, 0x16, "7f08a5e81e70250b3e1b8ce1d835338d059d657d7a78e6740ade41651c5c83c7")
        || !matches(memory, 0x23ef8, 0x28, "0fbed19957b7c07a8e5c4cdfd76861aaaa20aab93de41c97d26c35c52398eea2")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x41a68, 0x24, "ae2890d007b205f932b5bfb4253c34ed7749baabbc3edcc27a0cf4a397863beb")) {
        result.error = "Deuteros News Bulletins action lacks its owned dispatch or code";
        return result;
    }
    const auto row = memory.read_linear_range(0x3f7fa, 14);
    const auto flags = read(memory, 0x3f7be, 2), value = read(memory, 0x20a28, 2), detail = read(memory, 0x20a2a, 2);
    if (!row || ((*row)[0] & 0x80U) || !flags || !value || !detail) {
        result.error = "Deuteros News Bulletins graphics row or draw arguments are unowned";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-bulletins-action-" + std::to_string(selection.sequence)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t i = 0; i < 10; ++i) add(0x1c13cU + i * 4U, MemoryTransferElementWidth::longword, 0);
    add(0x1c396, MemoryTransferElementWidth::byte, 0);
    add(0x3f7be, MemoryTransferElementWidth::word, *flags | 8U);
    for (std::uint32_t i = 0; i < 14; ++i) add(0x3f7ecU + i, MemoryTransferElementWidth::byte, (*row)[i]);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.selection_sequence = selection.sequence;
    result.stop_before_address = 0x41a68;
    result.draw_value = static_cast<std::uint16_t>(*value);
    result.draw_detail = static_cast<std::uint16_t>(*detail);
    result.eon_applied = true;
    result.accepted = true;
    return result;
}

} // namespace eon

#pragma once

#include "engine/deuteros_amiga_callback_hover_text_eon.hpp"

#include <array>

namespace eon {

// The lower hit map selects the text-table identity independently of the
// action-table index. Each language copy has its own relative text offsets.
[[nodiscard]] inline DeuterosAmigaHoverTextEonResult
advance_deuteros_amiga_department_hover_text(const DeuterosAmigaHoverHighlightEonCheckpoint& previous,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaHoverTextEonResult result;
    const bool training = selection.selector_identity == 10 && selection.selector_index == 15;
    const bool research = selection.selector_identity == 12 && selection.selector_index == 16;
    const bool production = selection.selector_identity == 13 && selection.selector_index == 9;
    if ((!training && !research && !production) || selection.branch != DeuterosAmigaTitleHitMapBranch::lower
        || !previous.eon_applied || previous.original_execution_observed || !previous.generation
        || previous.generation != graphics.generation || previous.selection_sequence != selection.sequence
        || previous.stop_before_address != 0x2248c || previous.stream != 0x1c7c3
        || read(memory, 0x22292, 4) != selection.selector_identity
        || read(memory, 0x2229e, 2) != selection.selector_index
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f974, 4) != previous.cursor
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1f96c, 4) != 0x1f964
        || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x2248c, 0x14, "8d502b5f1305218a1c6470f721be3bf1f310a4cbc9ed746de30120fa4878615a")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")) {
        result.error = "Deuteros department hover lacks its owned selection or renderer";
        return result;
    }
    struct Source {
        std::uint32_t relative, adf, glyphs;
        std::string_view hash;
    };
    const std::array<Source, 3> sources = training ? std::array<Source, 3>{{
        {0x3b5, 0x77837, 8, "1fce73017760ec5331a4105acbd72f29b7f29b631b18305959b4556b7562ba2e"},
        {0x3c7, 0x137c7, 9, "d5ca80622724d83e80fd33fd7c2c73b461b45ecb292de7e3c7774d4bed0b47f4"},
        {0x3b4, 0x16034, 8, "250f020a367e60e5d4823a7ab51764a49a588c89d117ad092804d40b447524cb"}}}
        : production ? std::array<Source, 3>{{
        {0x3d0, 0x77852, 10, "ba06d012408c0c5920c1e8ce729739ad4ee97a3f1f68c5d7f0b20e303747df53"},
        {0x3e5, 0x137e5, 10, "ba06d012408c0c5920c1e8ce729739ad4ee97a3f1f68c5d7f0b20e303747df53"},
        {0x3d2, 0x16052, 10, "f33639d9e3d88b9e310a4d962dbb38111cc155dc617257a44325ebb422cd9b78"}}}
        : std::array<Source, 3>{{
        {0x3c7, 0x77849, 8, "7660311d66bd47aea5f02d077b02421e621c721c0548bce6dc4cf54adc7757e5"},
        {0x3db, 0x137db, 9, "3434673a801b514f5d78187180a8b7a10beec9fd4394cc9ebbd15a85ed378c9e"},
        {0x3c8, 0x16048, 9, "6c8d9f5107c6c3e666795743cd93d8429b36e8389e469dc1f0661fb8d7e0ace0"}}}
        ;
    const auto offset = read(memory, 0x1c482U + selection.selector_identity * 2U, 2);
    const Source* source = nullptr;
    for (const auto& candidate : sources)
        if (offset == candidate.relative
            && matches(memory, 0x1c482U + candidate.relative, candidate.glyphs + 1U, candidate.hash))
            source = &candidate;
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    const auto fg = memory.read_linear_range(0x1f964, 8);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    if (!source || !bg || !fg || !font || previous.cursor < graphics.display_base) {
        result.error = "Deuteros department hover text bank or palette is unowned";
        return result;
    }
    const auto display_offset = previous.cursor - graphics.display_base;
    if (display_offset >= 0x1f40U || display_offset % 0x28U + source->glyphs > 0x28U
        || display_offset / 0x28U + 8U > 200U) {
        result.error = "Deuteros department hover text exceeds the owned display";
        return result;
    }
    const auto text = memory.read_linear_range(0x1c482U + source->relative, source->glyphs);
    if (!text) { result.error = "Deuteros department hover glyphs are unowned"; return result; }
    NativeRuntimeEffectBatch effects{"deuteros-department-hover-"
        + std::to_string(previous.generation) + "-" + std::to_string(selection.sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    for (std::uint32_t column = 0; column < source->glyphs; ++column) {
        const auto ch = (*text)[column];
        if (ch < 0x20U || ch > 0x7eU) {
            result.error = "Deuteros department hover glyph is unsupported"; return result;
        }
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.cursor + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros department hover pixels are unowned"; return result;
                }
                const auto bits = (*font)[(ch - 0x20U) * 8U + row];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                add(address, MemoryTransferElementWidth::byte, static_cast<std::uint32_t>(pixel));
            }
    }
    add(0x1f974, MemoryTransferElementWidth::longword, previous.cursor + source->glyphs);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    const std::array<std::string_view, 3> keys = training
        ? std::array<std::string_view, 3>{"deuteros.amiga.title.training-english",
            "deuteros.amiga.title.training-french", "deuteros.amiga.title.training-german"}
        : production ? std::array<std::string_view, 3>{"deuteros.amiga.title.production-english",
            "deuteros.amiga.title.production-french", "deuteros.amiga.title.production-german"}
        : std::array<std::string_view, 3>{"deuteros.amiga.title.research-english",
            "deuteros.amiga.title.research-french", "deuteros.amiga.title.research-german"};
    result.checkpoint = {previous.generation, selection.sequence, source->adf, source->glyphs,
        previous.cursor, previous.cursor + source->glyphs, 0x1fbae,
        keys[static_cast<std::size_t>(source - sources.data())], true, false};
    result.accepted = true;
    return result;
}

} // namespace eon

#pragma once

#include "engine/deuteros_amiga_callback_action_packed_text_eon.hpp"
#include <algorithm>

namespace eon {

struct DeuterosAmigaActionLabelEonCheckpoint {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t position = 0, cursor_after = 0, glyph_count = 0;
    std::uint32_t source_offset = 0, source_size = 0, stream_address = 0;
    std::uint32_t stop_before_address = 0;
    std::string_view text_key;
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaActionLabelEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaActionLabelEonCheckpoint checkpoint;
};

// $20af2 restores the mode detail, then $20af4 tail-calls the
// dispatcher for values below $200. Admit only the three evidenced labels.
namespace deuteros_action_label_detail {
[[nodiscard]] inline DeuterosAmigaActionLabelEonResult
advance(const DeuterosAmigaActionPackedTextEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    bool source_cleared_by_news) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionLabelEonResult result;
    struct Label {
        std::uint32_t stream, buffer, source_offset, size;
        std::string_view key, hash, word_hash;
    };
    static constexpr std::array<Label, 3> labels{{
        {0x1d796, 0x2a854, 94100, 8, "deuteros.amiga.action.space",
            "d80172893a16a760127f556ce91d0cba1a4bd47516d05bea2c2ffb6d586f4383",
            "3a5a0a8d4f2711d2929c0d399253906658b7535b4fb8d8725f9a67bc0da81a06"},
        {0x1d79f, 0x2a85d, 94109, 4, "deuteros.amiga.action.city",
            "fc33f73246f48295702f404001e74d56f14d2f82689b2816422dc1a4c2ec4fb2",
            "ff195b3d9f51c9bacaeff317a8e8a0d8956519295a525b3fe83e8c89d22b601a"},
        {0x1d7a4, 0x2a862, 94114, 7, "deuteros.amiga.action.colony",
            "968456df7de461850c1535fd2b6408c0d26dee94848082a731859ab570031f17",
            "b604feba83564397986d1c65e1628b5cdd2f9d31d9c31c168e965e6b7f2d3ea4"}
    }};
    // Selector 1 keeps the English strings in the resident workspace.
    // Unlike the German selected copy, it has no separate source buffer.
    static constexpr std::array<Label, 3> english_labels{{
        {0x1d652, 0, 493138, 7, "deuteros.amiga.action.orbital-english",
            "54819b712b64f703ae652b8fcfa09a74ca24eb97005bdad0ead7d561a984f573",
            "64ce5d97a0a9f3a930f54878d218cafba77935547fe3e22ea065d130b36d712d"},
        {0x1d65a, 0, 493146, 4, "deuteros.amiga.action.city-english",
            "fc33f73246f48295702f404001e74d56f14d2f82689b2816422dc1a4c2ec4fb2",
            "3450938788cf65f5420c05663d906ebb5a057a333dd08d39aa54d23fa969745c"},
        {0x1d65f, 0, 493151, 6, "deuteros.amiga.action.colony-english",
            "618bc9d1d9538f9cb8b58d0f515e6a57375eed6ec772292cbccd24730804dd42",
            "5a9470ff8baa240c25f993bc5868ee0eea6776c0254d6aa17e5f9a2aa9438f81"}
    }};
    static constexpr std::array<Label, 3> french_labels{{
        {0x1d742, 0x27f80, 0x146c0, 8, "deuteros.amiga.action.orbital-french",
            "07504f7ae35085f4fa48411546c58182ce822b883633e68e1395e0bbb3968f6e",
            "4c90a75eca13d0d30af775db8d60546e4e68949f2d2d94b7d52c0a9fa4d06aa9"},
        {0x1d74b, 0x27f89, 0x146c9, 5, "deuteros.amiga.action.city-french",
            "0ebd25a341eadf08648721ee9bb9c672ff33fc82b54a6e5aae88b401e3745dd5",
            "7323367547e6460922266144e34a6b72ca1bab214674cab5b9471e595a00aa89"},
        {0x1d751, 0x27f8f, 0x146cf, 7, "deuteros.amiga.action.colony-french",
            "46ed9e82fa92fb2370a2e1c1c315e9d1b3a667f2119fa2069d3118ad246f6eac",
            "a7f336cbd74672f285ba51560e81b6518877635537dec214c13ad811ef2e10ad"}
    }};
    const auto value = read(memory, 0x1be88, 4), detail = read(memory, 0x1be8c, 4);
    if (!previous.eon_rendered || !previous.generation || !previous.host_event_count
        || previous.generation != graphics.generation || previous.stop_before_address != 0x1fb9a
        || previous.next_index < 0xf0 || previous.next_index > 0xf2 || !value || !detail
        || *detail != previous.next_index || !(*value & 0x80000000U)
        || read(memory, 0x1f974, 4) != previous.continuation_cursor
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || graphics.display_byte_count != 0x7d00 || previous.continuation_cursor < graphics.display_base
        || !matches(memory, 0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fabc, 0x10, "e0bd5dbe640d3799ad291e9ecfb3266c4968d6e5e9fbc6e84987342fced51dcb")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x20af4, 0x2c, "1a2da27c14f3c4d9a5dca53aebd029a6e0980db1b09ab284f457afa8c4c67bb7")) {
        result.error = "Deuteros action label lacks its owned caller or display";
        return result;
    }
    const auto outer_word = read(memory, 0x1c5da, 2);
    if (outer_word != std::optional<std::uint32_t>{0x0c33}
        && outer_word != std::optional<std::uint32_t>{0x0d22}
        && outer_word != std::optional<std::uint32_t>{0x0d0c}) {
        result.error = "Deuteros action label lacks its owned language selector";
        return result;
    }
    const bool english = outer_word == std::optional<std::uint32_t>{0x0c33};
    const bool french = outer_word == std::optional<std::uint32_t>{0x0d0c};
    const auto& label = (english ? english_labels : french ? french_labels : labels)[previous.next_index - 0xf0];
    const auto table = 0x1c482U + previous.next_index * 2U;
    const auto word = read(memory, table, 2);
    const auto buffer = english ? std::optional<std::vector<std::uint8_t>>{}
        : memory.read_linear_range(label.buffer, label.size + 1U);
    const bool buffer_valid = english || (source_cleared_by_news
        ? label.buffer >= 0x256c0U && label.buffer + label.size + 1U <= 0x2d3c0U
            && buffer && std::all_of(buffer->begin(), buffer->end(), [](auto byte) { return byte == 0; })
        : matches(memory, label.buffer, label.size, label.hash)
            && read(memory, label.buffer + label.size, 1) == 0);
    if (!word || static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*word) != label.stream
        || !matches(memory, table, 2, label.word_hash)
        || !matches(memory, label.stream, label.size, label.hash)
        || !buffer_valid
        || read(memory, label.stream + label.size, 1) != 0
        ) {
        result.error = "Deuteros action label does not match the selected source";
        result.error += " index=" + std::to_string(previous.next_index)
            + " word=" + (word ? std::to_string(*word) : std::string("unowned"))
            + " buffer-valid=" + std::to_string(buffer_valid);
        for (const auto& [address, size] : {std::pair{table, std::size_t{2}},
                std::pair{label.stream, static_cast<std::size_t>(label.size + 1U)},
                std::pair{label.buffer, static_cast<std::size_t>(label.size + 1U)}}) {
            if (!address) continue;
            const auto bytes = memory.read_linear_range(address, size);
            result.error += " hash=" + std::to_string(address) + ":"
                + (bytes ? to_hex(sha256(*bytes)) : std::string("unowned"));
        }
        return result;
    }
    const auto text = memory.read_linear_range(label.stream, label.size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    const auto offset = previous.continuation_cursor - graphics.display_base;
    if (!text || !font || !bg || !fg || offset >= 0x1f40U
        || offset % 0x28U + label.size > 0x28U || offset / 0x28U + 8U > 200U) {
        result.error = "Deuteros action label exceeds its owned display"; return result;
    }
    NativeRuntimeEffectBatch batch{"deuteros-action-label-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.host_event_count), true, {}};
    for (std::uint32_t x = 0; x < label.size; ++x) {
        const auto glyph = (*text)[x];
        if (glyph < 0x20 || glyph >= 0x7f) {
            result.error = "Deuteros action label has an unsupported glyph"; return result;
        }
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.continuation_cursor + x + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros action label pixels are unowned"; return result;
                }
                const auto bits = (*font)[(glyph - 0x20U) * 8U + y];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                    static_cast<std::uint32_t>(pixel)});
            }
    }
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
        previous.continuation_cursor + label.size});
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.host_event_count = previous.host_event_count;
    out.position = previous.continuation_cursor; out.cursor_after = out.position + label.size;
    out.glyph_count = label.size; out.source_offset = label.source_offset; out.source_size = label.size;
    out.stream_address = label.stream; out.text_key = label.key; out.stop_before_address = 0x1f3e0;
    out.eon_rendered = true; result.accepted = true;
    return result;
}
} // namespace deuteros_action_label_detail

[[nodiscard]] inline DeuterosAmigaActionLabelEonResult
advance_deuteros_amiga_action_label(const DeuterosAmigaActionPackedTextEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return deuteros_action_label_detail::advance(previous, graphics, memory, false);
}

} // namespace eon

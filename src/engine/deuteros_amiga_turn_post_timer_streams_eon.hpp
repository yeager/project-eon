#pragma once

#include "engine/deuteros_amiga_turn_post_timer_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include <array>

namespace eon {

// Resolve the two calls after $38e1c without interpreting display controls.
// The first table is selected by the live $1f97c pointer. The second uses
// the low byte of the mapping at $1c270, as specified by $1ff0e.
struct DeuterosPostTimerStreamsEon {
    bool accepted = false;
    std::string error;
    std::uint32_t index = 0, mapping = 0, first = 0, packed = 0;
    std::array<std::uint8_t, 64> first_glyphs{};
    std::uint32_t first_count = 0;
    std::array<std::uint8_t, 32> glyphs{};
    std::uint32_t glyph_count = 0, packed_size = 0;
};

[[nodiscard]] inline DeuterosPostTimerStreamsEon resolve_deuteros_post_timer_streams(
    const DeuterosPostTimerEon& timer, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerStreamsEon out;
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    if (!timer.accepted || timer.stop_before_address != 0x38e20 || timer.index >= 9
        || read(memory, 0x38cb8, 2) != timer.index
        || !matches(memory, 0x38e20, 0x28, "81c56a44577bdacf0fc8723f7c5a0c459c1d158a0857d3edc502d18a61b57698")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1ff08, 0xc0, "5bfb08542243cbecc925ba1d6c8cc78aba60f5dceb92e2569ae3902de7d46022")
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82"))
        return reject("Post-timer streams lack their owned caller or code");
    const auto mapping = read(memory, 0x1c270U + timer.index * 2U, 2);
    const auto table = read(memory, 0x1f97c, 4);
    if (!mapping || !table || !*table || *table > 0xffffffU - 0x2c2U)
        return reject("Post-timer indexed text table is unowned");
    const auto first_word = read(memory, *table + 0x2c0U, 2);
    const auto packed_word = read(memory, 0x1e882U + (*mapping & 0xffU) * 2U, 2);
    if (!first_word || !packed_word) return reject("Post-timer text entry is unowned");
    const auto displacement = [](std::uint32_t word) -> std::int32_t {
        return word & 0x8000U ? static_cast<std::int32_t>(word) - 0x10000 : static_cast<std::int32_t>(word);
    };
    const auto first = static_cast<std::int64_t>(*table) + displacement(*first_word);
    const auto packed = 0x1e882LL + displacement(*packed_word);
    if (first < 0 || first > 0xffffff || packed < 0 || packed > 0xffffff)
        return reject("Post-timer text target exceeds owned memory");
    // Restrict the first stream to ordinary glyphs and its zero terminator.
    // Control bytes require separate cursor/palette receipts.
    bool first_ended = false;
    for (unsigned i = 0; i <= out.first_glyphs.size(); ++i) {
        const auto byte = read(memory, static_cast<std::uint32_t>(first) + i, 1);
        if (!byte) return reject("Post-timer first stream is unowned");
        if (!*byte) { first_ended = true; break; }
        if (*byte < 0x20U || *byte > 0x7eU || i == out.first_glyphs.size())
            return reject("Post-timer first stream requires unsupported controls");
        out.first_glyphs[out.first_count++] = static_cast<std::uint8_t>(*byte);
    }
    if (!first_ended) return reject("Post-timer first stream lacks a terminator");
    const auto primary = memory.read_linear_range(0x1fede, 16);
    const auto alternate = memory.read_linear_range(0x1feee, 16);
    if (!primary || !alternate) return reject("Post-timer packed alphabet is unowned");
    bool swapped = false, ended = false;
    for (unsigned i = 0; i < 32 && !ended; ++i) {
        const auto byte = read(memory, static_cast<std::uint32_t>(packed) + i, 1);
        if (!byte) return reject("Post-timer packed stream is unowned");
        out.packed_size = i + 1U;
        for (unsigned half = 0; half < 2; ++half) {
            const auto nibble = half ? (*byte & 15U) : (*byte >> 4U);
            if (!nibble) { ended = true; break; }
            if (nibble == 1) {
                if (i == 0 || !half) return reject("Post-timer packed control requires a separate receipt");
                swapped = !swapped;
                continue;
            }
            if (out.glyph_count >= out.glyphs.size()) return reject("Post-timer packed stream exceeds its bound");
            auto glyph = (swapped ? *alternate : *primary)[nibble];
            // $1ff46/$1ff6e subtract $20 for the first byte's direct
            // paths. Subsequent nibbles at $1ff8e/$1ffae are unchanged.
            if (i == 0) {
                if (glyph < 0x40U) return reject("Post-timer packed first glyph is unsupported");
                glyph -= 0x20U;
            }
            if (glyph < 0x20U || glyph > 0x7eU) return reject("Post-timer packed glyph is unsupported");
            out.glyphs[out.glyph_count++] = glyph;
        }
    }
    if (!ended) return reject("Post-timer packed stream has no bounded terminator");
    out.index = timer.index; out.mapping = *mapping;
    out.first = static_cast<std::uint32_t>(first); out.packed = static_cast<std::uint32_t>(packed);
    out.accepted = true;
    return out;
}

// Both streams must resolve before any pixels or cursor writes are committed.
// The caller supplies the cursor already established by the original UI.
struct DeuterosPostTimerRenderedEon {
    bool accepted = false;
    std::string error;
    std::uint32_t index = 0, cursor_after = 0, stop_before_address = 0;
};

[[nodiscard]] inline DeuterosPostTimerRenderedEon render_deuteros_post_timer_streams(
    const DeuterosPostTimerEon& timer, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosPostTimerRenderedEon out;
    const auto streams = resolve_deuteros_post_timer_streams(timer, memory);
    if (!streams.accepted) { out.error = streams.error; return out; }
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    const auto cursor = read(memory, 0x1f974, 4);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    if (!graphics.generation || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1f168, 4) != graphics.display_base || !cursor || *cursor < graphics.display_base
        || !font || !bg || !fg || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return reject("Post-timer display state is unsupported");
    const auto size = streams.first_count + streams.glyph_count;
    const auto offset = *cursor - graphics.display_base;
    if (!size || offset >= 0x1f40U || offset % 0x28U + size > 0x28U || offset / 0x28U + 8U > 200U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Post-timer display exceeds its owned bounds");
    NativeRuntimeEffectBatch batch{"deuteros-post-timer-display-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, Width::byte, 0);
    for (unsigned x = 0; x < size; ++x) {
        const auto glyph = x < streams.first_count ? streams.first_glyphs[x] : streams.glyphs[x - streams.first_count];
        for (unsigned y = 0; y < 8; ++y) for (unsigned p = 0; p < 4; ++p) {
            const auto at = *cursor + x + y * 0x28U + p * 0x1f40U;
            if (!memory.read_linear_range(at, 1)) return reject("Post-timer display pixels are unowned");
            const auto bits = (*font)[(glyph - 0x20U) * 8U + y];
            add(at, Width::byte, static_cast<std::uint8_t>(((*bg)[p * 2U + 1U] & ~bits) | ((*fg)[p * 2U + 1U] & bits)));
        }
    }
    add(0x1f974, Width::longword, *cursor + size);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.index = timer.index; out.cursor_after = *cursor + size; out.stop_before_address = 0x38e48;
    out.accepted = true;
    return out;
}

[[nodiscard]] inline DeuterosPostTimerEon resume_deuteros_post_timer_rendered(
    const DeuterosPostTimerRenderedEon& rendered, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    const auto value = rendered.index < 9 ? read(memory, 0x1c282U + 2U * rendered.index, 2) : std::nullopt;
    if (!rendered.accepted || rendered.stop_before_address != 0x38e48 || rendered.index >= 9
        || read(memory, 0x38cb8, 2) != rendered.index || !value || !(*value & 0x8000U)
        || read(memory, 0x1f974, 4) != rendered.cursor_after) {
        out.error = "Post-timer display return lacks its owned index or cursor";
        return out;
    }
    struct Caller {
        bool accepted = true, original_execution_observed = false;
        std::uint32_t stop_before_address = 0x38cc8;
    };
    return advance_deuteros_post_timer(Caller{}, memory, rendered.index + 1U);
}

} // namespace eon

#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"
#include "engine/deuteros_amiga_production_entry_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include <array>

namespace eon {

struct DeuterosAmigaModeSixViewPrefixEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
};

// $41d44 decodes the high-height streams used by $31aec. Output is
// bounded by the descriptor geometry, including the final partial packet.
[[nodiscard]] inline std::optional<std::vector<std::uint8_t>>
deuteros_amiga_mode_six_decode(const NativeRuntimeMemory& memory, std::uint32_t source,
    std::size_t source_size, std::string_view hash, unsigned width, unsigned height) {
    if (!width || width > 68 || !height || height > 168) return std::nullopt;
    const auto bytes = memory.read_linear_range(source, source_size);
    if (!bytes || bytes->size() < 4 || to_hex(sha256(*bytes)) != hash
        || (*bytes)[0] != 0 || (*bytes)[1] != width || (*bytes)[2] != 0x80 || (*bytes)[3] != height)
        return std::nullopt;
    const auto size = ((width + 3U) / 4U) * 2U * height * 4U;
    std::vector<std::uint8_t> result;
    result.reserve(size);
    std::size_t cursor = 4;
    while (result.size() < size) {
        if (cursor >= bytes->size()) return std::nullopt;
        const auto control = (*bytes)[cursor++];
        const auto family = control >> 6U;
        unsigned count = control & 63U;
        if (!family) {
            count = control ? control : 256U;
            while (count-- && result.size() < size) {
                if (cursor + 2U > bytes->size()) return std::nullopt;
                result.push_back((*bytes)[cursor++]); result.push_back((*bytes)[cursor++]);
            }
        } else {
            std::uint8_t first, second;
            if (family == 1) {
                if (cursor >= bytes->size()) return std::nullopt;
                first = second = (*bytes)[cursor++];
            } else {
                if (family == 2) {
                    if (cursor >= bytes->size()) return std::nullopt;
                    count = (count << 8U) | (*bytes)[cursor++];
                }
                if (cursor + 2U > bytes->size()) return std::nullopt;
                second = (*bytes)[cursor++]; first = (*bytes)[cursor++];
            }
            if (!count) count = 65536U;
            while (count-- && result.size() < size) { result.push_back(first); result.push_back(second); }
        }
    }
    if (cursor != bytes->size()) return std::nullopt;
    return result;
}

// Shared Earth-planet redraw after $324f6. Callers establish the
// source-bound entry and retain the actual input identity.
[[nodiscard]] inline DeuterosAmigaModeSixViewPrefixEon
draw_deuteros_amiga_mode_six_view(std::uint64_t generation, std::uint64_t selection_sequence,
    std::uint64_t host_event_count, bool redraw, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaModeSixViewPrefixEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto base = deuteros_amiga_mode_six_decode(memory, 0x422fa, 5702,
        "1706546ef58367bb59590085ba172f6abf9dac4aceb9292a62593aaedfb63f0e", 68, 163);
    const auto heading = deuteros_amiga_mode_six_decode(memory, 0x6f412, 290,
        "944d0f66e57e51025384b8097ffacf9cb29c1118a1011be424ea46e1cf778a96", 24, 12);
    const auto planes = memory.read_linear_range(0x2dbd4, 4);
    if (!base || !heading || !planes
        || to_hex(sha256(*base)) != "4c3ac3a3797f11226a0366a72f4398e28051731fae9f4dea8daeb7495f8b35e8"
        || to_hex(sha256(*heading)) != "9cd19c700ef4a95e66f7d5d884b2cb78d98a20586d7e8853acd14a8bf17afdcd")
        return fail("Mode-6 view streams differ");
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-mode-six-view-prefix-" + std::to_string(generation)
        + "-" + std::to_string(host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    const auto flush = [&]() {
        const auto applied = next.apply(effects);
        effects.effects.clear();
        effects.id += "-next";
        return applied;
    };
    if (!redraw) {
        add(0x19d28, W::longword, 0x19e04); add(0x31870, W::byte, 0); add(0x1c33a, W::byte, 1);
        add(0x19d16, W::longword, 0x19d84); add(0x1f970, W::longword, 0x1f8ec);
    }
    add(0x1be86, W::byte, 1); add(0x3f77e, W::word, 3);
    const auto flags = read(memory, 0x3f7be, 2);
    const auto descriptor = memory.read_linear_range(0x3f808, 14);
    if (!flags || !descriptor || ((*descriptor)[0] & 0x80U)) return fail("Mode-6 descriptor is unowned");
    add(0x3f7be, W::word, *flags | 3U);
    for (unsigned i = 0; i < 14; ++i) {
        add(0x3f7c2U + i, W::byte, (*descriptor)[i]);
        add(0x3f7d0U + i, W::byte, (*descriptor)[i]);
    }
    add(0x19d1a, W::byte, 0); add(0x19d1c, W::byte, 200); add(0x365d0, W::byte, 0xff);
    add(0x19e08, W::byte, 0); add(0x19d30, W::longword, 0); add(0x3186c, W::word, 0);
    add(0x31872, W::byte, 0); add(0x31876, W::byte, 1); add(0x3187c, W::longword, 0x21692);
    add(0x202b8, W::byte, 1);
    const auto palette = memory.read_linear_range(0x410e2, 6);
    if (!palette) return fail("Mode-6 palette is unowned");
    add(0x1ed2e, W::longword, (std::uint32_t{(*palette)[0]} << 24U) | (std::uint32_t{(*palette)[1]} << 16U)
        | (std::uint32_t{(*palette)[2]} << 8U) | (*palette)[3]);
    add(0x1ed32, W::word, (std::uint32_t{(*palette)[4]} << 8U) | (*palette)[5]);
    // $2daa4 fills the same bounded panel as the Research and News views.
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned y = 0; y < 168; ++y)
            for (unsigned x = 0; x < 34; ++x)
                add(graphics.display_base + plane * 0x1f40U + (16U + y) * 40U + 6U + x, W::byte, (*planes)[plane]);
    const auto panel = flush();
    if (!panel.accepted) return fail(panel.error);
    const auto draw = [&](const std::vector<std::uint8_t>& bytes, unsigned width, unsigned height, unsigned x, unsigned y) {
        const auto row = ((width + 3U) / 4U) * 2U;
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned line = 0; line < height; ++line)
                for (unsigned col = 0; col < row; ++col)
                    add(graphics.display_base + plane * 0x1f40U + (y + line) * 40U + x * 2U + col,
                        W::byte, bytes[(plane * height + line) * row + col]);
    };
    draw(*base, 68, 163, 3, 16);
    add(0x2d9d8, W::longword, 0x000c0010); add(0x2d9dc, W::longword, 0x001c000f);
    // $2d9fa snapshots a packed 28-byte by 16-row rectangle for $319e8.
    const auto snapshot = flush();
    if (!snapshot.accepted) return fail(snapshot.error);
    add(0x31876, W::byte, 0);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned y = 0; y < 16; ++y)
            for (unsigned x = 0; x < 28; ++x) {
                const auto byte = next.read_linear_range(graphics.display_base + plane * 0x1f40U + (16U + y) * 40U + 12U + x, 1);
                if (!byte) return fail("Mode-6 snapshot source is unowned");
                add(0x2ccc0U + (plane * 16U + y) * 28U + x, W::byte, (*byte)[0]);
            }
    draw(*heading, 24, 12, 10, 170);
    add(0x410c8, W::word, 24); add(0x410ca, W::word, 0x800c);
    add(0x410cc, W::word, 6); add(0x410ce, W::word, 12);
    const auto applied = next.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    memory = std::move(next);
    out.generation = generation; out.selection_sequence = selection_sequence;
    out.host_event_count = host_event_count; out.stop_before_address = 0x31b46;
    out.accepted = true;
    return out;
}

// Earth City $3249e enters the empty personnel panel. This is the static
// display prefix only. The numeric/text service at $31b66 is still pending.
[[nodiscard]] inline DeuterosAmigaModeSixViewPrefixEon
advance_deuteros_amiga_mode_six_view_prefix(const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaModeSixViewPrefixEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!selection.sequence || selection.branch != DeuterosAmigaTitleHitMapBranch::lower
        || selection.selector_index != 17 || selection.selector_identity != 0x12
        || selection.dispatch_target != 0x3249e || selection.caller_indirect_call_address != 0x2238e
        || !button.eon_applied || button.original_execution_observed || !button.generation
        || button.stop_before_address != 0x22354 || !(button.input_word & 1U)
        || !button.host_event_count || button.generation != graphics.generation
        || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || dispatch.sequence != selection.sequence || dispatch.selector_index != 17 || dispatch.selector_identity != 0x12
        || dispatch.action_target != 0x3249e || dispatch.mode_word != 1 || dispatch.stop_before_address != 0x2238e
        || dispatch.original_action_call_executed || read(memory, 0x22292, 4) != 0x12 || read(memory, 0x2229e, 2) != 17
        || read(memory, 0x212f4, 4) != 0x3249e || read(memory, 0x19d48, 1) != 0
        || read(memory, 0x19d16, 4) != 0x19d84 || read(memory, 0x19d44, 4) != 0x19d84
        || read(memory, 0x19d3c, 4) != 0x19e04 || read(memory, 0x19e06, 1) != 0
        || read(memory, 0x31876, 1) != 0 || read(memory, 0x22d34, 2) == 6
        || read(memory, 0x20a12, 1) != 0 || read(memory, 0x3f752, 1) != 0
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3f808, 14, "3b53372d86d832f4115281f4136a018218626d1d33887250d9a7f6c4bb23b222")
        || !matches(memory, 0x319e8, 0x36, "eb678ae4f882f19540eaef1ff902e3c1fc2f4910ee7baa66db03082a6f80223f")
        || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x3249e, 0x58, "325c0ca8f7c16e4bdf861edd9519f47dbd6ecadaeece5ba0688724a29e6da3ea")
        || !matches(memory, 0x324f6, 0x1d2, "598d3dd84496ea4c72b2fe81bf88a73c9c36d37612591be90a83c1336be08d9d")
        || !matches(memory, 0x31aec, 0x2dc, "47fd92187aa6c4bcbd27256a03f39904fb770b566bd2c1c0ca82162db8a8d3fc")
        || !matches(memory, 0x2daa4, 0x9c, "fad698a1b7931315d7b0adefd35c7c3884860fe4746a80fc4166b0d50791a1ed")
        || !matches(memory, 0x24aa4, 0x1e, "e2bd758dc1a4f92cc3a1ec97d235a2ba00508048f21f7bb256b77df1d7eabd7a")
        || !matches(memory, 0x41170, 0x46, "e80ab60d5c0f7022c6f63b16a13b7bd6cf034e9401544d0ceb4038ca0c7c3056")
        || !matches(memory, 0x410e2, 6, "b951014113f7892e729e8fc6e610f56bbb04ccafc85003c108fdc01d6d83dd88")
        || !matches(memory, 0x4115b, 1, "4bf5122f344554c53bde2ebb8cd2b7e3d1600ad631c385a5d7cce23c7785459a")
        || !matches(memory, 0x2d688, 12, "b3d50eaf8bd12ed6fecf5b03a57afeeca55eec1f63cfe53076a32f6c327ee68f")
        || !matches(memory, 0x2dbd4, 4, "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
        || !matches(memory, 0x1f9d2, 26, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || read(memory, 0x41faa, 4) != 0 || read(memory, 0x41faa + 0x6e * 4, 4) != 0x6f412 - 0x422fa
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351")
        || !matches(memory, 0x4129a, 14, "501046cc040e4711f026f5d0c75796e7300df24e3f7d128c5de9f5ee738f1e1b")
        || !matches(memory, 0x41644, 14, "1f3d7a03c6cf921c06e97d8375fc3cf16098953e177c9481838d7f530154d889"))
        return fail("Mode-6 view prefix lacks its owned Earth City caller or source");
    return draw_deuteros_amiga_mode_six_view(button.generation, selection.sequence,
        button.host_event_count, false, graphics, memory);
}

} // namespace eon

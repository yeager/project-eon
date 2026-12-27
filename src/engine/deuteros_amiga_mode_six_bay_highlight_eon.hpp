#pragma once

#include "engine/deuteros_amiga_mode_six_bay_hit_eon.hpp"

namespace eon {

struct DeuterosAmigaModeSixBayHighlightEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t cursor = 0;
    std::string_view text_key;
};

// $22484 clears the status line and draws selector $ae. Source bytes remain
// separate from their presentation keys.
[[nodiscard]] inline DeuterosAmigaModeSixBayHighlightEon
advance_deuteros_amiga_mode_six_bay_highlight(const DeuterosAmigaModeSixBayHitEon& hit,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaModeSixBayHighlightEon out;
    const bool german = read(memory, 0x1c5da, 2) == 0x0d22;
    const auto source = german ? 0x1d1cbU : 0x1d0d4U;
    const auto size = german ? 23U : 20U;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!hit.accepted || !hit.selector_changed || hit.stop_before_address != 0x22484
        || !hit.generation || hit.generation != graphics.generation || !hit.host_event_count
        || hit.slot < 1 || hit.slot > 4 || read(memory, 0x22292, 4) != 0xae
        || read(memory, 0x2229e, 2) != 54 || read(memory, 0x222a0, 2) != hit.slot
        || (!german && read(memory, 0x1c5da, 2) != 0x0c33) || read(memory, 0x3f752, 1) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x22484, 0x8e, "396d4be76a908b3fa49f665210877d4e3f0ac9a433086dbbee1de715eb84f75d")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3fb96, 14, "4db9ad64c4a64f6be4e169c230e18da896004a17910a7a2ae69c921607e9cf91")
        || !matches(memory, 0x1c7c3, 14, "86e5524f861b09c722b4e7e84b942d3a6841674b636b730a75fefc2d66f2afa3")
        || !matches(memory, 0x1c5de, 2, german
            ? "fe956fbef5dc147704e711849ac4d9ddb6a3d961c60c47411eba96036ec0cf82"
            : "c06353ffd72c215854130a7601d79dbe05057a1f699708f191d43c87e8d78b0a")
        || !matches(memory, source, size + 1U, german
            ? "f2a33ae503a8fea156a8cbfbbf88acdf1bc4947b1f6265b1c79a954884e6a4ee"
            : "60c2144eb10170327e323da35cc5dae5c011ad911b25b98bc44f3c12ef4d8ebf")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return fail("Mode-6 bay highlight lacks owned selection or source");
    const auto column = read(memory, 0x1c7c4, 1), line = read(memory, 0x1c7c5, 1);
    const auto flags = read(memory, 0x3f7be, 2);
    const auto row = memory.read_linear_range(0x3fb96, 14), label = memory.read_linear_range(source, size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    if (!column || !line || !flags || !row || ((*row)[0] & 0x80U) || !label || !font || !fg || !bg
        || *line >= 0x31U || *column + 30U > 0x28U) return fail("Mode-6 bay highlight inputs are unowned");
    const auto offset = *line * 0xa0U + *column;
    if (offset + 7U * 0x28U + 30U > 0x1f40U) return fail("Mode-6 bay highlight exceeds display");
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset) return fail("Mode-6 bay highlight crosses display segment");
    NativeRuntimeEffectBatch effects{"deuteros-mode-six-bay-highlight-" + std::to_string(hit.generation)
        + "-" + std::to_string(hit.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f7be, W::word, *flags | 4U);
    for (unsigned i = 0; i < row->size(); ++i) add(0x3f7deU + i, W::byte, (*row)[i]);
    add(0x1f98c, W::byte, 0); add(0x1f970, W::longword, 0x1f8ec); add(0x1f96c, W::longword, 0x1f964);
    for (unsigned x = 0; x < 30; ++x) {
        if (x < label->size() && ((*label)[x] < 32 || (*label)[x] > 126)) return fail("Mode-6 bay glyph differs");
        for (unsigned y = 0; y < 8; ++y) for (unsigned p = 0; p < 4; ++p) {
            const auto at = cursor + x + y * 0x28U + p * 0x1f40U;
            if (!memory.read_linear_range(at, 1)) return fail("Mode-6 bay pixels are unowned");
            const auto bits = x < label->size() ? (*font)[((*label)[x] - 32U) * 8U + y] : 0U;
            add(at, W::byte, static_cast<std::uint32_t>(((*bg)[p * 2U + 1U] & ~bits) | ((*fg)[p * 2U + 1U] & bits)));
        }
    }
    add(0x1f974, W::longword, cursor + 20U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = hit.generation; out.host_event_count = hit.host_event_count;
    out.cursor = cursor;
    out.text_key = german ? "deuteros.amiga.production.assign-to-production-german"
                          : "deuteros.amiga.production.assign-to-production";
    out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon

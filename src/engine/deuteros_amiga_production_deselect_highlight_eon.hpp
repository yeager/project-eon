#pragma once

#include "engine/deuteros_amiga_production_native_hit_eon.hpp"
#include "engine/deuteros_amiga_research_shuttle_names_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionDeselectHighlightEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t cursor = 0, cursor_after = 0, source_offset = 0, stop_before_address = 0;
    std::string_view text_key;
};

// $22484 clears the 30-character status row and draws the selected label.
// Only the English $ad label is admitted here. The original source remains
// separate from the presentation key.
[[nodiscard]] inline DeuterosAmigaProductionDeselectHighlightEon
advance_deuteros_amiga_production_deselect_highlight(const DeuterosAmigaProductionNativeHitEon& hit,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionDeselectHighlightEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const bool german = read(memory, 0x1c5da, 2) == 0x0d22;
    const bool project = hit.index == 35 && hit.identity >= 0x53 && hit.identity <= 0x56
        && hit.action_target == 0x24e62;
    const bool shuttle = project && hit.identity <= 0x54;
    const auto shuttle_spec = deuteros_research_shuttle_name(hit.identity == 0x53 ? 3U : 4U, german, false);
    const bool orbital = project && hit.identity == 0x56;
    const auto source = shuttle ? shuttle_spec.address : project ? (orbital ? (german ? 0x1cbc2U : 0x1cb5bU)
                                         : (german ? 0x1cba4U : 0x1cb44U)) : (german ? 0x1d1b2U : 0x1d0c3U);
    const auto size = shuttle ? shuttle_spec.size : project ? (orbital ? (german ? 24U : 23U) : (german ? 29U : 22U)) : (german ? 24U : 16U);
    if (!hit.accepted || hit.original_execution_observed || !hit.generation || hit.generation != graphics.generation
        || !hit.host_event_count || !hit.selector_changed
        || (!project && (hit.identity != 173 || hit.index != 60 || hit.action_target != 0x25074))
        || hit.stop_before_address != 0x22484
        || read(memory, 0x22292, 4) != hit.identity || read(memory, 0x2229e, 2) != hit.index
        || (!german && read(memory, 0x1c5da, 2) != 0x0c33) || read(memory, 0x3f752, 1) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x22484, 0x8e, "396d4be76a908b3fa49f665210877d4e3f0ac9a433086dbbee1de715eb84f75d")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3fb96, 14, "4db9ad64c4a64f6be4e169c230e18da896004a17910a7a2ae69c921607e9cf91")
        || !matches(memory, 0x1c7c3, 14, "86e5524f861b09c722b4e7e84b942d3a6841674b636b730a75fefc2d66f2afa3")
        || !matches(memory, 0x1c5dc, 2, german
            ? "c5935935552375e4ef684c88fb65a4d3b33b9fb3e7b4e5899bd1b4b01b2a135f"
            : "d0c112dd7bb8ea30c1b1850f5f9df91d5b81fcad9c053937dd283dcdd1ced464")
        || !matches(memory, source, size + 1U, shuttle ? shuttle_spec.hash : project
            ? (orbital ? (german ? "20532030e4b47d7fdec97ab54839fb734345b3828551b912f862bd4ac483903f"
                                 : "e5ba195083a1834c2389dbdf5ebe20f8c87e54dd071a99781355eec2eb4f6a4d")
                       : (german ? "8e51f1a1f7f3f7bf66b8675f83e9f613f62066496a44d5458de30dbe52e176da"
                                 : "9fd732f6b7b6bb67950faaadd96b942eba0af2c32fab50e1bf1dcb54300d5b8e"))
            : german
            ? "66e91a8b1a5a6d606eb61234de3640ae759b6c85c5a5fd9cb0a4016eb3c160dc"
            : "74851440cdb8ea9ebeb5764cc970bac8db3614b12912d7db5790a4b5e7972d58")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return fail("Production deselect highlight lacks its owned selection or source");
    const auto column = read(memory, 0x1c7c4, 1), line = read(memory, 0x1c7c5, 1);
    const auto flags = read(memory, 0x3f7be, 2);
    const auto row = memory.read_linear_range(0x3fb96, 14), raw_label = memory.read_linear_range(source, size);
    const auto label = shuttle ? deuteros_research_shuttle_glyphs(shuttle_spec, !german,
        hit.identity - 0x50U, memory)
        : raw_label ? std::optional<std::string>{std::string(raw_label->begin(), raw_label->end())} : std::nullopt;
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    if (!column || !line || !flags || !row || ((*row)[0] & 0x80U) || !label || !font || !fg || !bg
        || *line >= 0x31U || *column + 30U > 0x28U)
        return fail("Production deselect highlight inputs are unowned");
    const auto offset = *line * 0xa0U + *column;
    if (offset + 7U * 0x28U + 30U > 0x1f40U) return fail("Production highlight exceeds the display");
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset) return fail("Production highlight crosses the display segment");
    NativeRuntimeEffectBatch effects{"deuteros-production-deselect-highlight-"
        + std::to_string(hit.generation) + "-" + std::to_string(hit.host_event_count), true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f7be, W::word, *flags | 4U);
    for (unsigned i = 0; i < row->size(); ++i) add(0x3f7deU + i, W::byte, (*row)[i]);
    add(0x1f98c, W::byte, 0); add(0x1f970, W::longword, 0x1f8ec); add(0x1f96c, W::longword, 0x1f964);
    for (unsigned x = 0; x < 30; ++x) {
        if (x < label->size() && (static_cast<unsigned char>((*label)[x]) < 0x20U || static_cast<unsigned char>((*label)[x]) > 0x7eU))
            return fail("Production highlight glyph differs");
        for (unsigned y = 0; y < 8; ++y) for (unsigned p = 0; p < 4; ++p) {
            const auto at = cursor + x + y * 0x28U + p * 0x1f40U;
            if (!memory.read_linear_range(at, 1)) return fail("Production highlight pixels are unowned");
            const auto bits = x < label->size() ? (*font)[(static_cast<unsigned char>((*label)[x]) - 0x20U) * 8U + y] : 0U;
            add(at, W::byte, static_cast<std::uint32_t>(((*bg)[p * 2U + 1U] & ~bits) | ((*fg)[p * 2U + 1U] & bits)));
        }
    }
    const auto cursor_after = cursor + static_cast<std::uint32_t>(label->size());
    add(0x1f974, W::longword, cursor_after);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = hit.generation; out.host_event_count = hit.host_event_count;
    out.cursor = cursor; out.cursor_after = cursor_after;
    out.source_offset = shuttle ? (german ? source - 0x6802U : source + 0x5b000U)
        : project ? (orbital ? (german ? 0x163c0U : 0x77b5bU) : (german ? 0x163a2U : 0x77b44U))
                               : (german ? 0x169b0U : 0x780c3U);
    out.text_key = shuttle ? shuttle_spec.key : orbital ? (german ? "deuteros.amiga.research.orbital-factory-section-german"
                                    : "deuteros.amiga.research.orbital-factory-section")
        : project ? (german ? "deuteros.amiga.research.hydrogen-methanol-fuel-german"
                                    : "deuteros.amiga.research.hydrogen-methanol-fuel")
        : german ? "deuteros.amiga.production.send-team-to-bay-german"
        : "deuteros.amiga.production.send-team-to-bay";
    out.stop_before_address = 0x1fbae; out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon

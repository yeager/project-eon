#pragma once

#include "engine/deuteros_amiga_news_bulletins_palette_eon.hpp"
#include "engine/deuteros_amiga_post_planar_selector_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsBulletinsSelectorEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    DeuterosAmigaPostPlanarSelectorEonCheckpoint selector;
};

// Follow the local $3964e -> $210ac -> $20dee -> $20bf2 branch.
// The descriptor service is deliberately not executed here.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsSelectorEonResult
advance_deuteros_amiga_news_bulletins_selector(
    const DeuterosAmigaNewsBulletinsPaletteEonResult& palette,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsSelectorEonResult result;
    if (!palette.accepted || !palette.eon_load_rgb4 || palette.original_execution_observed
        || !palette.selection_sequence || palette.stop_before_address != 0x3964e
        || !graphics.generation || !graphics.library_token || palette.library_token != graphics.library_token
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1be86, 1) != 9 || read(memory, 0x20a0e, 1) != 0
        || !matches(memory, 0x3964e, 0x0e, "d34456d5e55a30f4dca0725944760db4dc5c9ab809cbb6721f2caa117b1732b0")
        || !matches(memory, 0x210ac, 0x28, "94e8a75dd3815a17a1f0bf0ba0ca836847b0cddf24911745b6fa3d2082f10f4f")
        || !matches(memory, 0x21008, 0x38, "6022eb727538d808e4198d4cda994c9e5558cccaf9bca877424c084fac443d57")
        || !matches(memory, 0x21040, 0x0a, "7306348176a7a1e781338abd35380c1a082138db0ab38e10154d0de30450ed44")
        || !matches(memory, 0x20dee, 0x1a, "d65115e7c8c5bd0a5b56292b951b265a41b98756324322372f39345bc926b869")
        || !matches(memory, 0x20bf2, 0x3a, "775b48c1f47cc092ec97e854e51c1d8b8dfc4f26aa2aa581a2d3527a13f1c25c")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")) {
        result.error = "Deuteros News Bulletins selector lacks its owned caller or mode";
        return result;
    }
    // $210c6 overwrites $13122 before the two indirect reads at $20bfa.
    // The preexisting value at $13122 is therefore not the selector input.
    const auto prior_descriptor = read(memory, 0x417a2, 2);
    if (read(memory, 0x21522, 4) != 0x13122 || read(memory, 0x1305c, 2) != 0
        || (prior_descriptor != 0xbd && prior_descriptor != 0xb0)
        || read(memory, 0x1f96c, 4) != 0x1f964) {
        result.error = "Deuteros News Bulletins selector pointer or destination differs";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-bulletins-selector-"
        + std::to_string(graphics.generation) + "-" + std::to_string(palette.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3939e, MemoryTransferElementWidth::byte, 1);
    add(0x20a10, MemoryTransferElementWidth::byte, 0);
    add(0x3f752, MemoryTransferElementWidth::byte, 0);
    add(0x19d1e, MemoryTransferElementWidth::longword, 0);
    add(0x13122, MemoryTransferElementWidth::longword, 0x1305c);
    add(0x222ae, MemoryTransferElementWidth::longword, 0x21522);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    add(0x417a2, MemoryTransferElementWidth::word, 0xbd);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.selection_sequence = palette.selection_sequence;
    result.selector.generation = graphics.generation;
    result.selector.mask_address = 0x1f964;
    result.selector.pointer_address = 0x21522;
    result.selector.word_address = 0x1305c;
    result.selector.saved_word = 0;
    result.selector.descriptor = 0xbd;
    result.selector.d0_word = 0x5c;
    result.selector.eon_selected = true;
    result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon

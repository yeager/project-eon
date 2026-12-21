#pragma once

#include "engine/deuteros_amiga_research_special_palette_eon.hpp"
#include "engine/deuteros_amiga_post_planar_selector_eon.hpp"

namespace eon {

struct DeuterosResearchSpecialSelectorEon {
    bool accepted = false, original_execution_observed = false, display_pending = false;
    std::string error;
    std::uint32_t project = 0, message = 0;
    DeuterosAmigaPostPlanarSelectorEonCheckpoint selector;
};

// $37dd4 calls $210ac. Mode 9 bypasses $359b0; the clear
// $20a0e branch selects a descriptor and stops before $41bb4.
[[nodiscard]] inline DeuterosResearchSpecialSelectorEon
advance_deuteros_research_special_selector(
    const DeuterosResearchSpecialPaletteEon& palette,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchSpecialSelectorEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!palette.accepted || !palette.eon_load_rgb4 || palette.original_execution_observed
        || palette.stop_before_address != 0x37dd4 || (palette.project != 13 && palette.project != 25)
        || palette.message != (palette.project == 13 ? 7U : 3U)
        || palette.display_pending != (palette.project == 25)
        || !graphics.generation || !graphics.library_token || palette.generation != graphics.generation
        || palette.library_token != graphics.library_token || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1be86, 1) != 9 || read(memory, 0x1c168, 2) != palette.message
        || read(memory, 0x202b8, 1) != 1 || read(memory, 0x20a0e, 1) != 0
        || !matches(memory, 0x37dd4, 6, "4cfc4101d6621c1f0880f9bb4e0b4805eae80b1dcb23c3543fba0c0dd869702f")
        || !matches(memory, 0x210ac, 0x28, "94e8a75dd3815a17a1f0bf0ba0ca836847b0cddf24911745b6fa3d2082f10f4f")
        || !matches(memory, 0x21008, 0x38, "6022eb727538d808e4198d4cda994c9e5558cccaf9bca877424c084fac443d57")
        || !matches(memory, 0x21040, 0x0a, "7306348176a7a1e781338abd35380c1a082138db0ab38e10154d0de30450ed44")
        || !matches(memory, 0x20dee, 0x1a, "d65115e7c8c5bd0a5b56292b951b265a41b98756324322372f39345bc926b869")
        || !matches(memory, 0x20bf2, 0x3a, "775b48c1f47cc092ec97e854e51c1d8b8dfc4f26aa2aa581a2d3527a13f1c25c")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5"))
        return reject("Deuteros special Research selector lacks its owned caller or clear branch");
    const auto word = read(memory, 0x1305c, 2);
    if (read(memory, 0x21522, 4) != 0x13122 || !word || !read(memory, 0x417a2, 2))
        return reject("Deuteros special Research selector pointer chain is unowned");
    const auto low = static_cast<std::uint8_t>(*word);
    const std::uint16_t descriptor = low && !(low & 0x40U) ? 0xb0 : 0xbd;
    NativeRuntimeEffectBatch batch{"deuteros-research-special-selector-"
        + std::to_string(graphics.generation) + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // $210c6 replaces the pointer before $20bfC dereferences it.
    add(0x20a10, Width::byte, 0);
    add(0x3f752, Width::byte, 0);
    add(0x19d1e, Width::longword, 0);
    add(0x13122, Width::longword, 0x1305c);
    add(0x222ae, Width::longword, 0x21522);
    add(0x1f96c, Width::longword, 0x1f964);
    add(0x417a2, Width::word, descriptor);
    auto next = memory;
    const auto applied = next.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.project = palette.project; result.message = palette.message;
    result.display_pending = palette.display_pending;
    result.selector.generation = graphics.generation;
    result.selector.mask_address = 0x1f964;
    result.selector.pointer_address = 0x21522;
    result.selector.word_address = 0x1305c;
    result.selector.saved_word = static_cast<std::uint16_t>(*word);
    result.selector.descriptor = descriptor;
    result.selector.d0_word = 0x5c;
    result.selector.eon_selected = true;
    result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon

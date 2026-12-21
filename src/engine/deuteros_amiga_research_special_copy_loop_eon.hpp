#pragma once

#include "engine/deuteros_amiga_research_special_descriptor_eon.hpp"
#include "engine/deuteros_amiga_post_descriptor_copy_loop_eon.hpp"

namespace eon {

// $20c2c reads the saved zero word. All shifts have clear carry, and
// D6=4 and D6=5 skip the helper. The caller resumes at $20c58.
[[nodiscard]] inline DeuterosAmigaPostDescriptorCopyLoopEonResult
advance_deuteros_research_special_copy_loop(
    const DeuterosResearchSpecialSelectorEon& selector,
    const DeuterosAmigaPostPlanarDescriptorEonCheckpoint& descriptor,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaPostDescriptorCopyLoopEonResult result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!selector.accepted || selector.original_execution_observed || (selector.project != 13 && selector.project != 25)
        || !selector.selector.eon_selected || selector.selector.original_execution_observed
        || selector.selector.saved_word != 0 || selector.selector.descriptor != 0xbd
        || !descriptor.eon_decoded || descriptor.original_execution_observed || descriptor.source != 0x76e24
        || descriptor.stop_before_address != 0x20c2c || !graphics.generation
        || selector.selector.generation != graphics.generation || descriptor.generation != graphics.generation
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x4207e, 4) != 0x1fedc
        || read(memory, 0x417a2, 2) != 0xbd || read(memory, 0x1305c, 2) != 0
        || !matches(memory, 0x20c2c, 0x2c, "488e4d5404ebe2c26a3b7a21dbabb443b6d326f809f75045fdda50a721647554")
        || !matches(memory, 0x20a3c, 48, "339dc2dc024722830c6e86462a26d7efeca293ca1f9f7ffec9784870fbd9ae38")
        || !matches(memory, 0x41ad2, 0x52, "9e9b3cee697306856f8dbe7da484f25f59709298770717d7c6c3176a79b889bf")
        || !matches(memory, 0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec"))
        return reject("Deuteros special Research copy loop lacks its owned caller or source table");
    constexpr std::uint32_t source = 0x422faU + 0x1fedcU + 4U + 3U * 12U + 8U * 0x400U;
    std::vector<std::uint8_t> pixels;
    for (std::uint32_t row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x40U, 12);
        if (!bytes) return reject("Deuteros special Research copy source is unowned");
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    if (to_hex(sha256(pixels)) != "1b4de3ac99d1cb410c858dc1c53e70b1228cdcda8d485a623a19a75da0e2ab8b")
        return reject("Deuteros special Research copy source differs");
    NativeRuntimeEffectBatch effects{"deuteros-research-special-copy-loop-"
        + std::to_string(graphics.generation) + "-" + std::to_string(memory.revision()), true, {}};
    for (std::uint32_t iteration = 0; iteration < 12; ++iteration) {
        const auto d6 = 11U - iteration;
        if (d6 == 4 || d6 == 5) continue;
        const auto pair = read(memory, 0x20a3cU + iteration * 4U + 2U, 2);
        if (!pair) return reject("Deuteros special Research copy coordinates are unowned");
        const auto offset = (*pair >> 8U) + (*pair & 0xffU) * 0x28U;
        if (offset + 15U * 0x28U + 3U > 0x1f40U)
            return reject("Deuteros special Research copy exceeds the display");
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = graphics.display_base + offset + row * 0x28U + column + plane * 0x1f40U;
                    if (!memory.read_linear_range(address, 1))
                        return reject("Deuteros special Research copy destination is unowned");
                    effects.effects.push_back({effects.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                        pixels[row * 12U + column * 4U + plane]});
                }
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.checkpoint.generation = graphics.generation;
    result.checkpoint.helper_calls = 10; result.checkpoint.copied_bytes = 1920;
    result.checkpoint.saved_word = 0; result.checkpoint.d5_word = 0;
    result.checkpoint.eon_completed = true; result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon

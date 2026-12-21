#pragma once

#include "engine/deuteros_amiga_post_planar_descriptor_eon.hpp"

namespace eon {

struct DeuterosAmigaPostDescriptorFirstCopyEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0x20c54;
    std::uint16_t saved_word = 0, d5_word = 0, d6_word = 0;
    bool eon_copied = false, original_execution_observed = false;
};

struct DeuterosAmigaPostDescriptorFirstCopyEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostDescriptorFirstCopyEonCheckpoint checkpoint;
};

// The caller peeks the word saved at $20c06, which is the pointer-chain
// word, not the selected descriptor. Its first carry takes the $41ad2 call.
[[nodiscard]] inline DeuterosAmigaPostDescriptorFirstCopyEonResult
advance_deuteros_amiga_post_descriptor_first_copy(
    const DeuterosAmigaPostPlanarSelectorEonCheckpoint& selector,
    const DeuterosAmigaPostPlanarDescriptorEonCheckpoint& descriptor,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaPostDescriptorFirstCopyEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!selector.eon_selected || !descriptor.eon_decoded || !selector.generation
        || selector.generation != descriptor.generation || selector.generation != graphics.generation
        || selector.saved_word != 1 || selector.descriptor != 0xb0
        || descriptor.stop_before_address != 0x20c2c || descriptor.source != 0x74576
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(0x20c2c, 0x2c, "488e4d5404ebe2c26a3b7a21dbabb443b6d326f809f75045fdda50a721647554")
        || !matches(0x20a3c, 48, "339dc2dc024722830c6e86462a26d7efeca293ca1f9f7ffec9784870fbd9ae38")
        || !matches(0x41ad2, 0x52, "9e9b3cee697306856f8dbe7da484f25f59709298770717d7c6c3176a79b889bf")
        || !matches(0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
        || read(0x4207e, 4) != std::optional<std::uint32_t>{0x1fedc}
        || read(0x1f168, 4) != std::optional{graphics.display_base}
        || read(0x20a3c, 4) != std::optional<std::uint32_t>{0x58})
        return reject("Deuteros post-descriptor copy lacks its owned caller or source table");
    const auto source = 0x422faU + 0x1fedcU + 4U;
    const auto destination = graphics.display_base + 0x58U * 0x28U;
    std::vector<std::uint8_t> pixels;
    pixels.reserve(192);
    for (std::uint32_t row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x40U, 12);
        if (!bytes) return reject("Deuteros post-descriptor copy source is unowned");
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    if (to_hex(sha256(pixels)) != "27dc81c8f5c50dd8b0d8c5f97fd14034e4d9d7e9392ad14c2d636b3101c95796")
        return reject("Deuteros post-descriptor copy source differs from the admitted image");
    NativeRuntimeEffectBatch effects{"deuteros-post-descriptor-first-copy-"
        + std::to_string(selector.generation) + deuteros_amiga_execution_suffix(invocation, memory.revision()), true, {}};
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = destination + row * 0x28U + column + plane * 0x1f40U;
                if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                    return reject("Deuteros post-descriptor copy destination is unowned");
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                    pixels[row * 12U + column * 4U + plane]});
            }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = selector.generation;
    result.checkpoint.source = source;
    result.checkpoint.destination = destination;
    result.checkpoint.copied_bytes = 192;
    result.checkpoint.saved_word = selector.saved_word;
    result.checkpoint.d5_word = 0;
    result.checkpoint.d6_word = 11;
    result.checkpoint.eon_copied = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

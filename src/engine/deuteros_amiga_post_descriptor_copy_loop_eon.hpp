#pragma once

#include "engine/deuteros_amiga_post_descriptor_first_copy_eon.hpp"

namespace eon {

struct DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t helper_calls = 0, copied_bytes = 0, stop_before_address = 0x20c58;
    std::uint16_t saved_word = 0, d5_word = 0, d6_word = 0xffff;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaPostDescriptorCopyLoopEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint checkpoint;
};

// Continue the same planar helper through the remaining DBRA iterations.
// The saved pointer word is restored by the caller only after the loop.
[[nodiscard]] inline DeuterosAmigaPostDescriptorCopyLoopEonResult
advance_deuteros_amiga_post_descriptor_copy_loop(
    const DeuterosAmigaPostDescriptorFirstCopyEonCheckpoint& first,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaPostDescriptorCopyLoopEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!first.eon_copied || !first.generation || first.generation != graphics.generation
        || first.stop_before_address != 0x20c54 || first.saved_word != 1
        || first.d5_word != 0 || first.d6_word != 11 || first.source != 0x621da
        || first.destination != graphics.display_base + 0xdc0U || first.copied_bytes != 192
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(0x20c2c, 0x2c, "488e4d5404ebe2c26a3b7a21dbabb443b6d326f809f75045fdda50a721647554")
        || !matches(0x20a3c, 48, "339dc2dc024722830c6e86462a26d7efeca293ca1f9f7ffec9784870fbd9ae38")
        || !matches(0x41ad2, 0x52, "9e9b3cee697306856f8dbe7da484f25f59709298770717d7c6c3176a79b889bf")
        || !matches(0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
        || !matches(0x4207e, 4, "9315b3ee64db032bb47120d31d00c8f815347f9431ec0aaeac4775e814b20b9a"))
        return reject("Deuteros post-descriptor loop lacks its owned caller or source");
    const auto pointer = memory.read_linear_range(0x1f168, 4);
    std::uint32_t base = 0;
    if (pointer) for (const auto byte : *pointer) base = (base << 8U) | byte;
    if (!pointer || base != graphics.display_base)
        return reject("Deuteros post-descriptor loop display pointer changed");
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto source = memory.read_linear_range(first.source + row * 0x40U + column * 4U + plane, 1);
                const auto dest = memory.read_linear_range(first.destination + row * 0x28U + column + plane * 0x1f40U, 1);
                if (!source || !dest || (*source)[0] != (*dest)[0])
                    return reject("Deuteros post-descriptor first copy changed");
            }
    constexpr std::uint32_t source = 0x62e3a;
    std::vector<std::uint8_t> pixels;
    pixels.reserve(192);
    for (std::uint32_t row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x40U, 12);
        if (!bytes) return reject("Deuteros post-descriptor loop source is unowned");
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    if (to_hex(sha256(pixels)) != "a26ea09236802c459a5e836c5464fa177be8e4879f3d38f77c7c9ba8f9ce6c7f")
        return reject("Deuteros post-descriptor loop source changed");
    const auto pairs = memory.read_linear_range(0x20a3c, 48);
    if (!pairs) return reject("Deuteros post-descriptor loop table is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-post-descriptor-copy-loop-"
        + std::to_string(first.generation) + deuteros_amiga_execution_suffix(invocation, memory.revision()), true, {}};
    auto d5 = first.d5_word;
    std::uint32_t calls = 0;
    for (std::uint32_t iteration = 1; iteration < 12; ++iteration) {
        const auto d6 = 11U - iteration;
        const bool carry = (d5 & 1U) != 0;
        d5 >>= 1U;
        if (carry) return reject("Deuteros post-descriptor loop carry is unsupported");
        if (d6 == 4 || d6 == 5) continue;
        ++calls;
        const auto index = iteration * 4U + 2U;
        const auto d1 = (std::uint32_t{(*pairs)[index]} << 8U) | (*pairs)[index + 1U];
        const auto offset = (d1 >> 8U) + (d1 & 0xffU) * 0x28U;
        if (offset + 15U * 0x28U + 3U > 0x1f40U)
            return reject("Deuteros post-descriptor loop exceeds the display");
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = base + offset + row * 0x28U + column + plane * 0x1f40U;
                    if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                        return reject("Deuteros post-descriptor loop destination is unowned");
                    effects.effects.push_back({effects.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                        pixels[row * 12U + column * 4U + plane]});
                }
    }
    if (calls != 9) return reject("Deuteros post-descriptor loop call count changed");
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = first.generation;
    result.checkpoint.helper_calls = calls;
    result.checkpoint.copied_bytes = calls * 192U;
    result.checkpoint.saved_word = first.saved_word;
    result.checkpoint.d5_word = d5;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

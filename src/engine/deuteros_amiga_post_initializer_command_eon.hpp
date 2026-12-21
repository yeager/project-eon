#pragma once

#include "engine/deuteros_amiga_post_descriptors_eon.hpp"
#include "engine/deuteros_amiga_invocation.hpp"

namespace eon {

struct DeuterosAmigaPostInitializerCommandEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stream = 0, position = 0, next_d0 = 0, stop_before_address = 0x20e7a;
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaPostInitializerCommandEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostInitializerCommandEonCheckpoint checkpoint;
};

// $20e18 calls command $f9. The original English workspace and both selected
// language copies contain the same bounded stream at different addresses. Execute its two positions, mask
// selections and eight space glyphs against the owned display.
[[nodiscard]] inline DeuterosAmigaPostInitializerCommandEonResult
advance_deuteros_amiga_post_initializer_command(
    const DeuterosAmigaPostDescriptorsEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaPostInitializerCommandEonResult result;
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
    if (!previous.eon_initialized || !previous.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x20e6a || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(0x20e66, 26, "cc1fbc6e1ad32bfbba90827df243281dbd10a936163356c2d9eb9c1cd62fd6e9")
        || !matches(0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(0x1fa00, 236, "9f3ee558ee309d4f8b5f73ee11ac085fa9d11510c7536180ee515f40b01546ef")
        || !matches(0x1f9d2, 26, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(0x1f9b8, 26, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(0x1fb00, 58, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(0x1fe3c, 24, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
        || !matches(0x1fc22, 122, "14bad66df34c5d4200afe7ba9cef8ac114afaf31d9be133d428c1af727c0fe89")
        || read(0x13006, 2) != std::optional<std::uint32_t>{0}
        || read(0x1f97c, 4) != std::optional<std::uint32_t>{0x1c482}
        || read(0x1f168, 4) != std::optional{graphics.display_base}
        || read(0x1f96c, 4) != std::optional<std::uint32_t>{0x1f964}
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f99c, 4) != std::optional<std::uint32_t>{0x1f46e}
        || read(0x1f9a0, 4) != std::optional<std::uint32_t>{1}
        || !matches(0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches(0x1f8ec, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches(0x1f964, 8, "12a3ae445661ce5dee78d0650d33362dec29c4f82af05e7e57fb595bbbacf0ca"))
        return reject("Deuteros initializer command lacks its owned code, font or display");
    const auto word = read(0x1c674, 2); // $f9 * 2 from the live dispatch base.
    if (!word) return reject("Deuteros initializer command table is unavailable");
    const auto displacement = static_cast<std::int16_t>(*word);
    const auto stream_address = static_cast<std::uint32_t>(0x1c482 + displacement);
    if ((stream_address != 0x1d6b7 || *word != 0x1235)
        && (stream_address != 0x1d7bb || *word != 0x1339)
        && (stream_address != 0x1d807 || *word != 0x1385))
        return reject("Deuteros initializer command stream is outside the selected copy");
    const auto stream = memory.read_linear_range(stream_address, 14);
    if (!stream || to_hex(sha256(*stream)) !=
            "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869"
        || (*stream)[0] != 0x11 || (*stream)[1] != 0 || (*stream)[2] != 0x16
        || (*stream)[5] != 0x12 || (*stream)[6] != 8 || (*stream)[7] != 0x20
        || (*stream)[8] != 0x16 || (*stream)[9] != (*stream)[3] || (*stream)[10] != (*stream)[4]
        || (*stream)[11] != 0x10 || (*stream)[12] != 12 || (*stream)[13] != 0)
        return reject("Deuteros initializer command bytes are unsupported");
    const auto offset = std::uint32_t{(*stream)[4]} * 4U * 0x28U + (*stream)[3];
    const auto position = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset) & 0xffffU);
    if (position < graphics.display_base
        || static_cast<std::uint64_t>(position) + 7U + 7U * 0x28U + 3U * 0x1f40U
            >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count)
        return reject("Deuteros initializer glyphs exceed the owned display");
    NativeRuntimeEffectBatch effects{"deuteros-post-initializer-command-"
        + std::to_string(previous.generation) + deuteros_amiga_execution_suffix(invocation, memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    // The zero glyph, zero first mask and all-one second mask yield zero
    // in the original bitwise combination. The second $16 resets the cursor.
    for (std::uint32_t column = 0; column < 8; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = position + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                    return reject("Deuteros initializer glyph destination is unowned");
                add(address, MemoryTransferElementWidth::byte, 0);
            }
    add(0x1f974, MemoryTransferElementWidth::longword, position);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f94c);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.stream = stream_address;
    result.checkpoint.position = position;
    result.checkpoint.next_d0 = 0xa0;
    result.checkpoint.eon_rendered = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

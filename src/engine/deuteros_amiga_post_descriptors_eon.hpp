#pragma once

#include "engine/deuteros_amiga_descriptor_stream_eon.hpp"

namespace eon {

struct DeuterosAmigaPostDescriptorsEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0x20e6a;
    std::uint16_t lookup_word = 0;
    bool eon_initialized = false, original_execution_observed = false;
};

struct DeuterosAmigaPostDescriptorsEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostDescriptorsEonCheckpoint checkpoint;
};

// After the second direct descriptor, initialize the local command
// workspace. The following $1fb9a call is a separate boundary.
[[nodiscard]] inline DeuterosAmigaPostDescriptorsEonResult
advance_deuteros_amiga_post_descriptors(
    const DeuterosAmigaDescriptorStreamEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaPostDescriptorsEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_decoded || !previous.generation || previous.source_end != 0x78d5b
        || previous.stop_before_address != 0x41e40
        || !matches(0x4051e, 12, "deac06624713fcda2375d3be2e98a25fbbea09824ab5cb183f6bd1ac8fe0cd67")
        || !matches(0x20e18, 0x52, "6de68afbef20846f036e9a3a886a275306820fa0c4081fdba060f7d1499a8992")
        || !matches(0x19646, 2, "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
        || !memory.read_linear_range(0x222ae, 4))
        return reject("Deuteros post-descriptor initializer lacks its owned code or lookup");
    const auto lookup = memory.read_linear_range(0x19646, 2);
    if (!lookup) return reject("Deuteros initializer lookup is unavailable");
    const auto word = static_cast<std::uint16_t>((std::uint16_t{(*lookup)[0]} << 8U) | (*lookup)[1]);
    NativeRuntimeEffectBatch effects{"deuteros-post-descriptors-init-"
        + std::to_string(previous.generation), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x222ae, MemoryTransferElementWidth::longword, 0x2151a);
    add(0x13006, MemoryTransferElementWidth::word, 0);
    add(0x13052, MemoryTransferElementWidth::longword, 0x13050);
    add(0x1301a, MemoryTransferElementWidth::longword, 0x13008);
    add(0x13036, MemoryTransferElementWidth::longword, 0x13024);
    add(0x13126, MemoryTransferElementWidth::word, word);
    add(0x1304c, MemoryTransferElementWidth::longword, 0x1303a);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.lookup_word = word;
    result.checkpoint.eon_initialized = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

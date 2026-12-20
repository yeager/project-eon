#pragma once

#include "engine/deuteros_amiga_repeated_title_pass_eon.hpp"

namespace eon {

struct DeuterosAmigaRepeatedInitializerEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t return_address = 0x20d04, stop_before_address = 0x20e6a;
    bool eon_initialized = false, original_execution_observed = false;
};

struct DeuterosAmigaRepeatedInitializerEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaRepeatedInitializerEonCheckpoint checkpoint;
};

// The second initializer has a different caller and return frame. Execute
// only its deterministic prefix and stop before the command service.
[[nodiscard]] inline DeuterosAmigaRepeatedInitializerEonResult
advance_deuteros_amiga_repeated_initializer(
    const DeuterosAmigaRepeatedTitlePassEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaRepeatedInitializerEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_completed || !previous.generation || previous.stop_before_address != 0x40536
        || previous.helper_calls != 8 || previous.d5_word != 0xf8 || previous.d6_word != 0xffff
        || !matches(0x40536, 8, "c29b9517c03cb3511150d65e7ad3785aae24ec36cacf2e1901aa233c5c9e8de0")
        || !matches(0x20cfe, 6, "55cd6e6c47f0da951f9106ee407f016b66a2960ca6a7c5b32733f366cf25c49c")
        || !matches(0x20e18, 0x52, "6de68afbef20846f036e9a3a886a275306820fa0c4081fdba060f7d1499a8992")
        || !matches(0x19646, 2, "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7"))
        return reject("Deuteros repeated initializer lacks its owned caller or lookup");
    const auto lookup = memory.read_linear_range(0x19646, 2);
    if (!lookup) return reject("Deuteros repeated initializer lookup is unowned");
    const auto word = (std::uint32_t{(*lookup)[0]} << 8U) | (*lookup)[1];
    NativeRuntimeEffectBatch effects{"deuteros-repeated-initializer-"
        + std::to_string(previous.generation), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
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
    result.checkpoint.eon_initialized = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

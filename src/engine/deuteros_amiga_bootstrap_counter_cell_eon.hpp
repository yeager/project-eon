#pragma once

#include "data/deuteros_amiga_loader.hpp"
#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct DeuterosAmigaBootstrapCounterCellEonResult {
    bool accepted = false;
    std::string error;
    std::uint8_t seeded_byte_mask = 0;
};

// Preserve the resident bootstrap cell across Eon's separate title memory.
// The boot image covers $12fe4 before the title load starts at $13000.
// Already-owned bytes take precedence, including earlier modeled writes.
// This policy is not evidence of an original execution or an OS return.
[[nodiscard]] inline DeuterosAmigaBootstrapCounterCellEonResult
preserve_deuteros_amiga_bootstrap_counter_cell(
    const AmigaLoadStage& stage, const std::span<const std::uint8_t> image,
    const std::uint64_t generation, NativeRuntimeMemory& memory) {
    DeuterosAmigaBootstrapCounterCellEonResult result;
    constexpr std::uint32_t cell = 0x12fe4;
    if (!generation || stage.destination != 0x12800 || stage.disk_offset != 0x2c00
        || stage.length != 0x1600 || image.size() != stage.length
        || to_hex(sha256(image)) !=
            "c3f7061b5bd1a9a762b8fff509b8406d51133775d6685c9fe1d66415c4507364") {
        result.error = "Deuteros bootstrap counter cell lacks its verified load";
        return result;
    }
    NativeRuntimeEffectBatch batch{"deuteros-bootstrap-counter-cell-" + std::to_string(generation),
        true, {}};
    for (std::uint32_t i = 0; i < 4; ++i) {
        const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, cell + i};
        if (memory.read_byte(location)) continue;
        result.seeded_byte_mask |= static_cast<std::uint8_t>(1U << i);
        batch.effects.push_back({batch.effects.size() + 1, location, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, image[cell - stage.destination + i]});
    }
    if (!batch.effects.empty()) {
        const auto applied = memory.apply(batch);
        if (!applied.accepted) {
            result.seeded_byte_mask = 0;
            result.error = applied.error;
            return result;
        }
    }
    result.accepted = true;
    return result;
}

} // namespace eon

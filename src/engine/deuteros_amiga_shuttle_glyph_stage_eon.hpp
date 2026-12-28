#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"
#include <cstdint>
#include <optional>
#include <string>

namespace eon {

// $41a30/$41b24 stages a glyph before the separate shift and display copy.
// The caller supplies the word at $30244 after the prefix has been resolved.
[[nodiscard]] inline bool stage_deuteros_shuttle_glyph_eon(
    NativeRuntimeMemory& memory, std::uint16_t glyph, const std::string& identity) {
    if (glyph > 2 || identity.empty()) return false;
    const auto entry = memory.read_linear_range(0x41f32, 8);
    const auto setup = memory.read_linear_range(0x41a30, 0x38);
    const auto copy = memory.read_linear_range(0x41b24, 0x2a);
    const auto pointer = memory.read_linear_range(0x420a6, 4);
    const auto source = memory.read_linear_range(0x69674, 0x120);
    const auto matches = [](const auto& data, const char* hash) {
        return data && to_hex(sha256(*data)) == hash;
    };
    if (!matches(entry, "422d202090e09cf185001f759fd1856ef31a96dc485d8e70605c14f5f03c77a0")
        || !matches(setup, "8aa6455edf9a46ed5d18c2a024915d646e4c6435947be4e62009da18e7b93842")
        || !matches(copy, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
        || !matches(pointer, "5276f0be25d024d0e67e7637b0819dd01d630f6a6984fde4414672becef36db2")
        || !matches(source, "94e435f04592e471304210f705df638b848796becdee17c47d79d7c1da4abae9"))
        return false;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    for (unsigned row = 0; row < 12; ++row)
        for (unsigned col = 0; col < 2; ++col)
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto at = 0x256c0U + plane * 0x1f40U + row * 0x28U + col;
                const auto value = (*source)[glyph * 8U + row * 0x18U + col * 4U + plane];
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, at},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
            }
    return memory.apply(batch).accepted;
}

} // namespace eon

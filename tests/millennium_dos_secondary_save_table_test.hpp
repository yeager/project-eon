#pragma once

#include "engine/millennium_dos_save_secondary_table.hpp"
#include <algorithm>
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_secondary_save_table(std::span<const std::uint8_t> game,
    const MillenniumDosSaveSession& save) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"secondary-save-table-fixture", true, {}};
    const auto put = [&](unsigned offset, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned at = 0xc8a9; at < 0xc8ce; ++at) put(at, game[at - 0x100U]);
    for (unsigned i = 0; i < 38; ++i) {
        const unsigned at = 0x212bU + i * 4U, row = 0x5dd2U + i * 0x0cU;
        const auto bytes = save.serialized_bytes();
        put(row, bytes[at]); put(row + 1U, bytes[at + 1U]);
        put(row + 6U, bytes[at + 2U]); put(row + 8U, bytes[at + 3U]);
    }
    assert(!capture_millennium_dos_secondary_save_table(memory, 0x3000, game));
    assert(memory.apply(seed).accepted);
    auto table = capture_millennium_dos_secondary_save_table(memory, 0x3000, game);
    assert(table);
    const auto projected = project_millennium_dos_secondary_save_table(save, *table);
    assert(std::equal(projected.begin(), projected.end(), save.serialized_bytes().begin()));
    assert(!capture_millennium_dos_secondary_save_table(memory, 0x3001, game));
    (*table)[37] = {0x1234, 0x56, 0x78};
    const auto changed = project_millennium_dos_secondary_save_table(save, *table);
    assert(changed[0x21bf] == 0x34 && changed[0x21c0] == 0x12
        && changed[0x21c1] == 0x56 && changed[0x21c2] == 0x78);
}
} // namespace eon::test

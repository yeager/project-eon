#pragma once

#include "engine/millennium_dos_save_direct_blocks.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_direct_blocks(std::span<const std::uint8_t> game,
    const MillenniumDosSaveSession& save) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"direct-save-fixture", true, {}};
    const auto put = [&](unsigned offset, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0xc83cU, 0x16U}, {0xc8ceU, 0x24U}})
        for (unsigned j = 0; j < size; ++j) put(start + j, game[start + j - 0x100U]);
    for (const auto block : millennium_dos_save_direct_blocks)
        for (unsigned j = 0; j < block.size; ++j)
            put(block.runtime_offset + j, save.serialized_bytes()[block.file_offset + j]);
    assert(!capture_millennium_dos_save_direct_blocks(memory, 0x3000, game));
    assert(memory.apply(seed).accepted);
    auto blocks = capture_millennium_dos_save_direct_blocks(memory, 0x3000, game);
    assert(blocks);
    const auto projected = project_millennium_dos_save_direct_blocks(save, *blocks);
    assert(projected && std::equal(projected->begin(), projected->end(), save.serialized_bytes().begin()));
    (*blocks)[1][0] ^= 0xff;
    const auto changed = project_millennium_dos_save_direct_blocks(save, *blocks);
    assert(changed && (*changed)[0x2094] == (*blocks)[1][0]);
    (*blocks)[0].pop_back();
    assert(!project_millennium_dos_save_direct_blocks(save, *blocks));
}
} // namespace eon::test

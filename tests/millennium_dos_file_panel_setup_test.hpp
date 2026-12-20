#pragma once

#include "engine/millennium_dos_file_panel_setup.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_setup(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-setup-fixture", true, {}};
    for (unsigned at = 0x741d; at < 0x742b; ++at)
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            game[at - 0x100U]});
    assert(memory.apply(seed).accepted);
    const auto checksum = memory.checksum();
    const auto call = begin_millennium_dos_file_panel_setup(memory, 0x3000, game);
    assert(call && call->instruction == 0x7425 && call->target == 0x4d2c && call->ax == 0x22);
    assert(!resume_millennium_dos_file_panel_setup(memory, 0x3000, game, 0x7425, 0xc980, 0x7428, 0));
    assert(!resume_millennium_dos_file_panel_setup(memory, 0x3000, game, 0x7425, 0x4d2c, 0x742b, 0));
    const auto next = resume_millennium_dos_file_panel_setup(memory, 0x3000, game,
        0x7425, 0x4d2c, 0x7428, 0x1234);
    assert(next && next->instruction == 0x7428 && next->target == 0xc980 && next->ax == 0x1234);
    assert(memory.checksum() == checksum);
    NativeRuntimeEffectBatch corrupt{"file-panel-setup-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x7423},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
        static_cast<std::uint8_t>(game[0x7323] ^ 1U)}}};
    assert(memory.apply(corrupt).accepted);
    assert(!begin_millennium_dos_file_panel_setup(memory, 0x3000, game));
}
} // namespace eon::test

#pragma once

#include "engine/millennium_dos_file_panel_scan.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_scan(std::span<const std::uint8_t> game) {
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-scan-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xc9a7U, 0x26U}, {0x053aU, 0x20U}, {0xc60cU, 0x34U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x011f, 7); put(0xda00, 0); put(0xda01, 0);
    assert(memory.apply(seed).accepted);
    assert(!begin_millennium_dos_file_panel_scan(game, memory, cs, 0xc9a9, 0x06cf, 0xc9af));
    const auto request = begin_millennium_dos_file_panel_scan(game, memory, cs, 0xc9a9, 0x06cf, 0xc9ac);
    assert(request && request->target == 0x053a && request->dx == 0xc60c && request->slot == 1);
    const auto read = complete_millennium_dos_file_panel_scan_open(memory, cs, game, *request, 5, false);
    assert(read && read->target == 0x0574 && read->dx == 0xc56c && read->cx == 26);
    assert(memory.read_dos_owned_byte(cs, 0xda00) == 5);
    const auto missing = complete_millennium_dos_file_panel_scan_open(memory, cs, game, *request, 2, true);
    assert(missing && missing->instruction == 0xc9d9 && !missing->target);
}
} // namespace eon::test

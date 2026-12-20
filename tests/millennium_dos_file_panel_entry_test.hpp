#pragma once

#include "engine/millennium_dos_file_panel_entry.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_entry(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0x2fe7U, 8U}, {0x7415U, 0x40U},
            {0x76cfU, 0x21U}, {0x3207U, 0x60U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, game[start + i - 0x100U]);
    put(0xa19e, 0); put(0xa19f, 0); put(0xda3a, 0);
    put(0x75a9, 0x35); put(0xda13, 5); put(0x75aa, 0x15); put(0x75ab, 0x74);
    for (unsigned at = 0x740f; at < 0x7413; ++at) put(at, 0);
    put(0x75a6, 0x0f); put(0x75a7, 0x30); put(0x75a8, 7);
    put(0x75ac, 0x34); put(0x75ad, 0x12); put(0x75ae, 3);
    assert(memory.apply(seed).accepted);
    const auto initial = memory.checksum();
    assert(!enter_millennium_dos_file_panel(memory, 0x3000, game, false));
    const auto entry = enter_millennium_dos_file_panel(memory, 0x3000, game, true);
    assert(entry && entry->instruction == 0x741f && entry->target == 0xd0c9);
    assert(!activate_millennium_dos_file_panel(memory, 0x3000, game, false));
    assert(memory.checksum() == initial);
    const auto panel = activate_millennium_dos_file_panel(memory, 0x3000, game, true);
    assert(panel && panel->instruction == 0x744d && panel->target == 0x9fa);
    for (const auto& [at, value] : {std::pair{0x740fU, 3U}, {0x7410U, 0x34U},
            {0x7411U, 0x12U}, {0x7412U, 7U}, {0x75a6U, 7U}, {0x75a7U, 0x32U},
            {0x75a8U, 12U}, {0x75aeU, 0U}})
        assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(at)) == value);
    assert(resume_millennium_dos_file_panel_mouse_wait(1).instruction == 0x744d);
    assert(resume_millennium_dos_file_panel_mouse_wait(2).instruction == 0x7454);
    assert(resume_millennium_dos_file_panel_mouse_wait(0).target == 0);
}
} // namespace eon::test

#pragma once

#include "engine/millennium_dos_file_panel_input.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_input(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-input-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0x7415U, 0x40U}, {0x3207U, 0x60U},
            {0x76cfU, 0x21U}, {0x09faU, 0x2aU}, {0xca37U, 1U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, game[start + i - 0x100U]);
    for (unsigned at = 0x740f; at <= 0x7412; ++at) put(at, 0);
    put(0x75a6, 0x0f); put(0x75a7, 0x30); put(0x75a8, 7);
    put(0x75aa, 0x15); put(0x75ab, 0x74);
    put(0x75ac, 0x34); put(0x75ad, 0x12); put(0x75ae, 3);
    put(0x07d9, 1); put(0x07f9, 0);
    for (unsigned at = 0x07da; at <= 0x07e1; ++at) put(at, 0);
    assert(memory.apply(seed).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior{};
    prior.generation = 1; prior.eon_owned = true; prior.map_navigation = true;
    prior.cx = 0x7415; prior.game_segment = 0x3000; prior.next_instruction = 0xca37;
    prior.si = 0xc652;
    const auto initial = memory.checksum();
    auto bad = prior; bad.original_execution_observed = true;
    assert(!finish_millennium_dos_file_panel_list(memory, game, bad));
    assert(memory.checksum() == initial);
    const auto active = finish_millennium_dos_file_panel_list(memory, game, prior);
    assert(active && active->instruction == 0x744d && active->target == 0x09fa);
    assert(memory.read_dos_owned_byte(0x3000, 0x75a8) == 12);
    const auto before_poll = memory.checksum();
    assert(!poll_millennium_dos_file_panel_mouse(memory, game, *active, std::nullopt));
    assert(memory.checksum() == before_poll);
    const auto held = poll_millennium_dos_file_panel_mouse(memory, game, *active,
        MillenniumDosMouseState{80, 40, 1});
    assert(held && held->instruction == 0x744d && held->target == 0x09fa);
    assert(memory.read_dos_owned_byte(0x3000, 0x07de) == 80);
    const auto released = poll_millennium_dos_file_panel_mouse(memory, game, *held,
        MillenniumDosMouseState{88, 42, 0});
    assert(released && released->instruction == 0x7454);
    const auto returned = return_millennium_dos_file_panel_input(memory, game, *released);
    assert(returned && returned->instruction == 0x76e9 && returned->target == 0x0b76);
    assert(!return_millennium_dos_file_panel_input(memory, game, *active));
}
} // namespace eon::test

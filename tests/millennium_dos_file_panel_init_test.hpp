#pragma once

#include "engine/millennium_dos_file_panel_init.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_init(std::span<const std::uint8_t> game) {
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-init-fixture", true, {}};
    for (const auto& [start, count] : {std::pair{0x7428U, 3U}, {0xc980U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            seed.effects.push_back({seed.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, start + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[start - 0x100U + i]});
    assert(memory.apply(seed).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.cx = 0x7415; prior.next_instruction = 0x7428;
    const auto checksum = memory.checksum();
    const auto init = begin_millennium_dos_file_panel_init(game, memory, prior);
    assert(init.accepted && init.instruction == 0xc989 && init.target == 0x4d36
        && init.ax == 0x23 && init.ds == cs && init.es == cs);
    auto wrong = prior; wrong.next_target = 0xc980;
    assert(!begin_millennium_dos_file_panel_init(game, memory, wrong).accepted);
    assert(memory.checksum() == checksum);
    auto next = resume_millennium_dos_file_panel_init(game, memory, cs, 0xc989, 0x4d36, 0xc98c);
    assert(next.accepted && next.instruction == 0xc98f && next.ax == 0x27 && next.target == 0x4d36);
    next = resume_millennium_dos_file_panel_init(game, memory, cs, 0xc98f, 0x4d36, 0xc992);
    assert(next.accepted && next.instruction == 0xc995 && next.ax == 0x12e && next.target == 0x0666);
    assert(!resume_millennium_dos_file_panel_init(game, memory, cs, 0xc995, 0x0666, 0xc998).accepted);
    seed = {"file-panel-init-policy", true, {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x0121},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(seed).accepted);
    next = resume_millennium_dos_file_panel_init(game, memory, cs, 0xc995, 0x0666, 0xc998);
    assert(next.accepted && next.instruction == 0xc9a4 && next.ax == 0x184);
    assert(!resume_millennium_dos_file_panel_init(game, memory, cs, 0xc989, 0x4d36, 0xc992).accepted);
}
} // namespace eon::test

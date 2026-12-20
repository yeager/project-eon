#pragma once

#include "engine/millennium_dos_file_panel_outline.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_outline(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-outline-fixture", true, {}};
    constexpr std::uint16_t cs = 0x4000;
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x4d33U, 0x30U}, {0x4e4fU, 0x27U},
             {0x4e17U, 0x38U}, {0x06cfU, 0x0cU}, {0x0131U, 13U}, {0x4b1aU, 12U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    assert(memory.apply(seed).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.cx = 0x7415; prior.next_instruction = 0x4d33; prior.ax = 0x22;
    const auto checksum = memory.checksum();
    const auto next = prepare_millennium_dos_file_panel_outline(game, prior, memory);
    assert(next.accepted && next.checkpoint.si == 0x4b1a && next.checkpoint.ax == 15
        && next.checkpoint.next_instruction == 0x4d53 && next.checkpoint.next_target == 0x06cf);
    auto wrong = prior; wrong.cx = 0x7414;
    assert(!prepare_millennium_dos_file_panel_outline(game, wrong, memory).accepted);
    assert(memory.checksum() == checksum);
    seed = {"file-panel-outline-corrupt", true, {}};
    put(0x4b1a, 0);
    assert(memory.apply(seed).accepted);
    assert(!prepare_millennium_dos_file_panel_outline(game, prior, memory).accepted);
}

inline void check_millennium_dos_file_panel_geometry(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-geometry-fixture", true, {}};
    constexpr std::uint16_t cs = 0x4000;
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x4d53U, 0x23U}, {0x4e4fU, 0x27U},
             {0x0b1bU, 0x20U}, {0x4b1aU, 12U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x011f, 15);
    assert(memory.apply(seed).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.cx = 0x7415; prior.si = 0x4b1a; prior.ax = 15;
    prior.next_instruction = 0x4d53; prior.next_target = 0x06cf;
    const auto geometry = prepare_millennium_dos_file_panel_geometry(game, prior, memory);
    assert(geometry.accepted && geometry.return_instruction == 0x4d5f && geometry.resume_target == 0x4e17);
    assert((geometry.mouse_requests[0] == std::array<std::uint16_t, 3>{8, 38, 100}));
    assert((geometry.mouse_requests[1] == std::array<std::uint16_t, 3>{7, 16, 616}));
    auto wrong = prior; wrong.ax = 14;
    assert(!prepare_millennium_dos_file_panel_geometry(game, wrong, memory).accepted);
    assert(memory.apply(geometry.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x07e4) == 0x68);
    assert(memory.read_dos_owned_byte(cs, 0x07e5) == 0x02);
}
} // namespace eon::test

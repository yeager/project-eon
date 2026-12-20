#pragma once

#include "engine/millennium_dos_file_panel_graphics.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_graphics(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-graphics-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0x741dU, 5U}, {0xd0c9U, 0x3bU},
            {0x0124U, 13U}, {0xcfd4U, 9U}, {0xcf8fU, 0x10U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, game[start + i - 0x100U]);
    put(0x0121, 1); put(0xd0c7, 0x55); put(0xd0c8, 0xaa);
    assert(memory.apply(seed).accepted);
    const auto skipped = begin_millennium_dos_file_panel_graphics(memory, 0x3000, game);
    using Phase = MillenniumDosFilePanelGraphicsPhase;
    assert(skipped && skipped->phase == Phase::returned && skipped->instruction == 0x7422);
    assert(memory.read_dos_owned_byte(0x3000, 0xd0c7) == 0);
    assert(memory.read_dos_owned_byte(0x3000, 0xd0c8) == 0);
    NativeRuntimeEffectBatch enable{"file-panel-graphics-enable", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x0121},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(enable).accepted);
    const auto video = begin_millennium_dos_file_panel_graphics(memory, 0x3000, game);
    assert(video && video->phase == Phase::video_interrupt && video->instruction == 0x0129
        && video->target == 0x91 && video->ax == 0x13);
    assert(!resume_millennium_dos_file_panel_graphics(memory, 0x3000, game, Phase::video_interrupt, 0x0129, 0x95));
    const auto sound = resume_millennium_dos_file_panel_graphics(
        memory, 0x3000, game, Phase::video_interrupt, 0x0129, 0x91);
    assert(sound && sound->phase == Phase::sound_interrupt && sound->instruction == 0xcf98
        && sound->target == 0x95 && sound->ax == 0x10);
    const auto returned = resume_millennium_dos_file_panel_graphics(
        memory, 0x3000, game, Phase::sound_interrupt, 0xcf98, 0x95);
    assert(returned && returned->phase == Phase::returned && returned->instruction == 0x7422);
}
} // namespace eon::test

#pragma once

#include "engine/millennium_dos_file_panel_toggle.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_toggle(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"file-panel-toggle-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xca37U, 1U}, {0x741dU, 0x38U},
             {0x76cfU, 0x21U}, {0x09faU, 0x2aU}, {0x3207U, 8U}, {0x74abU, 0x16U}, {0x0666U, 28U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start + i - 0x100U]);
    put(0x75aa, 0xab); put(0x75ab, 0x74); put(0x75a6, 7); put(0x75a7, 0x32);
    put(0x75a8, 12); put(0x75ae, 0); put(0x75a9, 0x8d); put(0xda13, 0);
    put(0x07d8, 0); put(0x0121, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior{};
    prior.generation = 1; prior.game_segment = 0x3000; prior.eon_owned = true;
    prior.next_instruction = 0x76e8; prior.next_target = 0x74ab; prior.cx = 0x74ab;
    auto invalid = prior; invalid.next_target = 0x74c1;
    const auto initial = memory.checksum();
    assert(!begin_millennium_dos_file_panel_video_toggle(game, memory, invalid).accepted);
    const auto enabled = begin_millennium_dos_file_panel_video_toggle(game, memory, prior);
    assert(enabled.accepted && enabled.checkpoint.next_instruction == 0x74be
        && enabled.checkpoint.next_target == 0x0666 && enabled.checkpoint.ax == 0x185);
    assert(memory.checksum() == initial && memory.apply(enabled.effects).accepted);
    assert(memory.read_dos_owned_byte(0x3000, 0x0121) == 1);
    assert(!finish_millennium_dos_file_panel_video_toggle(game, memory, enabled.checkpoint, 0x184).accepted);
    const auto returned = finish_millennium_dos_file_panel_video_toggle(game, memory, enabled.checkpoint, 0x185);
    assert(returned.accepted && returned.checkpoint.next_instruction == 0x76e9
        && returned.checkpoint.next_target == 0x0b76);
    const auto disabled = begin_millennium_dos_file_panel_video_toggle(game, memory, prior);
    assert(disabled.accepted && disabled.checkpoint.ax == 0x184);
    assert(memory.apply(disabled.effects).accepted && memory.read_dos_owned_byte(0x3000, 0x0121) == 0);
}
} // namespace eon::test

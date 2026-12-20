#pragma once

#include "engine/millennium_dos_file_panel_status_return.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_cursor_return(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-cursor-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xca37U, 1U}, {0x741dU, 0x38U},
             {0x76cfU, 0x21U}, {0x09faU, 0x2aU}, {0xd3d5U, 6U},
             {0x7601U, 0x19U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}, {0x75afU, 2U},
             {0x7bcbU, 0x2fU}, {0xa337U, 0x0aU}, {0xa370U, 7U}, {0xa386U, 9U},
             {0x0f05U, 7U}, {0xd3dbU, 0x31U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start + i - 0x100U]);
    put(0xda1e, 0); put(0x75aa, 0x15); put(0x75ab, 0x74);
    put(0x75a6, 0x07); put(0x75a7, 0x32); put(0x75a8, 12); put(0x75ae, 0);
    put(0x07d8, 0); put(0x07d9, 1); put(0x07f9, 0);
    for (const unsigned at : {0xda1dU, 0xda03U, 0xa1a0U, 0xda30U, 0x40f7U, 0x40f8U})
        put(at, 0);
    assert(memory.apply(seed).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior{};
    prior.generation = 1; prior.game_segment = 0x3000; prior.eon_owned = true;
    prior.map_navigation = true; prior.cx = 0x7415;
    prior.next_instruction = 0x76e9; prior.next_target = 0x0b76;
    const auto initial = memory.checksum();
    assert(!advance_millennium_dos_file_panel_cursor_wait(game, memory, prior, std::nullopt));
    const auto held = advance_millennium_dos_file_panel_cursor_wait(game, memory, prior,
        MillenniumDosMouseState{80, 40, 2});
    assert(held && held->next_instruction == 0x76e9);
    const auto released = advance_millennium_dos_file_panel_cursor_wait(game, memory, *held,
        MillenniumDosMouseState{80, 40, 0});
    assert(released && released->next_instruction == 0x76ec && released->next_target == 0x0bdf);
    assert(!finish_millennium_dos_file_panel_cursor_return(game, memory, *released));
    auto returned = *released; returned.next_instruction = 0x76ef; returned.next_target = 0;
    assert(!finish_millennium_dos_file_panel_cursor_return(game, memory, returned));
    assert(memory.checksum() == initial);
    // The existing cursor renderer owns the show between $76ec and $76ef.
    // This fixture supplies its visible-state result without simulating VGA.
    NativeRuntimeEffectBatch visible{"file-panel-cursor-visible-fixture", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x07d8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(visible).accepted);
    const auto complete = finish_millennium_dos_file_panel_cursor_return(game, memory, returned);
    assert(complete && !complete->map_navigation && complete->next_instruction == 0xd3d8
        && complete->next_target == 0x7bcb);
    const auto status = advance_millennium_dos_file_panel_status_return(game, memory, *complete);
    assert(status.accepted && status.checkpoint.next_instruction == 0xd3db
        && status.checkpoint.next_target == 0x0f05);
    assert(memory.apply(status.effects).accepted);
    const auto console = advance_millennium_dos_console_poll(game, status.checkpoint, memory, std::nullopt);
    assert(console.accepted && console.checkpoint.next_instruction == 0xd3d2
        && console.checkpoint.next_target == 0x0ebb);
    // Later $d3d8 iterations retain the panel list while hover and CX
    // change. The status updater does not require the old callback or cursor.
    NativeRuntimeEffectBatch hover{"file-panel-later-hover-fixture", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x75aa},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0},
        {2, {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x07d8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(hover).accepted);
    auto later = *complete; later.cx = 0x74ab;
    const auto later_status = advance_millennium_dos_file_panel_status_return(game, memory, later);
    assert(later_status.accepted && later_status.checkpoint.next_instruction == 0xd3db);
    auto detached = *complete; detached.next_target = 0x7bcc;
    assert(!advance_millennium_dos_file_panel_status_return(game, memory, detached).accepted);
    returned.cx = 0x7416;
    assert(!finish_millennium_dos_file_panel_cursor_return(game, memory, returned));
}
} // namespace eon::test

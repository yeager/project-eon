#pragma once

#include "engine/millennium_dos_file_panel_screen_save.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_screen_save(std::span<const std::uint8_t> game) {
    constexpr std::uint16_t segment = 0x4000, buffer = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-screen-fixture", true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U, at, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, segment, at}, value);
    };
    for (const auto& [start, count] : {std::pair{0x7422U, 9U}, {0x4d2cU, 10U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            dos(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    dos(0x0107, 0); dos(0x0108, 0xa0); dos(0x010a, 0); dos(0x010b, 0);
    dos(0x010c, 0); dos(0x010d, 0x70); dos(0xda05, 4); dos(0x07d8, 0);
    assert(memory.apply(seed).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = segment; sequence.map_navigation = true;
    sequence.cx = 0x7415; sequence.next_instruction = 0x7425; sequence.next_target = 0x4d2c;
    sequence.ax = 0x22;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_graphics_controller_known_mask = 1U << 5U;
    assert(!save_millennium_dos_file_panel_ega_screen(game, memory, vga, sequence).accepted);
    seed = {"file-panel-screen-planes", true, {}};
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 0x2f80U; ++i)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b40U + i},
                static_cast<std::uint8_t>(plane * 41U + i));
    assert(memory.apply(seed).accepted);
    auto wrong = sequence; wrong.ax = 0x21;
    assert(!save_millennium_dos_file_panel_ega_screen(game, memory, vga, wrong).accepted);
    wrong = sequence; ++wrong.generation;
    assert(!save_millennium_dos_file_panel_ega_screen(game, memory, vga, wrong).accepted);
    const auto saved = save_millennium_dos_file_panel_ega_screen(game, memory, vga, sequence);
    assert(saved.accepted && saved.next_instruction == 0x4d33 && saved.effects.effects.size() == 0xbe00U);
    assert(memory.apply(saved.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (const unsigned i : {0U, 1U, 0x2f7fU})
            assert(memory.read_dos_owned_byte(buffer, static_cast<std::uint16_t>(plane * 0x2f80U + i))
                == static_cast<std::uint8_t>(plane * 41U + i));
}
} // namespace eon::test

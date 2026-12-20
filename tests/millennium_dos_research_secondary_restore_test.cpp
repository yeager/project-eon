#include "engine/millennium_dos_research_secondary_restore.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_restore(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, buffer = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-restore-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9f1aU, 3U}, {0x9feeU, 3U}, {0x9ebcU, 0x12U},
             {0x0b0cU, 0x0fU}, {0x0bd7U, 8U}, {0x4bf7U, 0x70U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    put(cs, 0x0107, 0); put(cs, 0x0108, 0xa0); put(cs, 0x010a, 0); put(cs, 0x010b, 0);
    put(cs, 0x010c, 0); put(cs, 0x010d, 0x70); put(cs, 0xda05, 4); put(cs, 0xda1e, 0); put(cs, 0x07d8, 0);
    put(cs, 0x07e2, 0); put(cs, 0x07e3, 0); put(cs, 0x07e4, 0x70); put(cs, 0x07e5, 2);
    put(cs, 0x07e6, 8); put(cs, 0x07e7, 0); put(cs, 0x07e8, 0xbc); put(cs, 0x07e9, 0);
    for (unsigned i = 0; i < 0xbe00U; ++i) put(buffer, i, static_cast<std::uint8_t>(i));
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosSecondaryInputDispatch input;
    input.accepted = true; input.target = 0x9ebc; input.return_instruction = 0x9f1a;
    MillenniumDosSecondaryHideReturn hidden{1, cs, 0x9f1a, true, false};
    assert(!restore_millennium_dos_secondary_screen(game, memory, vga, 1, cs, input, {}, {buffer, 0}, 1).accepted);
    const auto restore = restore_millennium_dos_secondary_screen(game, memory, vga, 1, cs, input, hidden, {buffer, 0}, 1);
    assert(restore.accepted && restore.next_instruction == 0x9f1d && restore.effects.effects.size() == 0xbe00);
    assert(memory.apply(restore.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 1, 0x0b41}) == 0x81);
    input.return_instruction = hidden.instruction = 0x9fee;
    assert(restore_millennium_dos_secondary_screen(game, memory, vga, 1, cs, input, hidden, {buffer, 0}, 1).next_instruction == 0x9ff1);
    assert(!restore_millennium_dos_secondary_screen(game, memory, vga, 1, cs, input, hidden, {buffer, 0}, 2).accepted);
}

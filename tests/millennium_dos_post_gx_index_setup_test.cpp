#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <cassert>
#include <utility>

void test_millennium_dos_post_gx_index_setup(const std::span<const std::uint8_t> game) {
    using namespace eon;
    MillenniumDosPostGxBufferReturnCheckpoint previous;
    previous.generation = 1;
    previous.game_segment = previous.ds = previous.es = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-post-gx-index-setup", true, {}};
    const auto put = [&](const std::uint16_t offset, const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0xd3a0, 6}, std::pair{0x5b1f, 27}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    put(0x105c, 180);
    put(0x105d, 0);
    put(0xda05, 4);
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxIndexSetupEon::execute(game, previous, memory);
    assert(result.accepted && result.checkpoint.index == 0 && result.checkpoint.count == 180
        && result.checkpoint.scaled_offset == 0 && result.checkpoint.next_call == 0x5b37
        && result.checkpoint.next_target == 0x44a6);
    NativeRuntimeEffectBatch mcga_mode{"test-post-gx-index-mcga-mode", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, 0xda05},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(mcga_mode).accepted);
    assert(MillenniumDosPostGxIndexSetupEon::execute(game, previous, memory).accepted);
    previous.ax = 1;
    assert(!MillenniumDosPostGxIndexSetupEon::execute(game, previous, memory).accepted);
    MillenniumDosPostGxSequenceCheckpoint panel;
    panel.generation = previous.generation;
    panel.game_segment = previous.game_segment;
    panel.next_instruction = 0x774d;
    panel.next_target = 0x5b1f;
    panel.ax = 1;
    const auto first_panel = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, panel, memory);
    assert(first_panel.accepted && first_panel.checkpoint.index == 1
        && first_panel.checkpoint.scaled_offset == 6 && first_panel.checkpoint.count == 180);
    panel.ax = 0x6d;
    const auto alternate_panel = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, panel, memory);
    assert(alternate_panel.accepted && alternate_panel.checkpoint.index == 0x6d
        && alternate_panel.checkpoint.scaled_offset == 0x6d * 6);
    panel.remaining = 1;
    assert(!MillenniumDosPostGxIndexSetupEon::execute_sequence(game, panel, memory).accepted);
    panel.remaining = 0;
    panel.next_target = 0x5ac4;
    assert(!MillenniumDosPostGxIndexSetupEon::execute_sequence(game, panel, memory).accepted);
    batch = {"test-research-object-icon-source", true, {}};
    for (const auto& [address, length] : {std::pair{0xae3a, 6}, std::pair{0x5856, 6}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[static_cast<std::size_t>(address - 0x100 + i)]);
    assert(memory.apply(batch).accepted);
    panel.map_navigation = true; panel.next_instruction = 0xae40; panel.next_target = 0x5b1f; panel.ax = 0x71;
    const auto icon = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, panel, memory);
    assert(icon.accepted && icon.checkpoint.index == 0x71 && icon.checkpoint.scaled_offset == 0x2a6
        && icon.checkpoint.next_call == 0x5b37 && icon.checkpoint.next_target == 0x44a6);
    batch = {"test-research-object-icon-detached", true, {}};
    put(0x5856, static_cast<std::uint8_t>(game[0x5756] ^ 1U));
    assert(memory.apply(batch).accepted);
    assert(!MillenniumDosPostGxIndexSetupEon::execute_sequence(game, panel, memory).accepted);
}

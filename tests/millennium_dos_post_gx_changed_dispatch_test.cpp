#include "engine/millennium_dos_post_gx_changed_dispatch_eon.hpp"

#include <cassert>
#include <utility>

void test_millennium_dos_post_gx_changed_dispatch(const std::span<const std::uint8_t> game) {
    using namespace eon;
    MillenniumDosPostGxEgaReturnCheckpoint previous;
    previous.generation = 1; previous.game_segment = 0x4000;
    previous.ax = 1; previous.previous_value = 0; previous.value_changed = true;
    previous.next_instruction = 0xd52c;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-changed-dispatch", true, {}};
    const auto put = [&](const std::uint16_t offset, const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0xd515, 6}, std::pair{0xd52c, 9}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[static_cast<std::size_t>(address - 0x100 + i)]);
    put(0x4109, 1); put(0x410a, 0); put(0x55ac, 1); put(0x55ad, 0); put(0xda05, 4);
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxChangedDispatchEon::execute(game, previous, memory);
    assert(result.accepted && result.checkpoint.prior_ax == 1 && result.checkpoint.ax == 0x21
        && result.checkpoint.next_call == 0xd518 && result.checkpoint.next_target == 0x0124);
    auto mcga_memory = memory;
    NativeRuntimeEffectBatch mcga_mode{"test-changed-dispatch-mcga-mode", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, 0xda05},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(mcga_memory.apply(mcga_mode).accepted);
    assert(MillenniumDosPostGxChangedDispatchEon::execute(game, previous, mcga_memory).accepted);
    mcga_mode.id = "test-changed-dispatch-invalid-mode";
    mcga_mode.effects[0].value = 2;
    assert(mcga_memory.apply(mcga_mode).accepted);
    assert(!MillenniumDosPostGxChangedDispatchEon::execute(game, previous, mcga_memory).accepted);
    batch = {"test-status-changed-dispatch", true, {}};
    for (unsigned i = 0; i < 10; ++i)
        put(static_cast<std::uint16_t>(0xd535 + i), game[0xd535 - 0x100 + i]);
    put(0x4109, 3); put(0x55ac, 3);
    assert(memory.apply(batch).accepted);
    previous.ax = 3;
    const auto panel = MillenniumDosPostGxChangedDispatchEon::execute(game, previous, memory);
    assert(panel.accepted && panel.checkpoint.prior_ax == 3 && panel.checkpoint.ax == 0x21);
    previous.ax = 1;
    previous.value_changed = false;
    assert(!MillenniumDosPostGxChangedDispatchEon::execute(game, previous, memory).accepted);
    previous.value_changed = true;
    NativeRuntimeEffectBatch corrupt{"test-changed-dispatch-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, 0xd52c},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(corrupt).accepted);
    assert(!MillenniumDosPostGxChangedDispatchEon::execute(game, previous, memory).accepted);
}

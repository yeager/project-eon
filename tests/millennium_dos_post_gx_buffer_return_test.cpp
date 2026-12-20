#include "engine/millennium_dos_post_gx_buffer_return_eon.hpp"

#include <cassert>
#include <utility>

void test_millennium_dos_post_gx_buffer_return(const std::span<const std::uint8_t> game) {
    using namespace eon;
    MillenniumDosPostGxBufferSetupCheckpoint previous;
    previous.generation = 1;
    previous.game_segment = 0x4000;
    previous.source_offset = 0x5678;
    previous.source_segment = previous.ax = 0x9000;
    previous.derived_segment = previous.dx = 0x88d0;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-post-gx-buffer-return", true, {}};
    const auto put = [&](const std::uint16_t offset, const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0x4497, 10}, std::pair{0xd39d, 9}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    put(0xda05, 4);
    for (const auto& [offset, value] : {std::pair{0x434c, 0x5678},
            std::pair{0x434e, 0x9000}, std::pair{0x4352, 0x88d0}}) {
        put(static_cast<std::uint16_t>(offset), static_cast<std::uint8_t>(value));
        put(static_cast<std::uint16_t>(offset + 1), static_cast<std::uint8_t>(value >> 8));
    }
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxBufferReturnEon::execute(game, previous, memory);
    assert(result.accepted && result.checkpoint.next_call == 0xd3a3
        && result.checkpoint.next_target == 0x5b1f && result.checkpoint.ax == 0
        && result.checkpoint.ds == previous.game_segment && result.checkpoint.es == previous.game_segment);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        previous.game_segment, 0x4356}) == 0);
    NativeRuntimeEffectBatch mcga_mode{"test-post-gx-return-mcga-mode", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, 0xda05},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(mcga_mode).accepted);
    assert(MillenniumDosPostGxBufferReturnEon::execute(game, previous, memory).accepted);
    previous.source_segment ^= 1U;
    assert(!MillenniumDosPostGxBufferReturnEon::execute(game, previous, memory).accepted);
}

#include "engine/millennium_dos_post_gx_buffer_setup_eon.hpp"

#include <cassert>
#include <utility>

void test_millennium_dos_post_gx_buffer_setup(const std::span<const std::uint8_t> game) {
    using namespace eon;
    MillenniumDosPostGxPaletteReturnCheckpoint previous;
    previous.generation = 1;
    previous.game_segment = previous.ds = previous.es = 0x4000;
    previous.ax = 0x1004;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-post-gx-buffer-setup", true, {}};
    const auto put = [&](const std::uint16_t offset, const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0xd39d, 3}, std::pair{0x446a, 55}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    put(0xda05, 4);
    for (const auto& [offset, value] : {
            std::pair{0x010a, 0x1234}, std::pair{0x010c, 0x8100},
            std::pair{0x010e, 0x5678}, std::pair{0x0110, 0x9000}}) {
        put(static_cast<std::uint16_t>(offset), static_cast<std::uint8_t>(value));
        put(static_cast<std::uint16_t>(offset + 1), static_cast<std::uint8_t>(value >> 8));
    }
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxBufferSetupEon::execute(game, previous, memory);
    assert(result.accepted && result.checkpoint.source_offset == 0x5678
        && result.checkpoint.source_segment == 0x9000 && result.checkpoint.derived_segment == 0x88d0
        && result.checkpoint.next_address == 0x4497);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, 0x434c}) == 0x78);
    NativeRuntimeEffectBatch mcga_mode{"test-post-gx-buffer-mcga-mode", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, 0xda05},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(mcga_mode).accepted);
    previous.ax = 0x1001;
    const auto mcga = MillenniumDosPostGxBufferSetupEon::execute(game, previous, memory);
    assert(mcga.accepted && mcga.checkpoint.source_offset == 0x1234
        && mcga.checkpoint.source_segment == 0x8100 && mcga.checkpoint.derived_segment == 0x88d0);
    previous.ax = 0x1004;
    assert(!MillenniumDosPostGxBufferSetupEon::execute(game, previous, memory).accepted);
    previous.next_target = 0;
    assert(!MillenniumDosPostGxBufferSetupEon::execute(game, previous, memory).accepted);
}

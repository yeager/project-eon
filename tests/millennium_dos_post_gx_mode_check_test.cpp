#include "engine/millennium_dos_post_gx_mode_check_eon.hpp"

#include <cassert>
#include <utility>

// Called with the admitted English executable from the genuine-media tests.
void test_millennium_dos_post_gx_mode_check(const std::span<const std::uint8_t> game) {
    using namespace eon;
    MillenniumDosPostGxDirectoryEonCheckpoint directory;
    directory.generation = 1;
    directory.game_segment = 0x4000;
    directory.buffer_segment = 0x6000;
    directory.entry_count = 180;
    directory.directory_offset = 0x4bd3c;
    directory.directory_bytes = 2160;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-post-gx-mode", true, {}};
    const auto put = [&](const std::uint16_t at, const std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, directory.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {
            std::pair{0x10d3, 8}, std::pair{0xd385, 18}, std::pair{0x10db, 6},
            std::pair{0xd1a1, 11}, std::pair{0xd1b5, 11}}) {
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    }
    put(0x105c, 180);
    put(0x105d, 0);
    put(0xda00, 1);
    put(0xda01, 0);
    put(0xda05, 4);
    assert(memory.apply(setup).accepted);
    const auto normal = MillenniumDosPostGxModeCheckEon::execute(game, directory, memory);
    assert(normal.accepted && normal.checkpoint.next_call == 0xd1bd
        && normal.checkpoint.next_target == 0x124 && normal.checkpoint.ax == 4
        && normal.checkpoint.es == directory.game_segment && normal.checkpoint.bx == 0xd19f
        && !normal.checkpoint.original_private_interrupt_observed);
    assert(memory.apply({"test-post-gx-mode-one", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, directory.game_segment, 0xda05},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}}).accepted);
    const auto one = MillenniumDosPostGxModeCheckEon::execute(game, directory, memory);
    assert(one.accepted && one.checkpoint.next_call == 0x10de
        && one.checkpoint.next_target == 0x48f5 && one.checkpoint.ax == 0
        && !one.checkpoint.original_bios_observed);
    assert(memory.apply({"test-post-gx-mode-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, directory.game_segment, 0x10d3},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}}).accepted);
    assert(!MillenniumDosPostGxModeCheckEon::execute(game, directory, memory).accepted);
}

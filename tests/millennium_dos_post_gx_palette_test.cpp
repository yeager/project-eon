#include "engine/millennium_dos_post_gx_palette_eon.hpp"

#include <cassert>
#include <utility>

// Called with the admitted English game from the genuine-media tests.
void test_millennium_dos_post_gx_palette(const std::span<const std::uint8_t> game) {
    using namespace eon;
    MillenniumDosPostGxVideoSetupCheckpoint setup;
    setup.generation = 1;
    setup.game_segment = setup.bios_ds = 0x4000;
    setup.driver_segment = 0x9000;
    setup.state_address = 0x008d;
    setup.state_after = 8;
    setup.bios_bx = static_cast<std::uint16_t>(
        static_cast<unsigned>(game[0x0456 - 0x100]) << 8U);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-post-gx-palette", true, {}};
    const auto put = [&](const std::uint16_t seg, const std::uint16_t offset,
        const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {
            std::pair{0xd1c0, 8}, std::pair{0x0466, 23}, std::pair{0x0456, 16}})
        for (int i = 0; i < length; ++i)
            put(setup.game_segment, static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    put(setup.game_segment, 0xda05, 4);
    put(setup.driver_segment, setup.state_address, setup.state_after);
    assert(memory.apply(batch).accepted);
    constexpr auto policy = MillenniumDosPaletteBiosPolicy::eon_preserve_loop_registers;
    const auto result = MillenniumDosPostGxPaletteEon::execute(game, setup, memory, policy);
    assert(result.accepted && result.checkpoint.caller_continuation == 0xd1c3
        && result.checkpoint.final_cx == 0 && result.checkpoint.final_si == 0x466
        && !result.checkpoint.original_bios_observed);
    for (std::size_t i = 0; i < result.checkpoint.writes.size(); ++i) {
        assert(result.checkpoint.writes[i].register_index == i);
        assert(result.checkpoint.writes[i].color_value == game[0x0456 - 0x100 + i]);
    }
    assert(!MillenniumDosPostGxPaletteEon::execute(game, setup, memory,
        static_cast<MillenniumDosPaletteBiosPolicy>(255)).accepted);
    assert(memory.apply({"test-post-gx-palette-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, setup.game_segment, 0x0456},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
        static_cast<std::uint8_t>(game[0x0456 - 0x100] ^ 1U)}}}).accepted);
    assert(!MillenniumDosPostGxPaletteEon::execute(game, setup, memory, policy).accepted);
}

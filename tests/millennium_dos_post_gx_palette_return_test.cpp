#include "engine/millennium_dos_post_gx_palette_return_eon.hpp"

#include <cassert>
#include <utility>

void test_millennium_dos_post_gx_palette_return(const std::span<const std::uint8_t> game) {
    using namespace eon;
    MillenniumDosPostGxPaletteCheckpoint palette;
    palette.generation = 1;
    palette.game_segment = 0x4000;
    for (std::size_t i = 0; i < palette.writes.size(); ++i)
        palette.writes[i] = {static_cast<std::uint8_t>(i), game[0x0456U - 0x100U + i]};
    palette.final_bx = static_cast<std::uint16_t>(
        (static_cast<unsigned>(palette.writes.back().color_value) << 8U) | 16U);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-post-gx-palette-return", true, {}};
    const auto put = [&](const std::uint16_t offset, const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, palette.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {
            std::pair{0xd1c0, 17}, std::pair{0xd397, 9}, std::pair{0x0456, 16}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    put(0xda05, 4);
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxPaletteReturnEon::execute(game, palette, memory);
    assert(result.accepted && result.checkpoint.ax == 0x1004
        && result.checkpoint.ds == palette.game_segment && result.checkpoint.es == palette.game_segment
        && result.checkpoint.next_call == 0xd39d && result.checkpoint.next_target == 0x446a
        && !result.checkpoint.original_bios_observed);
    palette.writes[0].color_value ^= 1U;
    assert(!MillenniumDosPostGxPaletteReturnEon::execute(game, palette, memory).accepted);
    palette.writes[0].color_value ^= 1U;
    assert(memory.apply({"test-post-gx-palette-return-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, palette.game_segment, 0xd1c8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
        static_cast<std::uint8_t>(game[0xd1c8 - 0x100] ^ 1U)}}}).accepted);
    assert(!MillenniumDosPostGxPaletteReturnEon::execute(game, palette, memory).accepted);
}

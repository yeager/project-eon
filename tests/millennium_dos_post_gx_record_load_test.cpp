#include "engine/millennium_dos_post_gx_record_load_eon.hpp"
#include "engine/millennium_dos_post_gx_record_render_eon.hpp"
#include "engine/millennium_dos_post_gx_caller_preparation_eon.hpp"
#include "data/sha256.hpp"

#include <cassert>
#include <utility>

void test_millennium_dos_post_gx_record_load(const std::span<const std::uint8_t> game,
    const std::span<const std::uint8_t> gx) {
    using namespace eon;
    MillenniumDosPostGxIndexSetupCheckpoint index;
    index.generation = 1; index.game_segment = 0x4000; index.count = 180;
    MillenniumDosPostGxDirectoryEonCheckpoint directory;
    directory.generation = 1; directory.game_segment = index.game_segment;
    directory.buffer_segment = 0x6000; directory.entry_count = 180;
    directory.directory_offset = 0x4bd3c; directory.directory_bytes = 2160;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-record-loader", true, {}};
    const auto put = [&](const std::uint16_t segment, const std::uint16_t offset, const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0x5b1f, 27}, std::pair{0x44a6, 0xe3},
        {0x4589, 0x3e},
        std::pair{0x45ce, 0x14c}, std::pair{0x5b3a, 0x4b}, std::pair{0x55ae, 8},
        std::pair{0x48f5, 140}, std::pair{0x053a, 32}, std::pair{0x0574, 34}, std::pair{0x0596, 20}})
        for (int i = 0; i < length; ++i)
            put(index.game_segment, static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    put(index.game_segment, 0x1046, 0); put(index.game_segment, 0x1047, 0);
    put(index.game_segment, 0x1048, 0); put(index.game_segment, 0x1049, 0x60);
    put(index.game_segment, 0x1058, 0); put(index.game_segment, 0x1059, 0);
    put(index.game_segment, 0x105a, 0); put(index.game_segment, 0x105b, 0x70);
    put(index.game_segment, 0x010a, 0); put(index.game_segment, 0x010b, 0);
    put(index.game_segment, 0x010c, 0); put(index.game_segment, 0x010d, 0x80);
    put(index.game_segment, 0x010e, 0); put(index.game_segment, 0x010f, 0);
    put(index.game_segment, 0x0110, 0); put(index.game_segment, 0x0111, 0x90);
    put(index.game_segment, 0xda05, 4);
    for (std::uint16_t i = 0; i < 12; ++i) put(directory.buffer_segment, i, gx[0x4bd3c + i]);
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxRecordLoadEon::execute(game, gx, index, directory, 0x7000, 0x1000, memory);
    assert(result.accepted && result.checkpoint.source_offset == 6 && result.checkpoint.payload_bytes == 3433
        && result.effects.effects.size() == 3461 && result.checkpoint.next_address == 0x44a9);
    for (std::size_t i = 0; i < result.effects.effects.size(); ++i)
        assert(result.effects.effects[i].value == gx[6 + i]);
    assert(memory.apply(result.effects).accepted);
    auto mcga_memory = memory;
    const auto rendered = MillenniumDosPostGxRecordRenderEon::execute(
        game, gx, result.checkpoint, 0x8000, 0x1000, 0x9000, 0x0fa1, memory);
    assert(rendered.accepted && rendered.checkpoint.plane_stride == 1980);
    assert(memory.apply(rendered.effects).accepted);
    std::vector<std::uint8_t> decoded(7920), planar(7920);
    for (std::uint16_t i = 0; i < decoded.size(); ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, 0x8000, i});
        assert(value);
        decoded[i] = *value;
        const auto plane = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, 0x9000, i});
        assert(plane);
        planar[i] = *plane;
    }
    assert(to_hex(sha256(decoded)) == "c0ffac56689363df6c0ac5b63a4efe4cbd16ceb9997a2efdf9b5b9288c358f08");
    assert(to_hex(sha256(planar)) == "a72878aacedc281f0f21430552168d769c0fe90b8eeb629329c92f1c9d56da48");
    // The same genuine record takes the mode-1 in-place translation path.
    NativeRuntimeEffectBatch mode_one{"test-record-mcga-mode", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, index.game_segment, 0xda05},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}, {2,
        {NativeRuntimeAddressSpace::dos_segmented, 0x9000, 0},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x5a}}};
    assert(mcga_memory.apply(mode_one).accepted);
    const auto mcga = MillenniumDosPostGxRecordRenderEon::execute(
        game, gx, result.checkpoint, 0x8000, 0x1000, 0x9000, 0x0fa1, mcga_memory);
    assert(mcga.accepted && mcga.checkpoint.mcga && mcga.checkpoint.plane_stride == 0);
    assert(mcga_memory.apply(mcga.effects).accepted);
    const auto table_offset = 28U + unsigned(gx[6 + 0x1a]) + (unsigned(gx[6 + 0x1b]) << 8U)
        + ((gx[6] & 1U) ? 0x300U : 0U) + unsigned(gx[7]) + 1U;
    for (std::uint16_t i = 0; i < decoded.size(); ++i)
        assert(mcga_memory.read_dos_owned_byte(0x8000, i) == gx[6 + table_offset + decoded[i]]);
    assert(mcga_memory.read_dos_owned_byte(0x9000, 0) == 0x5a);
    const auto mcga_caller = MillenniumDosPostGxCallerPreparationEon::execute(
        game, mcga.checkpoint, mcga_memory);
    assert(mcga_caller.accepted);
    const auto prepared = MillenniumDosPostGxCallerPreparationEon::execute(game, rendered.checkpoint, memory);
    assert(prepared.accepted && prepared.checkpoint.ax == 6 && prepared.checkpoint.next_call == 0x5b82);
    assert(memory.apply(prepared.effects).accepted);
    assert(!MillenniumDosPostGxRecordRenderEon::execute(
        game, gx, result.checkpoint, 0x8000, 1, 0x9000, 0x0fa1, memory).accepted);
    assert(!MillenniumDosPostGxRecordLoadEon::execute(game, gx, index, directory, 0x7000, 1, memory).accepted);
    index.index = 1;
    index.scaled_offset = 6;
    assert(!MillenniumDosPostGxRecordLoadEon::execute(game, gx, index, directory, 0x7000, 0x1000, memory).accepted);
    batch = {"test-first-status-directory", true, {}};
    for (std::uint16_t i = 12; i < 24; ++i) put(directory.buffer_segment, i, gx[0x4bd3c + i]);
    for (std::uint16_t i = 0; i < 6; ++i)
        put(index.game_segment, static_cast<std::uint16_t>(0x55b6 + i), game[0x55b6 - 0x100 + i]);
    assert(memory.apply(batch).accepted);
    const auto panel = MillenniumDosPostGxRecordLoadEon::execute(
        game, gx, index, directory, 0x7000, 0x1000, memory);
    if (!panel.accepted) throw std::runtime_error(panel.error);
    assert(panel.accepted && panel.checkpoint.source_offset == 0xd8b);
    assert(memory.apply(panel.effects).accepted);
    const auto panel_render = MillenniumDosPostGxRecordRenderEon::execute(
        game, gx, panel.checkpoint, 0x8000, 0x1000, 0x9000, 0x0fa1, memory);
    assert(panel_render.accepted && panel_render.checkpoint.width == 167
        && panel_render.checkpoint.height == 320 && panel_render.checkpoint.plane_stride == 13360);
    assert(memory.apply(panel_render.effects).accepted);
    const auto panel_caller = MillenniumDosPostGxCallerPreparationEon::execute(
        game, panel_render.checkpoint, memory);
    assert(panel_caller.accepted && memory.apply(panel_caller.effects).accepted);
    assert(memory.read_dos_owned_byte(index.game_segment, 0x4109) == 3);
    for (const std::uint16_t selected : {40, 42, 44}) {
        index.index = selected;
        index.scaled_offset = selected * 6U;
        batch = {"test-panel-geometry-directory-" + std::to_string(selected), true, {}};
        for (std::uint16_t i = 0; i < 12; ++i)
            put(directory.buffer_segment, static_cast<std::uint16_t>(selected * 12U + i),
                gx[0x4bd3c + selected * 12U + i]);
        const auto descriptor = static_cast<std::uint16_t>(0x55b0U + selected * 6U);
        for (std::uint16_t i = 0; i < 6; ++i)
            put(index.game_segment, descriptor + i, game[descriptor - 0x100U + i]);
        assert(memory.apply(batch).accepted);
        const auto loaded = MillenniumDosPostGxRecordLoadEon::execute(
            game, gx, index, directory, 0x7000, 0x1000, memory);
        if (!loaded.accepted) throw std::runtime_error(loaded.error);
        assert(memory.apply(loaded.effects).accepted);
        const auto image = MillenniumDosPostGxRecordRenderEon::execute(
            game, gx, loaded.checkpoint, 0x8000, 0x1000, 0x9000, 0x0fa1, memory);
        if (!image.accepted) throw std::runtime_error(image.error);
        assert(image.checkpoint.width == 7 && image.checkpoint.height == 85);
        assert(memory.apply(image.effects).accepted);
        const auto caller = MillenniumDosPostGxCallerPreparationEon::execute(game, image.checkpoint, memory);
        assert(caller.accepted && memory.apply(caller.effects).accepted);
    }
}

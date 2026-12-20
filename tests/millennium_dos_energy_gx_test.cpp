#include "engine/millennium_dos_energy_gx.hpp"
#include "engine/millennium_dos_post_gx_caller_preparation_eon.hpp"

#include <cassert>

void test_millennium_dos_energy_gx(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> gx) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-gx-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x5ae9U, 0x36U}, {0x5b3aU, 0x4bU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    for (const auto& [start, count] : {std::pair{0x5b1fU, 27U}, {0x44a6U, 0xe3U},
             {0x4589U, 0x3eU}, {0x45ceU, 0x14cU}, {0x55aeU, 8U}, {0x48f5U, 140U},
             {0x053aU, 32U}, {0x0574U, 34U}, {0x0596U, 20U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x4109, 3); put(0x410a, 0); put(0x105c, 180); put(0x105d, 0);
    for (const auto& [at, value] : {std::pair{0x1046U, 0U}, {0x1047U, 0U}, {0x1048U, 0U}, {0x1049U, 0x60U},
             {0x1058U, 0U}, {0x1059U, 0U}, {0x105aU, 0U}, {0x105bU, 0x70U},
             {0x010aU, 0U}, {0x010bU, 0U}, {0x010cU, 0U}, {0x010dU, 0x80U},
             {0x010eU, 0U}, {0x010fU, 0U}, {0x0110U, 0U}, {0x0111U, 0x90U}, {0xda05U, 4U}})
        put(at, static_cast<std::uint8_t>(value));
    assert(memory.apply(setup).accepted);
    const auto first = millennium_dos_energy_gx_geometry(0x89);
    const auto second = millennium_dos_energy_gx_geometry(0x8a);
    assert(first && first->destination() == 4480 && first->plane_stride() == 224 && first->aligned());
    assert(second && second->destination() == 5774 && second->plane_stride() == 336 && second->aligned());
    assert(admit_millennium_dos_energy_gx(game, gx, memory, cs, 0x89));
    assert(admit_millennium_dos_energy_gx(game, gx, memory, cs, 0x8a));
    assert(!admit_millennium_dos_energy_gx(game, gx, memory, cs, 0x88));
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.map_navigation = true;
    sequence.map_energy_panel = true; sequence.energy_phase = 7; sequence.next_instruction = 0x5b05;
    sequence.next_target = 0x44a6; sequence.ax = 0x89; sequence.si = 0x5ae9;
    auto index = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, sequence, memory);
    assert(index.accepted && index.checkpoint.energy_direct && index.checkpoint.index == 0x89
        && index.checkpoint.next_call == 0x5b05 && index.checkpoint.scaled_offset == 0x89 * 6);
    sequence.si = 0x5aed;
    assert(!MillenniumDosPostGxIndexSetupEon::execute_sequence(game, sequence, memory).accepted);
    sequence.energy_phase = 8; sequence.ax = 0x8a;
    index = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, sequence, memory);
    assert(index.accepted && index.checkpoint.energy_direct && index.checkpoint.index == 0x8a);
    MillenniumDosPostGxDirectoryEonCheckpoint directory;
    directory.generation = 1; directory.game_segment = cs; directory.buffer_segment = 0x6000;
    directory.entry_count = 180; directory.directory_offset = 0x4bd3c; directory.directory_bytes = 2160;
    for (const auto selected : {0x89U, 0x8aU}) {
        sequence.energy_phase = selected == 0x89 ? 7 : 8;
        sequence.ax = static_cast<std::uint16_t>(selected);
        sequence.si = selected == 0x89 ? 0x5ae9 : 0x5aed;
        index = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, sequence, memory);
        assert(index.accepted);
        setup = {"test-energy-gx-directory-" + std::to_string(selected), true, {}};
        for (unsigned i = 0; i < 12; ++i)
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, directory.buffer_segment, selected * 12U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                gx[0x4bd3cU + selected * 12U + i]});
        assert(memory.apply(setup).accepted);
        auto loaded = MillenniumDosPostGxRecordLoadEon::execute(game, gx, index.checkpoint, directory,
            0x7000, 0x1000, memory);
        assert(loaded.accepted && loaded.checkpoint.energy_direct && memory.apply(loaded.effects).accepted);
        auto rendered = MillenniumDosPostGxRecordRenderEon::execute(game, gx, loaded.checkpoint,
            0x8000, 0x1000, 0x9000, 0x0fa1, memory);
        assert(rendered.accepted && rendered.checkpoint.energy_direct && rendered.checkpoint.next_address == 0x5b08
            && memory.apply(rendered.effects).accepted);
        auto caller = MillenniumDosPostGxCallerPreparationEon::execute(game, rendered.checkpoint, memory);
        assert(caller.accepted && caller.checkpoint.energy_direct && memory.apply(caller.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0x4109) == 3);
    }
    // GX11's DOS read overlaps the next directory entry by two bytes.
    // The decoder leaves the final two destination bytes unchanged.
    MillenniumDosPostGxIndexSetupCheckpoint gx11;
    gx11.generation = 1; gx11.game_segment = cs; gx11.index = 11;
    gx11.count = 180; gx11.scaled_offset = 66;
    setup = {"test-gx11-directory", true, {}};
    for (unsigned i = 0; i < 12; ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, directory.buffer_segment, 11U * 12U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            gx[0x4bd3cU + 11U * 12U + i]});
    assert(memory.apply(setup).accepted);
    auto loaded11 = MillenniumDosPostGxRecordLoadEon::execute(game, gx, gx11, directory,
        0x7000, 0x1000, memory);
    assert(loaded11.accepted && loaded11.checkpoint.source_offset == 0x7d69
        && loaded11.checkpoint.payload_bytes == 19737 && memory.apply(loaded11.effects).accepted);
    setup = {"test-gx11-mode", true, {}};
    put(0xda05, 4);
    assert(memory.apply(setup).accepted);
    auto render11 = MillenniumDosPostGxRecordRenderEon::execute(game, gx, loaded11.checkpoint,
        0x8000, 0x1000, 0x9000, 0x0fa1, memory);
    assert(!render11.accepted && render11.error == "Post-GX decoded tail is not owned");
    setup = {"test-gx11-owned-tail", true, {}};
    for (unsigned i = 53438; i < 53440; ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x8000, i}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0});
    assert(memory.apply(setup).accepted);
    render11 = MillenniumDosPostGxRecordRenderEon::execute(game, gx, loaded11.checkpoint,
        0x8000, 0x1000, 0x9000, 0x0fa1, memory);
    assert(render11.accepted);
    setup = {"test-energy-gx-detached", true, {}};
    put(0x5aed, 57);
    assert(memory.apply(setup).accepted);
    assert(!admit_millennium_dos_energy_gx(game, gx, memory, cs, 0x8a));
}

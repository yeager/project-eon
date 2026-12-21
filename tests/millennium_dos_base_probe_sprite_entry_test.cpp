#include "engine/millennium_dos_base_probe_sprite_entry.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_record_load_eon.hpp"
#include "engine/millennium_dos_post_gx_caller_preparation_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include <cassert>
#include <iostream>

void test_millennium_dos_base_probe_sprite_entry(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> gx, std::span<const std::uint8_t> driver_bytes) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, pool = 0x5000;
    for (unsigned appearance : {1U, 2U}) {
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"probe-sprite-fixture", true, {}};
        const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        for (const auto& [start, count] : {std::pair{0x5a7bU, 0x21U}, {0x58f8U, 0x16U},
                 {0x5b04U, 0x0bU}})
            for (unsigned i = 0; i < count; ++i) put(cs, start + i, W::byte, game[start - 0x100U + i]);
        put(cs, 0x0112, W::word, 4); put(cs, 0x0114, W::word, pool);
        put(cs, 0xda20, W::word, 0x12cc); put(cs, 0xda24, W::word, 0x1354);
        put(cs, 0xda2a, W::word, 4); put(cs, 0x55ae, W::byte, 0); put(cs, 0xda05, W::byte, 4);
        put(cs, 0x1354, W::word, 4); put(cs, 0x1356, W::word, 1);
        put(pool, 4, W::byte, 1); put(pool, 4 + 0x19, W::byte, appearance); put(pool, 4 + 0x1a, W::word, 2);
        for (const auto& [start, count] : {std::pair{0x5b3aU, 0x5bU}, {0x0124U, 13U}, {0x47c6U, 0x12fU},
                 {0x5b1fU, 27U}, {0x44a6U, 0xe3U}, {0x4589U, 0x3eU}, {0x45ceU, 0x14cU},
                 {0x48f5U, 140U}, {0x053aU, 32U}, {0x0574U, 34U}, {0x0596U, 20U}})
            for (unsigned i = 0; i < count; ++i) put(cs, start + i, W::byte, game[start - 0x100U + i]);
        for (const auto& [at, value] : {std::pair{0x105cU, 180U}, {0x105dU, 0U}, {0x4368U, 4U},
                 {0x434cU, 0U}, {0x434dU, 0U}, {0x434eU, 0U}, {0x434fU, 0x90U},
                 {0x4350U, 0U}, {0x4351U, 0U}, {0x4352U, 0xd0U}, {0x4353U, 0x87U},
                 {0x1046U, 0U}, {0x1047U, 0U}, {0x1048U, 0U}, {0x1049U, 0x60U},
                 {0x1058U, 0U}, {0x1059U, 0U}, {0x105aU, 0U}, {0x105bU, 0x70U},
                 {0x010aU, 0U}, {0x010bU, 0U}, {0x010cU, 0U}, {0x010dU, 0x80U},
                 {0x010eU, 0U}, {0x010fU, 0U}, {0x0110U, 0U}, {0x0111U, 0x90U}})
            put(cs, at, W::byte, value);
        for (const auto& [at, value] : {std::pair{0x4354U, 0x48U}, {0x4355U, 0x43U},
                 {0x4356U, 0U}, {0x4357U, 0x40U}, {0x4358U, 0U}, {0x4359U, 0U},
                 {0x435eU, 0U}, {0x435fU, 0U}, {0x4360U, 0U}, {0x4361U, 0U},
                 {0x4366U, 0U}, {0x4367U, 0U}, {0x4109U, 3U}, {0x410aU, 0U}, {0x55acU, 3U}, {0x55adU, 0U}})
            put(cs, at, W::byte, value);
        for (unsigned i = 0; i < driver_bytes.size(); ++i)
            put(0x5800, i, W::byte, i == 0x8a ? 1 : driver_bytes[i]);
        put(0, 0x0244, W::word, 0); put(0, 0x0246, W::word, 0x5800);
        const unsigned sprite = 0x7bU + appearance;
        for (unsigned i = 0; i < 12; ++i) put(0x6000, sprite * 12U + i, W::byte, gx[0x4bd3cU + sprite * 12U + i]);
        assert(memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
        prior.cx = 0x8cf9; prior.next_instruction = 0x8d67; prior.next_target = 0x5a7b; prior.ax = appearance;
        const auto branch = advance_millennium_dos_base_probe_appearance(game, memory, prior);
        assert(branch.accepted);
        const auto entry = enter_millennium_dos_base_probe_sprite(game, memory, branch.checkpoint);
        assert(entry.accepted && entry.checkpoint.next_instruction == 0x5b05
            && entry.checkpoint.next_target == 0x44a6 && entry.checkpoint.base_occupied_phase == 1
            && entry.checkpoint.ax == 0x7b + appearance && entry.checkpoint.si == 0x5902 + 4 * (appearance - 1));
        auto invalid = branch.checkpoint; ++invalid.si;
        assert(!enter_millennium_dos_base_probe_sprite(game, memory, invalid).accepted);
        invalid = branch.checkpoint; invalid.ax = appearance == 1 ? 0x7d : 0x7c;
        assert(!enter_millennium_dos_base_probe_sprite(game, memory, invalid).accepted);
        const auto index = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, entry.checkpoint, memory);
        assert(index.accepted && index.checkpoint.base_direct && index.checkpoint.index == sprite);
        MillenniumDosPostGxDirectoryEonCheckpoint directory;
        directory.generation = 1; directory.game_segment = cs; directory.buffer_segment = 0x6000;
        directory.entry_count = 180; directory.directory_offset = 0x4bd3c; directory.directory_bytes = 2160;
        const auto loaded = MillenniumDosPostGxRecordLoadEon::execute(game, gx, index.checkpoint, directory,
            0x7000, 0x1000, memory);
        assert(loaded.accepted && memory.apply(loaded.effects).accepted);
        const auto rendered = MillenniumDosPostGxRecordRenderEon::execute(game, gx, loaded.checkpoint,
            0x8000, 0x1000, 0x9000, 0x0fa1, memory);
        assert(rendered.accepted && rendered.checkpoint.width == (appearance == 1 ? 26 : 40)
            && rendered.checkpoint.height == 107 && memory.apply(rendered.effects).accepted);
        const auto prepared = MillenniumDosPostGxCallerPreparationEon::execute(game, rendered.checkpoint, memory);
        assert(prepared.accepted && prepared.checkpoint.index == sprite && memory.apply(prepared.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0x435c) == 32);
        assert(memory.read_dos_owned_byte(cs, 0x435a) == (appearance == 1 ? 95 : 81));
        auto wrong = rendered.checkpoint; wrong.width++;
        assert(!MillenniumDosPostGxCallerPreparationEon::execute(game, wrong, memory).accepted);
        MillenniumDosVideoDriverEonCheckpoint driver;
        driver.driver_kind = MillenniumDosVideoDriverKind::ega640;
        driver.load_segment = driver.vector_segment = 0x5800;
        driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded = driver.eon_owned_vector_installed = true;
        const MillenniumDosParagraphAllocation scratch{1, 7, 0xa000, 0x100};
        const auto bridge = MillenniumDosPostGxEgaBridgeEon::execute(game, driver_bytes, driver,
            prepared.checkpoint, rendered.checkpoint, scratch, memory);
        if (!bridge.outcome) std::cerr << bridge.error << '\n';
        assert(bridge.outcome);
        NativeRuntimeEffectBatch screen{"probe-screen", true, {}};
        const unsigned rows = rendered.checkpoint.width, y = appearance == 1 ? 95 : 81;
        for (unsigned p = 0; p < 4; ++p) for (unsigned row = 0; row < rows; ++row)
            for (unsigned col = 0; col < 27; ++col)
                screen.effects.push_back({screen.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), (y + row) * 80U + 8U + col},
                    W::byte, NativeRuntimeByteOrder::little_endian, 0x55});
        assert(memory.apply(screen).accepted);
        MillenniumDosVirtualVgaEonCheckpoint vga;
        vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
        vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
        vga.ega_mode_graphics_controller_known_mask = 0x122; vga.ega_mode_graphics_controller_registers[8] = 0xff;
        const auto copy = MillenniumDosPostGxEgaCopyEon::execute(driver_bytes, *bridge.outcome, rendered.checkpoint, vga, memory);
        if (!copy.outcome) std::cerr << copy.error << '\n';
        assert(copy.outcome && copy.outcome->checkpoint.planar_write_count == rows * 27U * 4U);
        assert(memory.apply(copy.outcome->effects).accepted);
        const auto returned = MillenniumDosPostGxEgaReturnEon::execute(game, driver_bytes, copy.outcome->checkpoint, memory);
        assert(returned.accepted && !returned.checkpoint.value_changed);
        const auto finish = finish_millennium_dos_base_probe_sprite(game, memory, entry.checkpoint, returned.checkpoint);
        assert(finish.accepted && finish.checkpoint.next_instruction == 0x8d6a && finish.checkpoint.next_target == 0x9462);
        auto detached_return = returned.checkpoint; ++detached_return.generation;
        assert(!finish_millennium_dos_base_probe_sprite(game, memory, entry.checkpoint, detached_return).accepted);
    }
}

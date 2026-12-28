#pragma once

#include "engine/millennium_dos_eon_slot_store.hpp"
#include "engine/millennium_dos_save_panel_return.hpp"
#include "engine/millennium_dos_file_panel_slot_request.hpp"
#include "engine/millennium_dos_file_access_dos_return.hpp"
#include <cassert>
#include <cstdlib>

namespace eon::test {
inline void check_millennium_dos_eon_slot_store(std::span<const std::uint8_t> game) {
    assert(game.size() == 54391);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"millennium-eon-slot-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned at = 0; at < 0x10000U; ++at) {
        auto value = static_cast<std::uint8_t>(at >= 0x100U && at - 0x100U < game.size()
            ? game[at - 0x100U] : 0);
        if (at == 0x2fb0) value = 0x56;
        if (at == 0x2fb1 || at == 0x112 || at == 0x113 || at == 0x114
            || at == 0xda01 || at == 0x07d8 || at == 0x6e92) value = 0;
        if (at == 0x115) value = 0x40;
        if (at == 0xda00) value = 1;
        if (at == 0xda13) value = 2;
        put(0x3000, at, value);
    }
    for (unsigned at = 0; at < 0xa50; ++at) put(0x4000, at, static_cast<std::uint8_t>(at));
    MillenniumDosEonSlotStore slots;
    assert(!slots.find(1) && !slots.find(0) && !slots.find(5));
    assert(!slots.capture(1, game, memory, 0x3000));
    assert(memory.apply(seed).accepted);
    assert(!slots.capture(0, game, memory, 0x3000));
    assert(slots.capture(2, game, memory, 0x3000));
    const auto* bytes = slots.find(2);
    assert(bytes && bytes->size() == MillenniumDosSaveLayout::serialized_size && !slots.find(1));
    const auto* scratch = std::getenv("EON_TEST_TMPDIR");
    assert(scratch && *scratch);
    std::filesystem::path directory;
    for (unsigned attempt = 0; attempt < 100; ++attempt) {
        directory = std::filesystem::path(scratch) / ("millennium-slot-files-" + std::to_string(attempt));
        std::error_code ec;
        if (std::filesystem::create_directory(directory, ec)) break;
        directory.clear();
    }
    assert(!directory.empty());
    MillenniumDosEonSlotFiles files(directory);
    assert(!files.read(0) && !files.write(5, *bytes));
    assert(files.write(2, *bytes) && files.read(2) == *bytes);
    auto replacement = *bytes;
    replacement.back() ^= 1U;
    assert(files.write(2, replacement) && files.read(2) == replacement);
    MillenniumDosEonSlotStore reloaded;
    reloaded.configure_directory(directory);
    assert(reloaded.find(2) && *reloaded.find(2) == replacement && !reloaded.find(1));
    assert(files.write(1, replacement));
    MillenniumDosEonSlotStore staged_slots;
    staged_slots.configure_directory(directory);
    assert(staged_slots.stage(1, game, memory, 0x3000));
    assert(staged_slots.find(1) && *staged_slots.find(1) == replacement);
    assert(staged_slots.staged(1) && *staged_slots.staged(1) == *bytes);
    assert(!staged_slots.commit_staged(2));
    assert(staged_slots.commit_staged(1) && !staged_slots.staged(1));
    assert(staged_slots.find(1) && *staged_slots.find(1) == *bytes && files.read(1) == *bytes);
    assert(staged_slots.stage(2, game, memory, 0x3000));
    assert(!staged_slots.stage(0, game, memory, 0x3000));
    assert(!staged_slots.staged(2) && !staged_slots.commit_staged(2));
    assert(staged_slots.find(2) && *staged_slots.find(2) == replacement
        && files.read(2) == replacement);
    {
        std::ofstream foreign(directory / "slot-1.eon-save", std::ios::binary | std::ios::trunc);
        foreign << "unrelated";
    }
    assert(staged_slots.stage(1, game, memory, 0x3000));
    assert(!staged_slots.commit_staged(1));
    assert(staged_slots.find(1) && *staged_slots.find(1) == *bytes);
    staged_slots.discard_staged();
    assert(!staged_slots.staged(1) && !staged_slots.commit_staged(1));
    {
        std::ofstream foreign(directory / "slot-3.eon-save", std::ios::binary);
        foreign << "unrelated";
    }
    assert(!files.read(3) && !files.write(3, *bytes));
    reloaded.configure_directory(directory);
    assert(reloaded.has_unreadable_files());
    {
        std::fstream corrupt(directory / "slot-2.eon-save", std::ios::binary | std::ios::in | std::ios::out);
        corrupt.seekp(-1, std::ios::end);
        corrupt.put(static_cast<char>(replacement.back() ^ 0xffU));
    }
    assert(!files.read(2) && !files.write(2, *bytes));
    std::filesystem::remove_all(directory);
    auto written = memory;
    MillenniumDosPostGxSequenceCheckpoint writer;
    writer.generation = 1;
    writer.game_segment = 0x3000;
    writer.map_navigation = true;
    writer.cx = 0x7511;
    writer.next_instruction = 0xc6ea;
    const auto before_writer = written.checksum();
    assert(!finish_millennium_dos_save_writer(game, written, writer, *bytes, false));
    auto damaged = *bytes;
    damaged[0] ^= 1U;
    assert(!finish_millennium_dos_save_writer(game, written, writer, damaged, true));
    assert(written.checksum() == before_writer);
    const auto written_step = finish_millennium_dos_save_writer(game, written, writer, *bytes, true);
    assert(written_step && written_step->next_instruction == 0xc974);
    assert(written.read_dos_owned_byte(0x3000, 0xdb47) == 0x56);
    for (unsigned i = 0; i < 152; ++i)
        assert(written.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0xc56cU + i))
            == (*bytes)[i < 76 ? 0x24f6U + i : 0x245eU + i]);
    const auto returned = finish_millennium_dos_save_panel_return(game, written, *written_step);
    assert(returned && returned->next_instruction == 0x7455 && returned->ax == 0x76e9
        && !returned->map_navigation);
    assert(written.read_dos_owned_byte(0x3000, 0xda1b) == 1);
    auto invalid_return = *returned;
    invalid_return.ax = 0;
    const auto before_bounds = written.checksum();
    assert(!advance_millennium_dos_save_panel_restore_bounds(game, written, invalid_return));
    assert(written.checksum() == before_bounds);
    const auto bounds = advance_millennium_dos_save_panel_restore_bounds(game, written, *returned);
    assert(bounds && bounds->next_instruction == 0x746e && bounds->next_target == 0x7b47);
    assert(written.read_dos_owned_byte(0x3000, 0x75ae) == written.read_dos_owned_byte(0x3000, 0x740f));
    assert(written.read_dos_owned_byte(0x3000, 0x75a8) == written.read_dos_owned_byte(0x3000, 0x7412));
    assert(written.read_dos_owned_byte(0x3000, 0x07e4) == 0x70);
    assert(written.read_dos_owned_byte(0x3000, 0x07e5) == 2);
    assert(written.read_dos_owned_byte(0x3000, 0x07e6) == 8);
    const auto redraw = begin_millennium_dos_save_panel_redraw(game, written, *bounds);
    assert(redraw && redraw->file_slot_redraw_phase == 1 && redraw->map_navigation
        && redraw->next_instruction == 0x7948 && redraw->ax == 1);
    auto sprite_return = *redraw;
    sprite_return.next_instruction = 0x799a;
    const auto redraw_done = finish_millennium_dos_save_panel_redraw(game, written, sprite_return);
    assert(redraw_done && redraw_done->next_instruction == 0x7471 && !redraw_done->map_navigation);
    const auto background = advance_millennium_dos_save_panel_sprite_restore(game, written, *redraw_done);
    assert(background && background->next_instruction == 0x747d && background->file_slot_redraw_phase == 3);
    for (unsigned i = 0; i < 160; ++i)
        assert(written.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0x6092U + i))
            == written.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0x5fe6U + i)));
    // Test the cursor tail independently of the graphics table passes.
    auto cursor_memory = written;
    auto tables_memory = written;
    auto table_start = *background;
    table_start.file_slot_redraw_phase = 4;
    table_start.next_instruction = 0x7480;
    table_start.next_target = 0;
    auto invalid_tables = table_start;
    invalid_tables.file_slot_redraw_phase = 0;
    const auto table_revision = tables_memory.revision();
    assert(!advance_millennium_dos_save_panel_tables(game, tables_memory, invalid_tables));
    assert(tables_memory.revision() == table_revision);
    const auto table_done = advance_millennium_dos_save_panel_tables(game, tables_memory, table_start);
    assert(table_done && table_done->file_slot_redraw_phase == 5 && table_done->next_instruction == 0x749b);
    assert(tables_memory.read_dos_owned_byte(0x3000, 0x613a) == 0);
    NativeRuntimeEffectBatch cursor_seed{"millennium-slot-cursor-fixture", true, {}};
    for (const auto& [at, value] : {std::pair{0x0edaU, 0U}, {0x07d8U, 0U},
             {0x07f9U, 1U}, {0x2f36U, 1U}, {0x2f23U, 0U}, {0x0107U, 0U}, {0x0108U, 0xa0U}})
        cursor_seed.effects.push_back({cursor_seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(value)});
    assert(cursor_memory.apply(cursor_seed).accepted);
    auto cursor = *background;
    cursor.file_slot_redraw_phase = 7;
    cursor.next_instruction = 0x74a1;
    cursor.next_target = 0x0eea;
    const auto enabled = advance_millennium_dos_save_panel_cursor_enable(game, cursor_memory, cursor);
    assert(enabled && enabled->next_instruction == 0x74a4);
    assert(cursor_memory.read_dos_owned_byte(0x3000, 0x07d9) == 1);
    const auto held = advance_millennium_dos_save_panel_cursor_wait(game, cursor_memory, *enabled, std::nullopt);
    assert(held && held->next_instruction == 0x74a4);
    NativeRuntimeEffectBatch release{"millennium-slot-cursor-release", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x2f36},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(cursor_memory.apply(release).accepted);
    const auto released = advance_millennium_dos_save_panel_cursor_wait(game, cursor_memory, *held, std::nullopt);
    assert(released && released->next_instruction == 0x74a7 && released->status_video_segment == 0xa000);
    auto shown = *released;
    shown.file_slot_redraw_phase = 9;
    shown.next_instruction = 0x74aa;
    shown.next_target = 0;
    const auto outer = finish_millennium_dos_save_panel_outer_return(game, cursor_memory, shown);
    assert(!outer); // A hidden cursor cannot return through $74aa.
    NativeRuntimeEffectBatch visible{"millennium-slot-cursor-visible", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x07d8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(cursor_memory.apply(visible).accepted);
    const auto returned_to_map = finish_millennium_dos_save_panel_outer_return(game, cursor_memory, shown);
    assert(returned_to_map && !returned_to_map->file_slot_redraw_phase
        && returned_to_map->next_instruction == 0xd3d8 && returned_to_map->next_target == 0x7bcb);
    auto loaded = memory;
    NativeRuntimeEffectBatch load_mode{"millennium-eon-slot-load-mode", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x6e92},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    assert(loaded.apply(load_mode).accepted);
    auto load_return = writer;
    load_return.cx = 0x7519;
    load_return.next_instruction = 0xc955;
    load_return.next_target = 0x9cdd;
    const auto load_done = finish_millennium_dos_save_panel_return(game, loaded, load_return);
    assert(load_done && load_done->next_instruction == 0x7455 && !load_done->map_navigation);
    assert(loaded.read_dos_owned_byte(0x3000, 0xda1b) == 1);
    const auto expected = (*bytes)[0x0b9c];
    NativeRuntimeEffectBatch change{"millennium-eon-slot-change", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x12cc},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
        static_cast<std::uint8_t>(expected ^ 0xffU)}}};
    assert(memory.apply(change).accepted);
    const auto revision = memory.revision();
    assert(!slots.restore(1, memory, 0x3000, game, {0x4000, 0, 1, true}));
    assert(!slots.restore(2, memory, 0x3000, game, {0x4000, 0, 1, false}));
    assert(!slots.restore(2, memory, 0x3000, game, {0x4000, 0, 2, true}));
    assert(memory.revision() == revision);
    assert(slots.restore(2, memory, 0x3000, game, {0x4000, 0, 1, true}));
    assert(memory.read_dos_owned_byte(0x3000, 0x12cc) == expected);

    // Exercise the same admitted callback, virtual DOS return, slot store and
    // panel-return stages as the live dispatcher. Only input and memory are
    // synthetic; the executable and all code checks come from the supplied game.
    auto live = memory;
    MillenniumDosEonSlotStore live_slots;
    const auto select = [&](bool load) {
        NativeRuntimeEffectBatch input{"millennium-slot-input-" + std::to_string(live.revision()), true, {}};
        for (const auto& [at, value] : {std::pair{0x75a6U, 0x1fU}, {0x75a7U, 0x32U},
                {0x75a8U, 8U}, {0x75acU, 0U}, {0x75adU, 0U}, {0x75aeU, 0U},
                {0x75a9U, load ? 0xf4U : 0xf8U}, {0x75aaU, load ? 0x19U : 0x11U},
                {0x75abU, 0x75U}, {0xda13U, 2U}, {0x07d8U, 0U}})
            input.effects.push_back({input.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(value)});
        assert(live.apply(input).accepted);
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = 0x3000; prior.eon_owned = true;
        prior.map_navigation = true;
        prior.next_instruction = 0x76e8;
        prior.next_target = prior.cx = load ? 0x7519 : 0x7511;
        const auto cursor = begin_millennium_dos_file_panel_slot(game, live, prior);
        assert(cursor && cursor->slot == 2 && cursor->load == load);
        const auto request = resume_millennium_dos_file_panel_slot(game, live, *cursor);
        assert(request && request->slot == 2);
        return std::pair{prior, *request};
    };
    const auto [save_start, create] = select(false);
    assert(live_slots.capture(2, game, live, 0x3000));
    const auto created = complete_millennium_dos_file_access(live, 0x3000, game, create,
        {create.dos_wrapper, 1, false});
    assert(created && created->instruction == 0xc6ea);
    auto save_step = save_start;
    save_step.next_instruction = created->instruction; save_step.next_target = 0;
    const auto* captured = live_slots.find(2);
    assert(captured);
    const auto saved = finish_millennium_dos_save_writer(game, live, save_step, *captured, true);
    assert(saved);
    const auto save_return = finish_millennium_dos_save_panel_return(game, live, *saved);
    assert(save_return && advance_millennium_dos_save_panel_restore_bounds(game, live, *save_return));
    const auto [load_start, open] = select(true);
    const auto opened = complete_millennium_dos_file_access(live, 0x3000, game, open,
        {open.dos_wrapper, 1, false});
    assert(opened && opened->instruction == 0xc7fa);
    assert(live_slots.restore(2, live, 0x3000, game, {0x4000, 0, 1, true}));
    auto load_step = load_start;
    load_step.next_instruction = 0xc955; load_step.next_target = 0x9cdd;
    const auto live_load_done = finish_millennium_dos_save_panel_return(game, live, load_step);
    assert(live_load_done && advance_millennium_dos_save_panel_restore_bounds(game, live, *live_load_done));
}
} // namespace eon::test

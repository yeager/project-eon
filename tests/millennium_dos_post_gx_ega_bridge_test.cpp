#include "data/zip_archive.hpp"
#include "data/sha256.hpp"
#include "engine/millennium_dos_post_gx_ega_bridge_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_record_render_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_video_workspace_eon.hpp"
#include "engine/millennium_dos_title_mcga_function_nineteen_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"
#include "engine/millennium_dos_gx_mode4_planar.hpp"
#include "engine/millennium_dos_gx_type_two_decode.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <vector>

namespace {
void require(const bool ok, const std::source_location where = std::source_location::current()) {
    if (!ok) throw std::runtime_error("Post-GX EGA bridge test failed at line "
        + std::to_string(where.line()));
}
}

int main(const int argc, char** argv) {
    require(argc == 2);
    using namespace eon;
    const auto archive = ZipArchive::open_verified(
        std::filesystem::path(argv[1]) / "Millennium-Return-to-Earth_DOS_EN.zip",
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123");
    const auto asset = [&](const char* name) {
        const auto entry = std::find_if(archive.entries().begin(), archive.entries().end(),
            [&](const auto& item) { return item.name == name; });
        require(entry != archive.entries().end());
        return archive.extract(*entry);
    };
    const auto game = asset("millennium-return-to-earth-2-2/2200AD.EXE");
    {
        const auto title = asset("millennium-return-to-earth-2-2/TITLES.EXE");
        const auto mcga = asset("millennium-return-to-earth-2-2/MCGA.BIN");
        NativeRuntimeMemory owned;
        NativeRuntimeEffectBatch init{"mcga-title-real-media-fixture", true, {}};
        const auto put = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
            init.effects.push_back({init.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (std::size_t i = 0; i < title.size(); ++i)
            put(0x2000, static_cast<std::uint16_t>(i + 0x100U),
                i + 0x100U == 0xff1 ? 0 : i + 0x100U == 0xff2 ? 0x20 : title[i]);
        for (std::size_t i = 0; i < mcga.size(); ++i)
            put(0x4000, static_cast<std::uint16_t>(i), mcga[i]);
        require(owned.apply(init).accepted);
        MillenniumDosVideoDriverEonCheckpoint driver;
        driver.driver_kind = MillenniumDosVideoDriverKind::mcga;
        driver.load_segment = driver.vector_segment = 0x4000;
        driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded
            = driver.eon_owned_vector_installed = true;
        const MillenniumDosParagraphAllocation scratch{1, 1, 0x8000, 0x100};
        const auto result = execute_millennium_dos_title_mcga_function_nineteen(
            mcga, title, driver, 1, 0x2000, scratch, owned);
        require(result.count == 255 && result.dac_writes.size() == 255
            && result.dac_writes.front().index == 0 && result.dac_writes.back().index == 254
            && result.eon_black_dac_prefix && owned.apply(result.effects).accepted);
    }
    const auto driver_bytes = asset("millennium-return-to-earth-2-2/EGA640.BIN");
    const auto gx = asset("millennium-return-to-earth-2-2/GX.LIB");
    require(to_hex(sha256(gx)) == "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f");
    const auto record = std::span(gx).subspan(6, 3461);
    const auto decoded = decode_millennium_dos_gx_type_two(record);
    const auto compressed = static_cast<unsigned>(record[0x1a])
        | (static_cast<unsigned>(record[0x1b]) << 8U);
    const auto table_offset = 28U + compressed + ((record[0] & 1U) ? 0x300U : 0U)
        + static_cast<unsigned>(record[1]) + 1U;
    require(table_offset < record.size());
    const auto table = record.subspan(table_offset,
        std::min<std::size_t>(256, record.size() - table_offset));
    const auto planar = millennium_dos_gx_mode4_planar(decoded.indices, 33, 240, table);
    require(planar && planar->plane_stride == 1980 && to_hex(sha256(planar->bytes))
        == "a72878aacedc281f0f21430552168d769c0fe90b8eeb629329c92f1c9d56da48");
    MillenniumDosVideoDriverEonCheckpoint driver;
    driver.driver_kind = MillenniumDosVideoDriverKind::ega640;
    driver.load_segment = driver.vector_segment = 0x4000;
    driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded
        = driver.eon_owned_vector_installed = true;
    MillenniumDosPostGxCallerPreparationCheckpoint caller;
    caller.generation = 1; caller.game_segment = 0x2000; caller.ax = 6;
    MillenniumDosPostGxRecordRenderCheckpoint render;
    render.generation = 1; render.game_segment = 0x2000;
    render.decoded_segment = 0x5000; render.planar_segment = 0x6000;
    render.width = 33; render.height = 240; render.plane_stride = 1980;
    MillenniumDosParagraphAllocation scratch{1, 7, 0x8000, 0x100};
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"synthetic-owned-bridge-fixture", true, {}};
    const auto put = [&](const std::uint16_t segment, const std::uint16_t offset,
        const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    std::vector<std::uint8_t> image(65536);
    std::copy(game.begin(), game.end(), image.begin() + 0x100);
    const auto set_word = [&](const std::uint16_t offset, const std::uint16_t value) {
        image[offset] = static_cast<std::uint8_t>(value);
        image[offset + 1U] = static_cast<std::uint8_t>(value >> 8U);
    };
    set_word(0x4348, 33); set_word(0x434a, 240);
    set_word(0x434c, 0); set_word(0x434e, render.planar_segment);
    set_word(0x4354, 0x4348); set_word(0x4356, caller.game_segment);
    set_word(0x435a, 0); set_word(0x435c, 0);
    set_word(0x4362, render.width); set_word(0x4364, render.height);
    for (std::size_t i = 0x100; i < image.size(); ++i)
        put(caller.game_segment, static_cast<std::uint16_t>(i), image[i]);
    // The Eon function-zero count-one policy writes $008a=1.
    for (std::size_t i = 0; i < driver_bytes.size(); ++i)
        put(driver.load_segment, static_cast<std::uint16_t>(i),
            i == 0x8a ? std::uint8_t{1} : driver_bytes[i]);
    for (std::size_t i = 0; i < planar->bytes.size(); ++i)
        put(render.planar_segment, static_cast<std::uint16_t>(i), planar->bytes[i]);
    put(0, 0x244, 0); put(0, 0x245, 0);
    put(0, 0x246, 0); put(0, 0x247, 0x40);
    require(memory.apply(batch).accepted);
    {
        const auto mcga = asset("millennium-return-to-earth-2-2/MCGA.BIN");
        auto mcga_memory = memory;
        NativeRuntimeEffectBatch init{"mcga-prefix-fixture", true, {}};
        const auto put_byte = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
            init.effects.push_back({init.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (std::size_t i = 0; i < mcga.size(); ++i)
            // Eon function-zero count-one stores the MCGA buffer count at $ac.
            put_byte(0x4000, static_cast<std::uint16_t>(i), i == 0xac ? std::uint8_t{1} : mcga[i]);
        // Use the same caller preparation as the EGA test, preserving the
        // actual first-render descriptor and all its pointed-to words.
        require(mcga_memory.apply(init).accepted);
        // Exercise the selected-colony geometry with the real GX records.
        // This is an isolated source/renderer fixture, not a live colony.
        for (unsigned index = 0x26; index <= 0x37; ++index) {
            auto selected_memory = mcga_memory;
            const auto directory = 0x4bd3cU + 12U * index;
            const auto offset = static_cast<unsigned>(gx[directory])
                | (static_cast<unsigned>(gx[directory + 1U]) << 8U)
                | (static_cast<unsigned>(gx[directory + 2U]) << 16U);
            const auto end_at = directory + 12U;
            const auto end = static_cast<unsigned>(gx[end_at])
                | (static_cast<unsigned>(gx[end_at + 1U]) << 8U)
                | (static_cast<unsigned>(gx[end_at + 2U]) << 16U);
            require(end > offset + 28U && end <= gx.size());
            NativeRuntimeEffectBatch fixture{"selected-colony-fixture-" + std::to_string(index), true, {}};
            const auto byte = [&](std::uint16_t seg, std::uint16_t at, std::uint8_t v) {
                fixture.effects.push_back({fixture.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, seg, at},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, v});
            };
            const auto word = [&](std::uint16_t seg, std::uint16_t at, std::uint16_t v) {
                byte(seg, at, v); byte(seg, at + 1U, v >> 8U);
            };
            word(0x2000, 0x010a, 0); word(0x2000, 0x010c, 0x5000);
            word(0x2000, 0x010e, 0); word(0x2000, 0x0110, 0x6000);
            word(0x2000, 0x1058, 0); word(0x2000, 0x105a, 0x7000);
            word(0x2000, 0x4109, 3); word(0x2000, 0x55ac, 3);
            byte(0x2000, 0xda05, 1);
            for (unsigned i = offset; i < end; ++i) byte(0x7000, i - offset, gx[i]);
            for (unsigned i = 0; i < 64000; ++i) byte(0xa000, i, 0);
            require(selected_memory.apply(fixture).accepted);
            MillenniumDosPostGxRecordLoadCheckpoint loaded;
            loaded.generation = 1; loaded.game_segment = 0x2000; loaded.index = index;
            loaded.buffer_segment = 0x7000; loaded.source_offset = offset;
            loaded.payload_bytes = end - offset - 28U;
            const auto rendered = MillenniumDosPostGxRecordRenderEon::execute(
                game, gx, loaded, 0x5000, 0x1000, 0x6000, 0x0fa1, selected_memory);
            if (!rendered.accepted) std::cerr << "selected " << index << ": " << rendered.error << '\n';
            require(rendered.accepted && rendered.checkpoint.mcga);
            require(selected_memory.apply(rendered.effects).accepted);
            const auto prep = MillenniumDosPostGxCallerPreparationEon::execute(
                game, rendered.checkpoint, selected_memory);
            require(prep.accepted && selected_memory.apply(prep.effects).accepted);
            const auto selected_prefix = execute_millennium_dos_post_gx_mcga_prefix(
                game, mcga, prep.checkpoint, 0x4000, scratch, selected_memory);
            require(selected_memory.apply(selected_prefix.effects).accepted);
            const auto selected_call = execute_millennium_dos_post_gx_mcga_next(
                game, mcga, selected_prefix, selected_memory);
            const auto selected_copy = execute_millennium_dos_post_gx_mcga_copy(mcga, selected_call, selected_memory);
            const auto selected_return = MillenniumDosPostGxEgaReturnEon::execute_game_comparison(
                game, 1, 0x2000, selected_memory);
            require(selected_copy.return_ip == 0x5b85 && selected_return.accepted
                && !selected_return.checkpoint.value_changed && selected_return.checkpoint.ax == 3);
        }
        auto prepared = MillenniumDosPostGxCallerPreparationEon::execute(game, render, mcga_memory);
        if (!prepared.accepted) std::cerr << prepared.error << '\n';
        require(prepared.accepted && mcga_memory.apply(prepared.effects).accepted);
        auto prefix = execute_millennium_dos_post_gx_mcga_prefix(
            game, mcga, prepared.checkpoint, 0x4000, scratch, mcga_memory);
        require(prefix.setup.initial_registers.cx == 0x4000
            && prefix.setup.initial_registers.es == 0x2000
            && prefix.setup.word_reads.size() == 5 && prefix.setup.byte_reads.size() == 2);
        require(mcga_memory.apply(prefix.effects).accepted);
        const auto next = execute_millennium_dos_post_gx_mcga_next(game, mcga, prefix, mcga_memory);
        require(next.generation == 1 && next.game_segment == 0x2000
            && next.driver_segment == 0x4000);
        const auto copied = execute_millennium_dos_post_gx_mcga_copy(mcga, next, mcga_memory);
        require(copied.generation == 1 && copied.return_ip == 0x5b85);
        if (!copied.bytes_written) require(next.outcome.instruction_boundary == 0x07a0);
        const auto returned = MillenniumDosPostGxEgaReturnEon::execute_game_comparison(
            game, copied.generation, copied.game_segment, mcga_memory);
        require(returned.accepted && returned.checkpoint.ax == 1
            && returned.checkpoint.next_instruction == 0xd52c);
        if (!returned.effects.effects.empty()) require(mcga_memory.apply(returned.effects).accepted);
        NativeRuntimeEffectBatch owner{"mcga-video-owner-fixture", true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, 0x2000, 0xd513},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x2000}}};
        require(mcga_memory.apply(owner).accepted);
        MillenniumDosPostGxFinalVideoReturnCheckpoint video{};
        video.generation = 1; video.game_segment = 0x2000; video.driver_segment = 0x4000;
        video.driver_boundary = video.next_address = 0xb67;
        auto mcga_driver = driver;
        mcga_driver.driver_kind = MillenniumDosVideoDriverKind::mcga;
        const MillenniumDosParagraphAllocation workspace{1, 8, 0x9000, 0x100};
        const auto stage = execute_millennium_dos_post_gx_mcga_video_workspace(
            mcga, video, mcga_driver, workspace, mcga_memory);
        require(stage.next_address == 0xb9c && stage.source_segment == 0x2000
            && mcga_memory.apply(stage.effects).accepted);
        const auto frame = prepare_millennium_dos_post_gx_mcga_interrupt_frame(
            game, mcga, stage, workspace, mcga_memory);
        const auto cleared = clear_millennium_dos_post_gx_mcga_workspace(mcga, stage, mcga_memory, false);
        require(cleared.next_address == 0xbbd && cleared.scratch_segment == workspace.segment);
        require(mcga_memory.apply(cleared.effects).accepted);
        for (unsigned row = 0; row < 2; ++row) {
            const auto count = static_cast<unsigned>(mcga_memory.read_dos_owned_byte(0x4000, 0xb5c).value())
                | (static_cast<unsigned>(mcga_memory.read_dos_owned_byte(0x4000, 0xb5d).value()) << 8U);
            for (unsigned i = 0; i < count * 3U; ++i)
                require(mcga_memory.read_dos_owned_byte(workspace.segment,
                    static_cast<std::uint16_t>(stage.workspace_sp + row * stage.aligned_length + i)) == 0);
        }
        bool rejected = false;
        try { (void)clear_millennium_dos_post_gx_mcga_workspace(mcga, stage, mcga_memory, true); }
        catch (const std::runtime_error&) { rejected = true; }
        require(rejected);
        const auto accumulated = accumulate_millennium_dos_post_gx_mcga_workspace(mcga, cleared, mcga_memory);
        require(accumulated.next_address == 0xbef && accumulated.accumulation_ah != 0
            && accumulated.accumulation_bh != 0);
        // The default BH=0 branch skips the accumulation loop.
        require((stage.bx >> 8U) == 0 && accumulated.effects.effects.empty()
            && accumulated.accumulation_ah == 1 && accumulated.accumulation_bh == 1);
        const auto dac = finish_millennium_dos_post_gx_mcga_empty_dac(mcga, accumulated, mcga_memory);
        require(dac.next_address == 0xc07);
        MillenniumDosPostGxMcgaDacPolicy dac_policy;
        bool no_tick = false;
        try { (void)resume_millennium_dos_post_gx_mcga_empty_dac(dac, dac_policy, 0); }
        catch (const std::runtime_error&) { no_tick = true; }
        require(no_tick && !dac_policy.index);
        const auto dac_return = resume_millennium_dos_post_gx_mcga_empty_dac(dac, dac_policy, 1);
        require(apply_millennium_dos_post_gx_mcga_zero_dac(dac_return, mcga_memory, dac_policy));
        require(dac_policy.black_entries[static_cast<std::uint8_t>(stage.bx)]);
        auto corrupted_palette = mcga_memory;
        NativeRuntimeEffectBatch corrupt_palette{"mcga-palette-corruption",true,{{1,
            {NativeRuntimeAddressSpace::dos_segmented,workspace.segment,
                static_cast<std::uint16_t>(stage.workspace_sp+stage.aligned_length)},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,1}}};
        require(corrupted_palette.apply(corrupt_palette).accepted);
        auto rejected_palette=dac_policy;
        require(!apply_millennium_dos_post_gx_mcga_zero_dac(dac_return,corrupted_palette,rejected_palette));
        require(dac_return.next_address == 0xc82 && dac_policy.index == (stage.bx & 0xffU)
            && dac_policy.last_retrace_tick == 1);
        const auto handler_return = return_millennium_dos_post_gx_mcga_handler(mcga, dac_return, mcga_memory);
        require(handler_return.next_address == 0xc87 && handler_return.effects.effects.empty());
        const auto dispatcher = resume_millennium_dos_post_gx_mcga_dispatcher(mcga, handler_return, mcga_memory);
        require(dispatcher.next_address == 0x12 && dispatcher.effects.effects.empty());
        const auto interrupt_return = return_millennium_dos_post_gx_mcga_interrupt(frame, dispatcher, mcga_memory);
        require(interrupt_return.checkpoint.next_address == 0xd52b
            && interrupt_return.wrapper_registers_restored && interrupt_return.flags_restored);
        auto returned_memory = mcga_memory;
        require(returned_memory.apply(interrupt_return.effects).accepted
            && returned_memory.read_dos_owned_byte(0x4000, 0x1e4) == 0);
        bool duplicate_return = false;
        try { (void)return_millennium_dos_post_gx_mcga_interrupt(frame, dispatcher, returned_memory); }
        catch (const std::runtime_error&) { duplicate_return = true; }
        require(duplicate_return);
        auto detached = dispatcher;
        ++detached.generation;
        bool detached_return = false;
        try { (void)return_millennium_dos_post_gx_mcga_interrupt(frame, detached, mcga_memory); }
        catch (const std::runtime_error&) { detached_return = true; }
        require(detached_return);
        auto corrupted_stack = mcga_memory;
        NativeRuntimeEffectBatch corrupt{"mcga-return-corruption", true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, workspace.segment, 0xfec},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x13}}};
        require(corrupted_stack.apply(corrupt).accepted);
        bool bad_stack = false;
        try { (void)resume_millennium_dos_post_gx_mcga_dispatcher(mcga, handler_return, corrupted_stack); }
        catch (const std::runtime_error&) { bad_stack = true; }
        require(bad_stack);
        bool bad_return = false;
        try { (void)return_millennium_dos_post_gx_mcga_handler(mcga, cleared, mcga_memory); }
        catch (const std::runtime_error&) { bad_return = true; }
        require(bad_return);
        MillenniumDosPostGxMcgaDacPolicy scheduled;
        require(select_millennium_dos_post_gx_mcga_dac_index(dac, scheduled));
        require(!select_millennium_dos_post_gx_mcga_dac_index(dac, scheduled));
        require(!scheduled.retrace(dac.generation + 1U, 1));
        require(!scheduled.retrace(dac.generation, 0));
        require(resume_millennium_dos_post_gx_mcga_empty_dac(dac, scheduled, 2).next_address == 0xc82);
        require(!scheduled.retrace(dac.generation, 2));
        require(select_millennium_dos_post_gx_mcga_dac_index(dac, scheduled));
        require(!select_millennium_dos_post_gx_mcga_dac_index(dac, scheduled));
        require(!scheduled.retrace(dac.generation, 2));
        require(resume_millennium_dos_post_gx_mcga_empty_dac(dac, scheduled, 3).next_address == 0xc82);
        auto stale = dac;
        ++stale.generation;
        bool stale_rejected = false;
        try { (void)resume_millennium_dos_post_gx_mcga_empty_dac(stale, scheduled, 3); }
        catch (const std::runtime_error&) { stale_rejected = true; }
        require(stale_rejected && scheduled.last_retrace_tick == 3);
        auto nonzero_bh = cleared;
        nonzero_bh.bx = static_cast<std::uint16_t>((nonzero_bh.bx & 0xffU) | 0x1000U);
        auto conditional_memory = mcga_memory;
        // Explicit owned input exercises the non-default subtraction loop.
        NativeRuntimeEffectBatch input_fixture{"mcga-accumulation-input-fixture", true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, nonzero_bh.source_segment, nonzero_bh.source_offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x25}}};
        require(conditional_memory.apply(input_fixture).accepted);
        const auto conditional = accumulate_millennium_dos_post_gx_mcga_workspace(mcga, nonzero_bh, conditional_memory);
        require(!conditional.effects.effects.empty() && conditional_memory.apply(conditional.effects).accepted);
        require(conditional_memory.read_dos_owned_byte(nonzero_bh.scratch_segment, nonzero_bh.workspace_sp) == 5);
        require(conditional_memory.read_dos_owned_byte(nonzero_bh.scratch_segment,
            static_cast<std::uint16_t>(nonzero_bh.workspace_sp + nonzero_bh.aligned_length)) == 2);
        rejected = false;
        try { (void)accumulate_millennium_dos_post_gx_mcga_workspace(mcga, accumulated, mcga_memory); }
        catch (const std::runtime_error&) { rejected = true; }
        require(rejected);
    }
    const auto run = [&] {
        return MillenniumDosPostGxEgaBridgeEon::execute(
            game, driver_bytes, driver, caller, render, scratch, memory);
    };
    const auto result = run();
    if (!result.outcome) std::cerr << result.error << '\n';
    require(result.outcome.has_value());
    require(result.outcome->driver_entry_sp == 0x0fec
        && result.outcome->prepared.source_segment == render.planar_segment
        && result.outcome->prepared.source_height == 33
        && result.outcome->prepared.source_width == 240
        && result.outcome->alignment.endpoint
            == MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary
        && result.outcome->eon_owned && !result.outcome->original_execution_observed);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto copied = MillenniumDosPostGxEgaCopyEon::execute(
        driver_bytes, *result.outcome, render, vga, memory);
    if (!copied.outcome) std::cerr << copied.error << '\n';
    require(copied.outcome && copied.outcome->copy.writes.size() == 7920
        && copied.outcome->port_writes.size() == 8U + 4U * copied.outcome->checkpoint.height);
    auto display_memory = memory;
    require(display_memory.apply(copied.outcome->effects).accepted);
    {
        // Exercise the admitted aligned transfer with a partial right edge.
        // The plane-copy session preserves the destination bits outside $c0.
        auto sprite = *result.outcome;
        MillenniumDosVideoFunctionSixEgaSetupOutcome setup;
        setup.next_instruction_address = 0x09fe;
        setup.first_mask = 0xff; setup.second_mask = 0xc0;
        setup.destination_segment = 0xa000; setup.destination_offset = 0;
        setup.source_segment = render.planar_segment;
        setup.source_width_groups = 60; setup.source_row_advance = 0;
        setup.destination_row_advance = 20; setup.copy_byte_count = 59;
        sprite.sprite_setup = setup; sprite.sprite_height = 33;
        sprite.register_select.port_value = 0x1803;
        auto xor_vga = vga;
        xor_vga.ega_mode_graphics_controller_known_mask = 0x12a;
        xor_vga.ega_mode_graphics_controller_registers[3] = 0x18;
        NativeRuntimeEffectBatch mask{"sprite-map-mask-fixture", true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, driver.load_segment, 0x0193},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x0f}}};
        auto sprite_memory = display_memory;
        require(sprite_memory.apply(mask).accepted);
        auto unknown_memory = memory;
        require(unknown_memory.apply(mask).accepted);
        const auto unknown = MillenniumDosPostGxEgaCopyEon::execute_sprite(
            driver_bytes, sprite, xor_vga, unknown_memory);
        require(unknown.outcome && unknown.outcome->checkpoint.planar_write_count == 0
            && unknown.outcome->checkpoint.unknown_planar_write_count == 7920
            && unknown.outcome->effects.effects.empty());
        require(!unknown_memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 59}));
        const auto transfer = MillenniumDosPostGxEgaCopyEon::execute_sprite(
            driver_bytes, sprite, xor_vga, sprite_memory);
        if (!transfer.outcome) std::cerr << transfer.error << '\n';
        require(transfer.outcome && transfer.outcome->checkpoint.width_bytes == 60
            && transfer.outcome->checkpoint.planar_write_count == 7920
            && transfer.outcome->port_writes.size() == 8U + 8U * 33U
            && transfer.outcome->port_writes[2].instruction == 0x0a29
            && transfer.outcome->port_writes[3].instruction == 0x0a3c
            && transfer.outcome->port_writes[3].value == 0xc008);
        const auto source = sprite_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            render.planar_segment, 59});
        const auto previous = sprite_memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 59});
        require(source && previous);
        const auto edge = std::find_if(transfer.outcome->copy.writes.begin(),
            transfer.outcome->copy.writes.end(), [](const auto& write) {
                return write.plane == 0 && write.offset == 59;
            });
        require(edge != transfer.outcome->copy.writes.end()
            && edge->value == static_cast<std::uint8_t>(*previous ^ (*source & 0xc0U)));
    }
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 33; ++row)
            for (unsigned col = 0; col < 60; ++col) {
                const auto value = display_memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                    static_cast<std::uint16_t>(plane), row * 80U + col});
                require(value && *value == planar->bytes[plane * 1980U + row * 60U + col]);
            }
    for (std::uint16_t index = 3; index <= 10; ++index) {
        // The map streams select GX records 3..10. Their descriptors and
        // images use the same aligned geometry as record 2.
        auto map_memory = memory;
        const auto start = static_cast<std::size_t>(gx[0x4bd3c + index * 12])
            | (static_cast<std::size_t>(gx[0x4bd3d + index * 12]) << 8U)
            | (static_cast<std::size_t>(gx[0x4bd3e + index * 12]) << 16U);
        const auto record = std::span(gx).subspan(start);
        const auto decoded = decode_millennium_dos_gx_type_two(record);
        const auto compressed = static_cast<unsigned>(record[0x1a])
            | (static_cast<unsigned>(record[0x1b]) << 8U);
        const auto table_offset = 28U + compressed + ((record[0] & 1U) ? 0x300U : 0U) + record[1] + 1U;
        const auto planes = millennium_dos_gx_mode4_planar(decoded.indices, 167, 320,
            record.subspan(table_offset, 256));
        require(planes && planes->plane_stride == 13360);
        NativeRuntimeEffectBatch setup{"map-record-bridge-" + std::to_string(index), true, {}};
        const auto byte = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        const auto word = [&](std::uint16_t offset, std::uint16_t value) {
            byte(caller.game_segment, offset, static_cast<std::uint8_t>(value));
            byte(caller.game_segment, offset + 1U, static_cast<std::uint8_t>(value >> 8U));
        };
        word(0x4348, 167); word(0x434a, 320); word(0x435a, 33); word(0x435c, 0);
        word(0x4362, 167); word(0x4364, 320);
        for (std::size_t i = 0; i < planes->bytes.size(); ++i)
            byte(render.planar_segment, static_cast<std::uint16_t>(i), planes->bytes[i]);
        require(map_memory.apply(setup).accepted);
        auto map_caller = caller;
        auto map_render = render;
        map_caller.index = map_render.index = index;
        map_render.width = 167; map_render.height = 320; map_render.plane_stride = 13360;
        const auto bridge = MillenniumDosPostGxEgaBridgeEon::execute(
            game, driver_bytes, driver, map_caller, map_render, scratch, map_memory);
        if (!bridge.outcome) std::cerr << bridge.error << '\n';
        require(bridge.outcome.has_value());
        const auto copy = MillenniumDosPostGxEgaCopyEon::execute(
            driver_bytes, *bridge.outcome, map_render, vga, map_memory);
        if (!copy.outcome) std::cerr << copy.error << '\n';
        require(copy.outcome && copy.outcome->checkpoint.index == index
            && copy.outcome->checkpoint.planar_write_count == 53440);
        require(MillenniumDosPostGxEgaReturnEon::execute(
            game, driver_bytes, copy.outcome->checkpoint, map_memory).accepted);
    }
    vga.ega_mode_graphics_controller_known_mask = 0;
    require(!MillenniumDosPostGxEgaCopyEon::execute(
        driver_bytes, *result.outcome, render, vga, memory).outcome);
    scratch.segment = caller.game_segment;
    require(!run().outcome);
    scratch.segment = 0x8000;
    caller.ax = 4;
    require(!run().outcome);
    caller.ax = 6;
    NativeRuntimeEffectBatch corrupt{"corrupt-descriptor", true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, caller.game_segment, 0x4356},
          MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x1234}}};
    require(memory.apply(corrupt).accepted && !run().outcome);
    for (std::uint16_t candidate = 40; candidate <= 73; ++candidate) {
        const auto index = static_cast<std::uint16_t>(candidate == 73 ? 0x6e : candidate == 72 ? 0x57 : candidate);
        caller.index = render.index = index;
        const auto start = static_cast<std::size_t>(gx[0x4bd3c + index * 12])
            | (static_cast<std::size_t>(gx[0x4bd3d + index * 12]) << 8U)
            | (static_cast<std::size_t>(gx[0x4bd3e + index * 12]) << 16U);
        const auto record = std::span(gx).subspan(start);
        const auto source_word = [&](std::size_t offset) {
            return static_cast<std::uint16_t>(record[offset] | (record[offset + 1U] << 8U));
        };
        const std::uint16_t width = source_word(0x16);
        const std::uint16_t height = source_word(0x18);
        if (index <= 55) require(width == 7 && height == 85);
        if (index == 0x57) require(width == 72 && height == 120);
        if (index == 0x6e) require(start == 0x3a0dd && width == 167 && height == 320
            && to_hex(sha256(record.first(28))) == "a710220a8f313bc10748245ef9a88bb44f30a131b8752498516fa2b6aefdf7bb");
        const auto stride = static_cast<std::uint16_t>(width * ((height + 3U) / 4U));
        render.planar_segment = index == 59 ? 0x7000 : 0x6000;
        render.width = width; render.height = height; render.plane_stride = stride;
        const auto decoded = decode_millennium_dos_gx_type_two(record);
        const auto compressed = static_cast<unsigned>(record[0x1a]) | (static_cast<unsigned>(record[0x1b]) << 8U);
        const auto table_offset = 28U + compressed + ((record[0] & 1U) ? 0x300U : 0U) + record[1] + 1U;
        const auto planes = millennium_dos_gx_mode4_planar(decoded.indices, width, height,
            record.subspan(table_offset, 256));
        require(planes && planes->plane_stride == stride);
        batch = {"panel-geometry-bridge-" + std::to_string(index), true, {}};
        const auto word = [&](std::uint16_t offset, std::uint16_t value) {
            put(caller.game_segment, offset, static_cast<std::uint8_t>(value));
            put(caller.game_segment, offset + 1U, static_cast<std::uint8_t>(value >> 8U));
        };
        const auto descriptor = static_cast<std::size_t>(0x55b0U + index * 6U - 0x100U);
        const auto first = static_cast<std::uint16_t>(game[descriptor] | (game[descriptor + 1] << 8U));
        const auto second = static_cast<std::uint16_t>(game[descriptor + 2] | (game[descriptor + 3] << 8U));
        if (index == 0x57) require(first == 1 && second == 109 && game[descriptor + 4] == 0);
        if (index == 0x6e) {
            require(first == 0 && second == 33 && game[descriptor + 4] == 2);
            word(0x4109, 2);
        }
        word(0x4356, caller.game_segment); word(0x434e, render.planar_segment);
        word(0x4348, width); word(0x434a, height);
        word(0x435a, second); word(0x435c, first); word(0x4362, width); word(0x4364, height);
        const auto row_bytes = static_cast<unsigned>((height + (first & 3U) + 3U) / 4U);
        const bool aligned = (first & 3U) == 0;
        if (index >= 56) {
            for (std::uint16_t plane = 0; plane < 4; ++plane)
                for (unsigned row = 0; row < width; ++row)
                    for (unsigned col = 0; col < row_bytes; ++col)
                        batch.effects.push_back({batch.effects.size() + 1U,
                            {NativeRuntimeAddressSpace::ega_planar, plane,
                                (static_cast<unsigned>(second) + row) * 80U + first / 4U + col},
                            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
        }
        for (std::size_t i = 0; i < planes->bytes.size(); ++i)
            put(render.planar_segment, static_cast<std::uint16_t>(i), planes->bytes[i]);
        if (index >= 56 && index != 0x57)
            put(render.planar_segment, static_cast<std::uint16_t>(4U * stride), 0);
        // The unaligned $ac9 read decrements the source pointer before
        // loading its first byte. Own that wrapped DS:$ffff byte explicitly.
        if (index != 59) put(render.planar_segment, 0xffff, 0x5a);
        require(memory.apply(batch).accepted);
        const auto geometry = run();
        if (!geometry.outcome) std::cerr << geometry.error << '\n';
        require(geometry.outcome.has_value());
        if (index == 60) {
            auto detached_render = render;
            ++detached_render.height;
            require(!MillenniumDosPostGxEgaBridgeEon::execute(
                game, driver_bytes, driver, caller, detached_render, scratch, memory).outcome);
            auto changed = memory;
            NativeRuntimeEffectBatch altered{"high-gx-descriptor-corruption", true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, caller.game_segment, 0x55b0U + index * 6U},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(first + 1U)}}};
            require(changed.apply(altered).accepted);
            require(!MillenniumDosPostGxEgaBridgeEon::execute(
                game, driver_bytes, driver, caller, render, scratch, changed).outcome);
            auto unknown = caller;
            unknown.index = detached_render.index = 72;
            require(!MillenniumDosPostGxEgaBridgeEon::execute(
                game, driver_bytes, driver, unknown, detached_render, scratch, memory).outcome);
        }
        vga.ega_mode_graphics_controller_known_mask = 0x17f;
        vga.ega_mode_graphics_controller_registers[3] = 0x18;
        vga.ega_mode_graphics_controller_registers[6] = 5;
        vga.ega_mode_graphics_controller_registers[8] = 0xff;
        const auto transfer = index >= 56 && aligned
            ? MillenniumDosPostGxEgaCopyEon::execute(driver_bytes, *geometry.outcome, render, vga, memory)
            : MillenniumDosPostGxEgaCopyEon::execute_sprite_unaligned(
                driver_bytes, *geometry.outcome, vga, memory);
        if (!transfer.outcome) std::cerr << transfer.error << '\n';
        require(transfer.outcome.has_value());
        if (index == 0x57) {
            // The final LODSW reads one byte past the planar image.
            // The trailing mask excludes every bit of that byte.
            require(!memory.read_dos_owned_byte(render.planar_segment, static_cast<std::uint16_t>(4U * stride)));
            require(transfer.outcome->checkpoint.ignored_unowned_source_byte_count == 1);
            auto owned = memory;
            NativeRuntimeEffectBatch edge{"gx57-masked-source-byte", true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, render.planar_segment, 4U * stride},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0xff}}};
            require(owned.apply(edge).accepted);
            const auto with_byte = MillenniumDosPostGxEgaCopyEon::execute_sprite_unaligned(
                driver_bytes, *geometry.outcome, vga, owned);
            require(with_byte.outcome && with_byte.outcome->checkpoint.ignored_unowned_source_byte_count == 0
                && with_byte.outcome->effects.effects.size() == transfer.outcome->effects.effects.size());
            for (std::size_t i = 0; i < with_byte.outcome->effects.effects.size(); ++i)
                require(with_byte.outcome->effects.effects[i].value == transfer.outcome->effects.effects[i].value);
        }
        require(transfer.outcome->checkpoint.height == width
            && transfer.outcome->checkpoint.planar_write_count > 0
            && transfer.outcome->checkpoint.planar_write_count + (index >= 56 && aligned ? 3U : 0U)
                == transfer.outcome->effects.effects.size()
            && !transfer.outcome->effects.effects.empty());
        auto display = memory;
        require(display.apply(transfer.outcome->effects).accepted);
        if (index >= 50 && index <= 55) {
            auto checkpoint = transfer.outcome->checkpoint;
            checkpoint.index = index;
            require(!aligned && checkpoint.destination_offset == second * 80U + first / 4U
                && checkpoint.width_bytes == row_bytes && checkpoint.height == width);
            require(MillenniumDosPostGxEgaReturnEon::execute(
                game, driver_bytes, checkpoint, display).accepted);
        }
        if (index >= 56) {
            auto checkpoint = transfer.outcome->checkpoint;
            checkpoint.index = index;
            if (index == 0x6e) {
                require(aligned && first == 0 && second == 33
                    && checkpoint.destination_offset == 2640 && checkpoint.width_bytes == 80
                    && checkpoint.height == 167 && checkpoint.planar_write_count == 53440
                    && checkpoint.port_write_count == 676);
            }
            require(checkpoint.destination_offset == second * 80U + first / 4U
                && checkpoint.width_bytes == row_bytes && checkpoint.height == width
                && checkpoint.planar_write_count == 4U * row_bytes * width);
            if (aligned) {
                const auto edge = (height & 3U) != 0;
                require(checkpoint.port_write_count == 8U + (edge ? 8U : 4U) * width
                    && transfer.outcome->setup.second_mask == (edge ? (0xffU << (8U - 2U * (height & 3U))) & 0xffU : 0U));
            }
            require(MillenniumDosPostGxEgaReturnEon::execute(
                game, driver_bytes, checkpoint, display).accepted);
        }
        if (index == 59) {
            auto checkpoint = transfer.outcome->checkpoint;
            checkpoint.index = index;
            require(checkpoint.destination_offset == 8516 && checkpoint.width_bytes == 8
                && checkpoint.height == 18 && checkpoint.planar_write_count == 576
                && checkpoint.ignored_unowned_source_byte_count == 1);
            require(MillenniumDosPostGxEgaReturnEon::execute(
                game, driver_bytes, checkpoint, display).accepted);
            auto owned = memory;
            NativeRuntimeEffectBatch ignored{"gx59-ignored-source", true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, render.planar_segment, 0xffff},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0xff}}};
            require(owned.apply(ignored).accepted);
            const auto with_byte = MillenniumDosPostGxEgaCopyEon::execute_sprite_unaligned(
                driver_bytes, *geometry.outcome, vga, owned);
            require(with_byte.outcome && with_byte.outcome->checkpoint.ignored_unowned_source_byte_count == 0
                && with_byte.outcome->effects.effects.size() == transfer.outcome->effects.effects.size());
            for (std::size_t i = 0; i < with_byte.outcome->effects.effects.size(); ++i)
                require(with_byte.outcome->effects.effects[i].value == transfer.outcome->effects.effects[i].value);
        }
    }
}

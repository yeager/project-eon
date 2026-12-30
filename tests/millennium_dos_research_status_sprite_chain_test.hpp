#pragma once

#include "engine/millennium_dos_research_status_sprite_geometry.hpp"
#include "engine/millennium_dos_post_gx_record_load_eon.hpp"
#include "engine/millennium_dos_post_gx_record_render_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_bridge_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_research_status_ega_unaligned.hpp"
#include "engine/millennium_dos_research_status_ega_aligned_edge.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include "millennium_dos_research_status_ega_unaligned_test.hpp"
#include "millennium_dos_research_status_ega_aligned_edge_test.hpp"
#include <cassert>
#include <iostream>

// Controlled owned state with original EXE, GX and EGA driver bytes.
inline void test_millennium_dos_research_status_sprite_chain_impl(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
    std::span<const std::uint8_t> driver_bytes, std::span<const std::uint8_t> title) {
    using namespace eon;
    test_millennium_dos_research_status_ega_unaligned(driver_bytes);
    test_millennium_dos_research_status_ega_aligned_edge(driver_bytes);
    constexpr std::uint16_t cs = 0x4000;
    for (const unsigned scenario : {0U, 1U, 2U, 3U, 4U}) {
    const bool unaligned = scenario == 1 || scenario == 2;
    const bool partial_first = scenario == 2;
    const bool aligned_edge = scenario == 3 || scenario == 4;
    const unsigned selector = scenario == 4 ? 10U : partial_first || aligned_edge ? 8U : 2U;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-sprite-chain", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x801fU, 0x12bU}, {0x7c68U, 0xaaU},
             {0x5a9cU, 0x21U}, {0x5916U + 4U * (selector - 1U), 4U}, {0x5b04U, 0x0bU}, {0x44a6U, 0xe3U},
             {0x4589U, 0x3eU}, {0x45ceU, 0x14cU}, {0x48f5U, 140U},
             {0x053aU, 32U}, {0x0574U, 34U}, {0x0596U, 20U},
             {0x5b1fU, 27U}, {0x5b3aU, 0x5fU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, W::byte, game[start - 0x100U + i]);
    put(cs, 0xda20, W::word, 0x12cc); put(cs, 0x1302, W::word, 0x1d);
    put(cs, 0x1300, W::word, 0); put(cs, 0x1306, W::byte, 0);
    put(cs, 0x283c, W::word, selector - 1U); put(cs, 0x7bfa, W::word, selector);
    put(cs, 0x55ae, W::byte, 0); put(cs, 0xda05, W::byte, 4);
    put(cs, 0x105c, W::word, 180);
    put(cs, 0x010a, W::word, 0); put(cs, 0x010c, W::word, 0x8000);
    put(cs, 0x010e, W::word, 0); put(cs, 0x0110, W::word, 0x9000);
    put(cs, 0x434c, W::word, 0); put(cs, 0x434e, W::word, 0x9000);
    put(cs, 0x1046, W::word, 0); put(cs, 0x1048, W::word, 0x6000);
    put(cs, 0x1058, W::word, 0); put(cs, 0x105a, W::word, 0x7000);
    put(cs, 0x4354, W::word, 0x4348); put(cs, 0x4356, W::word, cs);
    put(cs, 0x4358, W::word, 0);
    put(cs, 0x4360, W::word, aligned_edge ? 2 : unaligned && !partial_first ? 3 : 0);
    put(cs, 0x4350, W::word, 0); put(cs, 0x4352, W::word, 0x87d0);
    put(cs, 0x435e, W::word, 0); put(cs, 0x4366, W::word, 0);
    put(cs, 0x4109, W::word, 3); put(cs, 0x55ac, W::word, 3);
    put(cs, 0x4368, W::byte, 4);
    for (unsigned i = 0; i < driver_bytes.size(); ++i)
        put(0x5800, i, W::byte, i == 0x8a ? 1 : driver_bytes[i]);
    put(0, 0x0244, W::word, 0); put(0, 0x0246, W::word, 0x5800);
    for (unsigned i = 0; i < 2160; ++i) put(0x6000, i, W::byte, gx[0x4bd3cU + i]);
    assert(memory.apply(setup).accepted);
    const MillenniumDosResearchPanelCheckpoint panel{MillenniumDosResearchPanelPhase::body, cs, 1,
        {0x5a9c, static_cast<std::uint16_t>(selector), 0x810b, 0, 0, 1, memory.revision()}};
    const auto plan = plan_millennium_dos_research_status_sprite(game, memory, panel);
    assert(plan.accepted);
    MillenniumDosPostGxDirectoryEonCheckpoint directory;
    directory.generation = 1; directory.game_segment = cs; directory.buffer_segment = 0x6000;
    directory.entry_count = 180; directory.directory_offset = 0x4bd3c; directory.directory_bytes = 2160;
    const auto loaded = MillenniumDosPostGxRecordLoadEon::execute(
        game, gx, plan.index, directory, 0x7000, 0x1000, memory);
    assert(loaded.accepted && memory.apply(loaded.effects).accepted);
    const auto rendered = MillenniumDosPostGxRecordRenderEon::execute(
        game, gx, loaded.checkpoint, 0x8000, 0x1000, 0x9000, 0x0fa1, memory);
    assert(rendered.accepted && rendered.checkpoint.research_status && memory.apply(rendered.effects).accepted);
    if (unaligned || scenario == 4) {
        // Shifted and overlapping-edge copies can read beyond the final
        // planar image byte. Supply an explicit owned fixture byte.
        NativeRuntimeEffectBatch lookahead{"research-planar-lookahead", true, {}};
        lookahead.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, 0x9000,
            static_cast<unsigned>(rendered.checkpoint.plane_stride) * 4U},
            W::byte, NativeRuntimeByteOrder::little_endian, 0});
        assert(memory.apply(lookahead).accepted);
    }
    const auto prepared = prepare_millennium_dos_research_status_display(game, memory, plan, rendered.checkpoint);
    assert(prepared.accepted && memory.apply(prepared.effects).accepted);
    MillenniumDosVideoDriverEonCheckpoint driver;
    driver.driver_kind = MillenniumDosVideoDriverKind::ega640;
    driver.load_segment = driver.vector_segment = 0x5800;
    driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded = driver.eon_owned_vector_installed = true;
    const MillenniumDosParagraphAllocation scratch{1, 7, 0xa000, 0x100};
    const auto bridge = MillenniumDosPostGxEgaBridgeEon::execute(
        game, driver_bytes, driver, prepared.checkpoint, rendered.checkpoint, scratch, memory);
    if (!bridge.outcome) std::cerr << bridge.error << '\n';
    assert(bridge.outcome);
    NativeRuntimeEffectBatch screen{"research-sprite-screen", true, {}};
    const auto destination = aligned_edge ? bridge.outcome->alignment.final_di
        : unaligned ? bridge.outcome->sprite_unaligned->destination_offset
                                       : static_cast<unsigned>(101U * 80U + 44U);
    const auto width = aligned_edge ? (rendered.checkpoint.height + 5U) / 4U
        : unaligned ? bridge.outcome->sprite_unaligned->destination_xchg_count : 22U;
    for (unsigned p = 0; p < 4; ++p) for (unsigned row = 0; row < rendered.checkpoint.width; ++row)
        for (unsigned col = 0; col < width; ++col)
            screen.effects.push_back({screen.effects.size() + 1U,
                {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), destination + row * 80U + col},
                W::byte, NativeRuntimeByteOrder::little_endian, 0x55});
    assert(memory.apply(screen).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x122; vga.ega_mode_graphics_controller_registers[8] = 0xff;
    if (unaligned) {
        assert(bridge.outcome->sprite_unaligned
            && bridge.outcome->sprite_unaligned->first_mask == (partial_first ? 0x0f : 0xff));
        vga.ega_mode_graphics_controller_known_mask = 0x17f;
        vga.ega_mode_graphics_controller_registers[6] = 5;
        vga.ega_mode_graphics_controller_registers[3] = bridge.outcome->register_select.port_value >> 8U;
    }
    if (aligned_edge) assert(!bridge.outcome->sprite_unaligned
        && bridge.outcome->alignment.first_mask_write->value == 0x0f);
    if (scenario == 4) assert(bridge.outcome->alignment.second_mask_write->value == 0xc0);
    auto copy = aligned_edge
        ? copy_millennium_dos_research_status_aligned_edge(driver_bytes, *bridge.outcome, rendered.checkpoint, vga, memory)
        : partial_first
        ? MillenniumDosPostGxEgaCopyEon::execute_sprite_unaligned(driver_bytes, *bridge.outcome, vga, memory)
        : unaligned
        ? copy_millennium_dos_research_status_full_first_mask(driver_bytes, *bridge.outcome, rendered.checkpoint, vga, memory)
        : MillenniumDosPostGxEgaCopyEon::execute(driver_bytes, *bridge.outcome, rendered.checkpoint, vga, memory);
    if (partial_first && copy.outcome) {
        copy.outcome->checkpoint.index = rendered.checkpoint.index;
        copy.outcome->checkpoint.research_status = true;
    }
    if (aligned_edge && copy.outcome) {
        driver.provenance = MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference;
        driver.admitted_byte_count = driver_bytes.size();
        driver.video_mode_request.mode = 0x0e;
        driver.video_mode_request.width = 640;
        driver.video_mode_request.height = 200;
        MillenniumDosVideoFunctionZeroEonCompatibilityService pending(driver_bytes,
            driver.provenance, driver.driver_kind, 1, driver.load_segment);
        MillenniumDosVirtualVgaEonCompatibilityService service(1,
            MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
        assert(service.execute_function_zero(driver_bytes, title, driver, pending.checkpoint()).accepted);
        assert(service.execute_ega_unaligned_bit_mask_write(driver_bytes, 1, 0x0adc, 0xff).accepted);
        auto invalid = copy.outcome->port_writes;
        if (scenario == 4) {
            assert(invalid[4].instruction == 0x09ce);
            invalid[4].value ^= 0x0100;
            assert(!service.execute_ega_post_gx_aligned_copy(driver_bytes, 1, invalid).accepted);
        }
        const auto ports = service.execute_ega_post_gx_aligned_copy(driver_bytes, 1, copy.outcome->port_writes);
        if (!ports.accepted) std::cerr << ports.error << '\n';
        assert(ports.accepted);
    }
    if (!copy.outcome) std::cerr << "Research scenario " << scenario << ": " << copy.error << '\n';
    assert(copy.outcome && copy.outcome->checkpoint.research_status);
    const auto applied_copy = memory.apply(copy.outcome->effects);
    if (!applied_copy.accepted) std::cerr << "Research scenario " << scenario << ": " << applied_copy.error << '\n';
    assert(applied_copy.accepted);
    const auto returned = MillenniumDosPostGxEgaReturnEon::execute(game, driver_bytes, copy.outcome->checkpoint, memory);
    assert(returned.accepted && !returned.checkpoint.value_changed);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.ax = selector;
    sequence.map_navigation = sequence.map_research_panel = true;
    sequence.next_instruction = 0x810b; sequence.next_target = 0x5a9c;
    const auto finished = finish_millennium_dos_research_status_display(
        game, memory, sequence, rendered.checkpoint, returned.checkpoint);
    assert(finished.accepted && finished.checkpoint.next_instruction == 0x8142);
    }
}

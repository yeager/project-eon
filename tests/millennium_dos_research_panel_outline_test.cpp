#include "engine/millennium_dos_research_panel_outline.hpp"
#include "engine/millennium_dos_research_panel_graphics.hpp"
#include "engine/millennium_dos_research_panel_cursor.hpp"
#include "engine/millennium_dos_research_secondary_selection.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include <cassert>

void test_millennium_dos_research_panel_outline(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text, std::span<const std::uint8_t> video,
    std::span<const std::uint8_t> title) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ts = 0x6000, vs = 0x7000;
    constexpr std::uint64_t generation = 1;
    MillenniumDosVideoDriverEonCheckpoint driver;
    driver.provenance = MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference;
    driver.driver_kind = MillenniumDosVideoDriverKind::ega640;
    driver.load_segment = driver.vector_segment = vs;
    driver.admitted_byte_count = video.size();
    driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded = driver.eon_owned_vector_installed = true;
    driver.video_mode_request.mode = 0x0e;
    driver.video_mode_request.width = 640; driver.video_mode_request.height = 200;
    MillenniumDosVideoFunctionZeroEonCompatibilityService pending(video, driver.provenance,
        driver.driver_kind, generation, vs);
    MillenniumDosVirtualVgaEonCompatibilityService vga(generation,
        MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
    assert(vga.execute_function_zero(video, title, driver, pending.checkpoint()).accepted);
    assert(vga.execute_ega_unaligned_bit_mask_write(video, generation, 0x0adc, 0xff).accepted);
    assert(vga.execute_ega_panel_rectangle(video, generation).accepted);

    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-outline-media", true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at, width, NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, W::byte, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, W::word, value);
    };
    for (unsigned i = 0; i < game.size(); ++i) byte(cs, 0x100U + i, game[i]);
    for (unsigned i = 0; i < text.size(); ++i) byte(ts, i, text[i]);
    for (unsigned i = 0; i < video.size(); ++i) byte(vs, i, video[i]);
    assert(memory.apply(setup).accepted);
    setup = {"test-research-outline-state", true, {}};
    word(0, 0x24c, 0); word(0, 0x24e, ts); word(0, 0x244, 0); word(0, 0x246, vs);
    word(cs, 0x107, 0xa000); byte(cs, 0xda05, 4); byte(cs, 0x7d8, 0); byte(cs, 0x7d9, 1);
    word(vs, 0x82, 0); word(vs, 0x84, 0); word(vs, 0x86, 199); word(vs, 0x88, 319);
    byte(vs, 0x8a, 16); byte(vs, 0x8d, 0); byte(vs, 0x8e, 0);
    for (std::uint16_t plane = 0; plane < 4; ++plane)
        for (const unsigned offset : {47U * 80U + 40U, 48U * 80U + 39U,
                48U * 80U + 40U, 140U * 80U + 79U, 141U * 80U + 40U})
            put({NativeRuntimeAddressSpace::ega_planar, plane, offset}, W::byte, 0xff);
    assert(memory.apply(setup).accepted);
    MillenniumDosResearchPanelCheckpoint panel{MillenniumDosResearchPanelPhase::body, cs, generation,
        {0x4c89, 7, 0x7fd9, 0, 0, generation, memory.revision()}};
    const auto result = draw_millennium_dos_research_panel_outline(
        game, memory, vga.checkpoint(), panel, text, ts, video, vs);
    assert(result.accepted && result.next_instruction == 0x7fd9 && result.ports.size() == 386);
    // Cursor hide leaves plane 3 selected. $4d8/$498 sets all four
    // planes before the outline, even on a return to the same panel.
    auto cursor_vga = vga;
    assert(cursor_vga.execute_ega_status_cursor_ports(game, generation).accepted);
    assert(cursor_vga.checkpoint().ega_sequencer_registers[2] == 8);
    const auto after_cursor = draw_millennium_dos_research_panel_outline(
        game, memory, cursor_vga.checkpoint(), panel, text, ts, video, vs);
    assert(after_cursor.accepted);
    assert(cursor_vga.execute_ega_research_panel_outline_ports(video, after_cursor.ports, generation).accepted);
    assert(cursor_vga.checkpoint().ega_sequencer_registers[2] == 15);
    auto reset_memory = memory;
    assert(reset_memory.apply(after_cursor.effects).accepted);
    assert(reset_memory.read_dos_owned_byte(cs, 0xda02) == 15
        && reset_memory.read_dos_owned_byte(cs, 0x011e) == 15);
    auto invalid = panel; invalid.request.argument = 8;
    assert(!draw_millennium_dos_research_panel_outline(
        game, memory, vga.checkpoint(), invalid, text, ts, video, vs).accepted);
    auto display = memory;
    assert(display.apply(result.effects).accepted);
    for (std::uint16_t plane = 0; plane < 4; ++plane) {
        const auto pixel = [&](unsigned offset) {
            return display.read_byte({NativeRuntimeAddressSpace::ega_planar, plane, offset});
        };
        assert(pixel(47U * 80U + 40U) == 0xff && pixel(48U * 80U + 39U) == 0xff
            && pixel(48U * 80U + 40U) == 0 && pixel(140U * 80U + 79U) == 0
            && pixel(141U * 80U + 40U) == 0xff);
    }

    // A completed kind-one selection jumps directly to $7fcd. The cursor
    // service returns at $7fd9/$4c89 without replaying the initial panel GX.
    setup = {"test-completed-research-panel-return", true, {}};
    word(cs, 0xda20, 0x12cc); byte(cs, 0xda13, 0);
    word(cs, 0x9726, 1); word(cs, 0x972a, 0x9a22);
    word(cs, 0x972c, 0x9a22); word(cs, 0x972e, 1); byte(cs, 0x9a22, 1);
    constexpr unsigned record = 0x281cU + 0x1cU;
    byte(cs, record, 1); byte(cs, record + 6U, 0); byte(cs, record + 7U, 100);
    word(cs, record + 0x1aU, 12);
    assert(memory.apply(setup).accepted);
    const auto selection = select_millennium_dos_secondary_event(game, memory, generation, cs, 0x4bf7, 0x9f1d);
    assert(selection.accepted && selection.next_instruction == 0x7fcd && selection.project == 0x1d);
    assert(memory.apply(selection.effects).accepted);
    MillenniumDosPostGxSequenceCheckpoint returning;
    returning.generation = generation; returning.game_segment = cs; returning.eon_owned = true;
    returning.map_navigation = returning.map_research_panel = true;
    returning.next_instruction = 0x7fd0; returning.next_target = 0xbd7;
    const auto hidden = finish_millennium_dos_research_panel_cursor_hide(
        game, returning, memory, vga, MillenniumDosMouseState{50, 81, 0});
    assert(hidden.accepted && hidden.memory && hidden.vga
        && hidden.checkpoint.next_instruction == 0x7fd9 && hidden.checkpoint.next_target == 0x4c89
        && hidden.checkpoint.ax == 7);
    const auto request = millennium_dos_research_panel_gx_request(hidden.checkpoint, *hidden.memory);
    assert(draw_millennium_dos_research_panel_outline(game, *hidden.memory, hidden.vga->checkpoint(),
        request, text, ts, video, vs).accepted);
}

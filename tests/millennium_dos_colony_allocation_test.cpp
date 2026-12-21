#include "engine/millennium_dos_colony_allocation.hpp"
#include "engine/millennium_dos_colony_record.hpp"
#include "engine/millennium_dos_colony_record_return.hpp"
#include "engine/millennium_dos_colony_arrival.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_dos_bulletin_record_plan.hpp"
#include "engine/millennium_dos_colony_bulletin_source.hpp"
#include "engine/millennium_dos_f5_bulletin_initialization.hpp"
#include "engine/millennium_dos_bulletin_record_draw.hpp"
#include "game_text_localization.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto bank = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    const auto driver = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
    assert(game && bank && driver);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeEffectBatch setup{"colony-allocation-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    MillenniumDosPostGxSequenceCheckpoint prior;
    // Controlled owned command and colony data, using the original code
    // and pointer table. The count and record services run in order.
    NativeRuntimeMemory record_memory;
    setup = {"colony-record-source", true, {}};
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value)); put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned at = 0xb509; at < 0xb5c6; ++at) put(at, (*game)[at - 0x100U]);
    for (const auto& [start, size] : {std::pair{0xb371U, 0x40U}, {0xb4b3U, 0x56U}, {0x9549U, 0x31U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, (*game)[start - 0x100U + i]);
    word(0x0112, 4); word(0x0114, 0x6000);
    word(0x27c6, static_cast<std::uint16_t>((*game)[0x26c6] | ((*game)[0x26c7] << 8U)));
    for (unsigned i = 0; i < 76; ++i) put(0x5f9aU + i, (*game)[0x5e9aU + i]);
    put(0x5e47, 3); word(0x5e48, 0x1234);
    put(0x2b01, 0); put(0x2aad, 0);
    put(0xda26, 1); word(0xda3b, 0); word(0xda27, 1); put(0x93bb, 0x80);
    for (unsigned i = 0; i < 0x7f; ++i) put(0x1384U + i, 0);
    for (unsigned i = 0; i < 15; ++i) put(0x97c2U + 3U * 16U + i, static_cast<std::uint8_t>(i + 1U));
    const auto object_byte = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x6000, 4U + at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    object_byte(0, 6); object_byte(0x0d, 7); object_byte(0x0e, 0x11);
    object_byte(0x1a, 14); object_byte(0x1b, 0);
    object_byte(0x18, 0x56); object_byte(0x1c, 0x72); object_byte(0x1d, 0x4b); object_byte(0x4b, 0x80);
    assert(record_memory.apply(setup).accepted);
    prior = {}; prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0xb371; prior.si = 4; prior.research_timer_phase = 7;
    prior.status_update_dispatch = prior.status_update_selector_one = true;
    const auto arrival = prepare_millennium_dos_colony_arrival(*game, record_memory, prior);
    assert(arrival.accepted && arrival.checkpoint.next_instruction == 0xb529);
    auto invalid_arrival = prior; invalid_arrival.si = 5;
    assert(!prepare_millennium_dos_colony_arrival(*game, record_memory, invalid_arrival).accepted);
    assert(record_memory.apply(arrival.effects).accepted);
    assert(record_memory.read_dos_owned_byte(0x6000, 4) == 0);
    assert(record_memory.read_dos_owned_byte(cs, 0x93bb) == 0);
    assert(record_memory.read_dos_owned_byte(cs, 0xda27) == 0);
    assert(record_memory.read_dos_owned_byte(cs, 0x2afa + 7U) == 0x65);
    assert(record_memory.read_dos_owned_byte(cs, 0x2aad) == 0);
    assert(!advance_millennium_dos_colony_allocation_count(*game, record_memory, arrival.checkpoint, 0x2afa).accepted);
    const auto count = advance_millennium_dos_colony_allocation_count(*game, record_memory, arrival.checkpoint, 0x5e3e);
    assert(count.accepted && record_memory.apply(count.effects).accepted);
    assert(record_memory.read_dos_owned_byte(cs, 0xda26) == 2);
    assert(record_memory.read_dos_owned_byte(cs, 0xda3b) == 1);
    assert(record_memory.read_dos_owned_byte(cs, 0xda3c) == 0);
    const auto record = initialize_millennium_dos_colony_record(*game, record_memory, count.checkpoint, 0x5e3e);
    assert(record.accepted && record.checkpoint.next_instruction == 0xb5c6
        && record.checkpoint.next_target == 0xbcf4 && record.checkpoint.ax == 3);
    auto updated = record_memory;
    assert(updated.apply(record.effects).accepted);
    assert(updated.read_dos_owned_byte(cs, 0x5e46) == 2);
    assert(updated.read_dos_owned_byte(cs, 0x1384) == 3);
    assert(updated.read_dos_owned_byte(cs, 0x1386) == 0x11);
    assert(updated.read_dos_owned_byte(cs, 0x138d) == 0x56);
    assert(updated.read_dos_owned_byte(cs, 0x138e) == 0x80);
    assert(updated.read_dos_owned_byte(cs, 0x139a) == 0x34);
    assert(updated.read_dos_owned_byte(cs, 0x139b) == 0x12);
    assert(updated.read_dos_owned_byte(cs, 0x1402) == 1);
    for (unsigned i = 0; i < 15; ++i) {
        assert(updated.read_dos_owned_byte(cs, 0x13e2U + 2U * i) == i + 1U);
        assert(updated.read_dos_owned_byte(cs, 0x13e3U + 2U * i) == 0);
    }
    assert(!initialize_millennium_dos_colony_record(*game, record_memory, count.checkpoint, 0x2ac2).accepted);
    auto detached_record = count.checkpoint; detached_record.next_instruction = 0xb53a;
    assert(!initialize_millennium_dos_colony_record(*game, record_memory, detached_record, 0x5e3e).accepted);

    setup = {"colony-sound-source", true, {}};
    for (const auto& [start, size] : {std::pair{0xb386U, 0x0aU}, {0xb5c6U, 0x1aU},
             {0xbcadU, 0x18U}, {0xbcc5U, 0x2fU}, {0xbcf4U, 0x38U},
             {0xbdaaU, 0x17U}, {0xbd2cU, 0x19U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, (*game)[start - 0x100U + i]);
    word(0x0116, 0x7000); put(0xda41, 0); put(0xdad7, 6); put(0xdb25, 4);
    for (unsigned i = 0; i < 0x2a; ++i) put(0xda6fU + i, static_cast<std::uint8_t>(i));
    for (unsigned i = 0; i < 2; ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x7000, 0x22U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, (*bank)[0x22U + i]});
    for (unsigned i = 0; i < 4; ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x6000, 0x14U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0xaa});
    assert(updated.apply(setup).accepted);
    const auto sound_return = return_millennium_dos_colony_record_sound(*game, *bank, updated, record.checkpoint);
    assert(sound_return.accepted && sound_return.checkpoint.next_instruction == 0xb38c
        && !sound_return.checkpoint.next_target);
    auto returned = updated;
    assert(returned.apply(sound_return.effects).accepted);
    assert(returned.read_dos_owned_byte(cs, 0xda41) == 1);
    assert(returned.read_dos_owned_byte(cs, 0xdad7) == 7);
    assert(returned.read_dos_owned_byte(cs, 0xda46) == 2);
    assert(returned.read_dos_owned_byte(cs, 0xda48) == (*bank)[0x22]);
    assert(returned.read_dos_owned_byte(cs, 0xda49) == (*bank)[0x23]);
    assert(returned.read_dos_owned_byte(cs, 0xda4a) == 0x53);
    assert(returned.read_dos_owned_byte(cs, 0xda75) == 0);
    assert(returned.read_dos_owned_byte(cs, 0xdb25) == 3);
    for (unsigned i = 0; i < 4; ++i) assert(returned.read_dos_owned_byte(0x6000, 0x14U + i) == 0);
    auto wrong_sound = record.checkpoint; ++wrong_sound.ax;
    assert(!return_millennium_dos_colony_record_sound(*game, *bank, updated, wrong_sound).accepted);
    auto wrong_bank = *bank; wrong_bank[0] ^= 1U;
    assert(!return_millennium_dos_colony_record_sound(*game, wrong_bank, updated, record.checkpoint).accepted);

    // Continue from the actual queue effects above. No queue entry is
    // synthesized for the bulletin reader.
    setup = {"colony-f5-source", true, {}};
    for (unsigned i = 0; i < 0x73; ++i) put(0xbe3cU + i, (*game)[0xbd3cU + i]);
    for (const auto& [start, count] : {std::pair{0xbe28U, 0x10U}, {0xbeafU, 0x7bU}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, (*game)[start - 0x100U + i]);
    put(0xda42, 0);
    for (unsigned i = 0; i < bank->size(); ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x7000, i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, (*bank)[i]});
    assert(returned.apply(setup).accepted);
    auto panel = sound_return.checkpoint;
    panel.map_navigation = panel.map_function_five = true;
    panel.next_instruction = 0xbe2b; panel.next_target = 0xbeaf;
    const auto opening = begin_millennium_dos_f5_bulletin_initialization(*game, panel, returned);
    assert(opening.accepted && returned.apply(opening.effects).accepted);
    const auto opened = resume_millennium_dos_f5_bulletin_initialization(
        *game, opening.checkpoint, returned, opening.saved_selector, 0xd0c9, 0xbec7);
    assert(opened.accepted && opened.checkpoint.next_instruction == 0xbeca);
    panel = opened.checkpoint;
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", *bank);
    const auto source = plan_millennium_dos_colony_bulletin_source(*game, *bank, returned, panel, 0);
    const auto row = plan_millennium_dos_bulletin_record(*game, panel, returned, admitted, 0);
    assert(source.accepted && source.name_offset == 0x429 && source.suffix_offset == 0x1c4f);
    assert(row.accepted && !row.empty && row.name && row.suffix);
    assert(row.name->id == "millennium.dos.celestial.11-moon"
        && row.suffix->id == "millennium.dos.f5.colony-established");
    // Install the controlled EGA fixture, retaining the actual queue and
    // record generated by the preceding colony transition.
    setup = {"colony-f5-ega-driver", true, {}};
    for (const auto& [start, count] : {std::pair{0x06c3U, 0x18U}, {0x073cU, 0x42U},
             {0x04efU, 0x4bU}, {0x0131U, 13U}, {0x05f7U, 27U}, {0x0666U, 28U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, (*game)[start - 0x100U + i]);
    put(0x011e, 0); put(0x05c8, 0); put(0xda05, 4);
    const auto at = [&](NativeRuntimeAddressSpace space, unsigned seg, unsigned offset, unsigned value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {space, static_cast<std::uint16_t>(seg), offset}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(value)});
    };
    for (unsigned i = 0; i < driver->size(); ++i) at(NativeRuntimeAddressSpace::dos_segmented, 0x8000, i, (*driver)[i]);
    at(NativeRuntimeAddressSpace::dos_segmented, 0, 0x024c, 0);
    at(NativeRuntimeAddressSpace::dos_segmented, 0, 0x024d, 0);
    at(NativeRuntimeAddressSpace::dos_segmented, 0, 0x024e, 0);
    at(NativeRuntimeAddressSpace::dos_segmented, 0, 0x024f, 0x80);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 16000; ++i) at(NativeRuntimeAddressSpace::ega_planar, plane, i, 0);
    assert(returned.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x0e;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x122;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto cells = capture_millennium_dos_bulletin_record_text(*game, panel, returned, admitted, 0x8000, 0);
    assert(cells && (*cells)[0].text.id == row.name->id && (*cells)[1].text.id == row.suffix->id);
    auto draw = begin_millennium_dos_bulletin_record_draw(*game, *driver, panel, returned, vga, 0x8000, admitted, 0);
    assert(draw.step.accepted && returned.apply(draw.step.effects).accepted);
    unsigned glyph_steps = 0;
    while (draw.phase != MillenniumDosBulletinRecordPhase::complete && glyph_steps < 80) {
        draw = advance_millennium_dos_bulletin_record_draw(*game, *driver, draw.step.checkpoint,
            returned, vga, 0x8000, admitted, 0, draw.phase);
        assert(draw.step.accepted);
        if (!draw.step.effects.effects.empty()) assert(returned.apply(draw.step.effects).accepted);
        ++glyph_steps;
    }
    assert(draw.phase == MillenniumDosBulletinRecordPhase::complete && draw.step.checkpoint.next_instruction == 0xbea0);
    assert(glyph_steps == row.name->source_size + row.suffix->source_size + 2);
    unsigned lit_pixels = 0;
    for (unsigned y = 48; y < 56; ++y) for (unsigned x = 32; x < 32 + 16 * (row.name->source_size + row.suffix->source_size); ++x) {
        const auto plane = returned.read_byte({NativeRuntimeAddressSpace::ega_planar, 1, y * 80 + x / 8});
        assert(plane);
        lit_pixels += (*plane >> (7 - x % 8)) & 1;
    }
    assert(lit_pixels > 0);
    panel.map_function_five = false;
    assert(!plan_millennium_dos_bulletin_record(*game, panel, returned, admitted, 0).accepted);
}

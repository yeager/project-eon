#include "engine/millennium_dos_planet_indexed_text.hpp"

#include <cassert>

void test_millennium_dos_planet_indexed_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000, eg6 = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-planet-indexed-source", true, {}};
    const auto put = [&](NativeRuntimeAddressSpace space, std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, {space, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put(NativeRuntimeAddressSpace::dos_segmented, seg, at, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        dos(seg, at, static_cast<std::uint8_t>(value));
        dos(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x843cU, 0xc7U}, {0x068aU, 0x1cU}, {0x05f1U, 0x20U},
             {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i) dos(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) dos(data, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) dos(eg6, i, driver[i]);
    assert(memory.apply(setup).accepted);
    setup = {"test-planet-indexed-state", true, {}};
    word(cs, 0x0116, data); dos(cs, 0xda05, 4); word(cs, 0xda20, 0x12cc);
    dos(cs, 0x12e5, 0); dos(cs, 0x12d4, 1); dos(cs, 0x12d5, 0);
    dos(cs, 0x12cc, 0); dos(cs, 0x12cd, 0); word(cs, 0x12ce, 11); dos(cs, 0x12d2, 0);
    dos(cs, 0x75a8, 1); word(cs, 0x75a6, 0x306f);
    dos(cs, 0x7c12, 0x16); dos(cs, 0x7c15, 0x10); dos(cs, 0x7c17, 0);
    word(0, 0x024c, 0); word(0, 0x024e, eg6);
    word(eg6, 0x0020, 0x3498); word(eg6, 0x0022, 0); word(eg6, 0x0688, 0x0628);
    word(eg6, 0x068a, 0x0608);
    for (unsigned p = 0; p < 4; ++p) for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < 8; ++x)
        put(NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), 0x3498U + y * 80U + x, 0xff);
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_planet_panel = true;
    prior.next_instruction = 0x84ab; prior.next_target = 0x068a; prior.ax = 0xeb;
    for (unsigned i = 0; i < 6; ++i) {
        const auto step = advance_millennium_dos_planet_indexed_text(game, bank, driver, memory, vga, eg6, prior);
        assert(step.step.sequence.accepted && step.source_offset == 0x0f3f && step.source_size == 4);
        if (i == 1) assert(step.background_pixels.size() == 64U * 8U && !step.step.ports.empty());
        assert(memory.apply(step.step.sequence.effects).accepted);
        prior = step.step.sequence.checkpoint;
    }
    assert(prior.next_instruction == 0x84ae && !prior.next_target);
    assert(memory.read_dos_owned_byte(cs, 0x05ca) == 0x44);
    prior.next_instruction = 0x84ab; prior.next_target = 0x068a; prior.ax = 0xe0;
    assert(!advance_millennium_dos_planet_indexed_text(game, bank, driver, memory, vga, eg6, prior).step.sequence.accepted);

    // The Earth/Moon record can select the two-line $f1 stream before
    // $84c1 draws the separate life label. The latter is a plain $70
    // string even though the earlier material selection remains $f1.
    setup = {"test-planet-indexed-after-failsafe", true, {}};
    word(cs, 0x12ce, 17);
    word(eg6, 0x20, 0x3718);
    for (unsigned p = 0; p < 4; ++p) for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < 12; ++x)
        put(NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), 0x3718U + y * 80U + x, 0xff);
    assert(memory.apply(setup).accepted);
    prior.next_instruction = 0x84c1; prior.next_target = 0x068a;
    prior.ax = prior.planet_life_index = 0x70;
    prior.planet_indexed_drawn = {18, 0};
    prior.planet_indexed_background[0].assign(1152, 0);
    prior.planet_indexed_second_background.assign(1152, 0);
    const auto life_entry = advance_millennium_dos_planet_indexed_text(game, bank, driver, memory, vga, eg6, prior);
    assert(life_entry.step.sequence.accepted && life_entry.source_offset == 0x817
        && life_entry.source_size == 6 && life_entry.step.sequence.checkpoint.helper_offset == 0x817);
    assert(memory.apply(life_entry.step.sequence.effects).accepted);
    prior = life_entry.step.sequence.checkpoint;
    for (unsigned i = 0; i < 7; ++i) {
        const auto step = advance_millennium_dos_planet_indexed_text(game, bank, driver, memory, vga, eg6, prior);
        assert(step.step.sequence.accepted);
        assert(memory.apply(step.step.sequence.effects).accepted);
        prior = step.step.sequence.checkpoint;
    }
    assert(prior.next_instruction == 0x84c4 && !prior.next_target && prior.planet_indexed_drawn[1] == 6);

    // Every admitted life label keeps its own source range and excludes
    // the trailing layout space from the localized presentation.
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    for (unsigned index = 0x70; index <= 0x76; ++index) {
        const auto life = millennium_dos_planet_life_text[index - 0x70];
        const auto pointer = static_cast<unsigned>(bank[index * 2U])
            | (static_cast<unsigned>(bank[index * 2U + 1U]) << 8U);
        assert(pointer == life.offset && bank[pointer + life.size - 1U] == ' '
            && bank[pointer + life.size] == 0);
        auto view_state = prior;
        view_state.planet_text_phase = 5; view_state.planet_label = 5;
        view_state.planet_life_index = static_cast<std::uint8_t>(index);
        view_state.planet_indexed_drawn[1] = static_cast<std::uint8_t>(life.size);
        view_state.planet_indexed_background[1].assign(life.size * 16U * 8U, 3);
        const auto view = millennium_dos_planet_text_presentation(view_state, admitted);
        assert(view && !view->selected_text.empty());
        const auto& label = view->selected_text.back();
        assert(label.text.id == life.key && label.text.source_offset == life.offset
            && label.complete && label.width == label.text.source_size * 16U
            && label.background_pixels.size() == label.width * 8U);
    }
}

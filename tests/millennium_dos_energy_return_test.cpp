#include "engine/millennium_dos_energy_return_eon.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

#include <cassert>

void test_millennium_dos_energy_return(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-return-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x842bU, 0x11U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x07d8, 0); put(0x07f9, 0); put(0x07d9, 1); put(0x75a9, 6);
    put(0x0107, 0); put(0x0108, 0xa0);
    put(0x2f36, 0); put(0x2f23, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_energy_panel = true;
    prior.next_instruction = 0x8431;
    assert(!advance_millennium_dos_energy_return(game, prior, memory).accepted);
    const auto held = advance_millennium_dos_energy_return(game, prior, memory, MillenniumDosMouseState{0, 0, 1});
    assert(held.accepted && held.checkpoint.next_instruction == 0x8431 && held.effects.effects.empty());
    const auto released = advance_millennium_dos_energy_return(game, prior, memory, MillenniumDosMouseState{0, 0, 0});
    assert(released.accepted && released.checkpoint.next_instruction == 0x8439
        && released.checkpoint.next_target == 0x0bdf && memory.apply(released.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x75a9) == 0);
    setup = {"test-energy-return-keyboard", true, {}};
    put(0x07f9, 1);
    assert(memory.apply(setup).accepted);
    const auto key_held = advance_millennium_dos_energy_return(game, prior, memory);
    assert(key_held.accepted && key_held.effects.effects.empty());
    setup = {"test-energy-return-key-release", true, {}};
    put(0x2f23, 0);
    assert(memory.apply(setup).accepted);
    assert(advance_millennium_dos_energy_return(game, prior, memory).checkpoint.next_target == 0x0bdf);
    setup = {"test-energy-return-corrupt", true, {}};
    put(0x8431, 0);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_energy_return(game, prior, memory).accepted);
}

void test_millennium_dos_energy_cursor_return(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-cursor-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xd3ccU, 3U}, {0x0ea4U, 0x16U},
        {0x0ae3U, 0x1aU}, {0x0ef7U, 9U}, {0x0bdfU, 0x72U},
        {0x09faU, 0x12U}, {0x0a0cU, 0xd7U}, {0x04efU, 0x2aU},
        {0x0caaU, 10U}, {0x0d68U, 0xc1U}, {0x8439U, 3U},
        {0x834eU, 0x1bU}, {0x76d7U, 0x1cU}, {0x8506U, 0x11U}, {0x843cU, 6U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda05, 4); put(0x07d9, 1); put(0x0107, 0); put(0x0108, 0xa0);
    put(0x07d8, 1); put(0x07d6, 0xea); put(0x07d7, 8);
    put(0x75a9, 0); put(0x75aa, 0x4e); put(0x75ab, 0x83);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_energy_panel = true;
    prior.energy_phase = 9; prior.energy_number_stage = 8;
    prior.next_instruction = 0x8439; prior.next_target = 0x0bdf;
    prior.status_video_segment = 0xa000;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_graphics_controller_known_mask = 0x13f;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto shown = draw_millennium_dos_status_cursor(game, prior, memory, vga);
    assert(shown.accepted && shown.effects.effects.empty());
    assert(shown.checkpoint.next_instruction == 0x76e9 && shown.checkpoint.next_target == 0x0b76);
    assert(shown.checkpoint.map_navigation && !shown.checkpoint.map_energy_panel
        && !shown.checkpoint.energy_phase && !shown.checkpoint.energy_number_stage);
    auto planet = prior;
    planet.map_energy_panel = false; planet.map_planet_panel = true;
    planet.planet_decimal_field = 2; planet.next_instruction = 0x8514;
    setup = {"test-planet-cursor-caller", true, {}};
    put(0x75aa, 0x3c); put(0x75ab, 0x84);
    assert(memory.apply(setup).accepted);
    const auto planet_shown = draw_millennium_dos_status_cursor(game, planet, memory, vga);
    assert(planet_shown.accepted && planet_shown.checkpoint.next_instruction == 0x76e9
        && planet_shown.checkpoint.next_target == 0x0b76 && planet_shown.checkpoint.map_planet_panel);
    setup = {"test-planet-map-resume", true, {}};
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 15U}, {0x7610U, 10U},
             {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda1e, 0); put(0x75af, 0x10); put(0x75b0, 0x76);
    assert(memory.apply(setup).accepted);
    auto resume = planet_shown.checkpoint;
    resume.next_instruction = 0x76ef; resume.next_target = 0;
    const auto resumed = return_millennium_dos_status_action(game, resume, memory);
    assert(resumed.accepted && resumed.checkpoint.next_instruction == 0xd3d8
        && !resumed.checkpoint.map_navigation && !resumed.checkpoint.map_planet_panel);
    setup = {"test-restore-energy-cursor-caller", true, {}};
    put(0x75aa, 0x4e); put(0x75ab, 0x83);
    assert(memory.apply(setup).accepted);
    // Real action hides the cursor. Supply owned background and cursor image
    // bytes, then verify the same tail-return with actual drawing effects.
    setup = {"test-energy-cursor-hidden", true, {}};
    put(0x07d8, 0); put(0x07f9, 0);
    for (const auto& [at, value] : {std::pair{0x07e2U, 0U}, {0x07e4U, 0x027fU},
             {0x07e6U, 0U}, {0x07e8U, 0x00c7U}}) {
        put(at, static_cast<std::uint8_t>(value));
        put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    }
    for (unsigned i = 0; i < 128; ++i) put(0x08eaU + i, 0);
    for (unsigned i = 0; i < 64; ++i) put(0x09a2U + i, i == 0 ? 1 : 0);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 16; ++row)
            for (unsigned col = 0; col < 3; ++col)
                setup.effects.push_back({setup.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                        6437U + row * 80U + col}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::little_endian, 0x55});
    assert(memory.apply(setup).accepted);
    const auto drawn = draw_millennium_dos_status_cursor(
        game, prior, memory, vga, MillenniumDosMouseState{300, 80, 0});
    if (!drawn.accepted) throw std::runtime_error(drawn.error);
    assert(drawn.accepted && drawn.checkpoint.next_instruction == 0x76e9
        && drawn.checkpoint.next_target == 0x0b76 && memory.apply(drawn.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x07d8) == 1);
    assert(memory.read_dos_owned_byte(cs, 0x07fa) == 0x55);
    setup = {"test-energy-cursor-invalid-caller", true, {}};
    put(0x75aa, 0);
    assert(memory.apply(setup).accepted);
    assert(!draw_millennium_dos_status_cursor(game, prior, memory, vga).accepted);
}

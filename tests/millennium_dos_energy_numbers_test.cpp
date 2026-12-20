#include "engine/millennium_dos_energy_numbers.hpp"
#include "engine/millennium_dos_energy_number_draw.hpp"

#include <cassert>

void test_millennium_dos_energy_numbers(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x6000, state = 0x9000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-numbers-source", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x8382U, 0x63U}, {0x06dcU, 0x61U},
             {0x05e9U, 0x28U}, {0x068aU, 0x1cU}, {0x07bdU, 0x16U}, {0x7c12U, 6U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(data, i, bank[i]);
    put(cs, 0x0116, 0); put(cs, 0x0117, 0x60); put(cs, 0xda05, 4);
    put(cs, 0xda20, 0); put(cs, 0xda21, 0x90);
    for (unsigned i = 0; i < 10; ++i) put(cs, state + 0x7eU + i, static_cast<std::uint8_t>(i));
    for (unsigned i = 0; i < 4; ++i) put(cs, state + 0x12U + i, 0);
    put(cs, state + 0x19U, 0); put(cs, 0x06db, 2);
    assert(memory.apply(setup).accepted);
    const auto plan = plan_millennium_dos_energy_numbers(game, memory, cs, 0x8382, 0);
    assert(plan.accepted && plan.text_index == 0x5c && plan.text_position == 0x0700 && plan.final_format == 0);
    assert(plan.rows[0].initial_format == 2 && plan.rows[0].glyph_count == 1 && plan.rows[0].glyphs[0] == '0');
    assert(plan.rows[1].initial_format == 0 && plan.rows[1].glyph_count == 3
        && plan.rows[1].glyphs[0] == ' ' && plan.rows[1].glyphs[1] == ' ' && plan.rows[1].glyphs[2] == '1');
    assert(plan.rows[9].source_offset == state + 0x87 && plan.rows[9].position == 0x1707);
    const auto suppressed = format_millennium_dos_energy_decimal(0, 2, false);
    assert(suppressed.count == 1 && suppressed.glyphs[0] == '0');
    const auto padded = format_millennium_dos_energy_decimal(10, 0, true);
    assert(padded.count == 5 && padded.glyphs[0] == ' ' && padded.glyphs[1] == ' '
        && padded.glyphs[2] == ' ' && padded.glyphs[3] == '1' && padded.glyphs[4] == '0');
    const auto zero_filled = format_millennium_dos_energy_decimal(42, 0, false);
    assert(zero_filled.count == 3 && zero_filled.glyphs[0] == ' '
        && zero_filled.glyphs[1] == '4' && zero_filled.glyphs[2] == '2');
    const auto text = plan_millennium_dos_energy_indexed_text(game, bank, memory, cs, data, plan.text_index);
    assert(text.accepted && !text.events.empty());
    const auto nested = plan_millennium_dos_energy_indexed_text(game, bank, memory, cs, data, 0x52);
    assert(nested.accepted && !nested.events.empty());
    assert(!plan_millennium_dos_energy_numbers(game, memory, cs, 0x8381, 0).accepted);
    setup = {"test-energy-numbers-detached", true, {}};
    put(cs, state + 0x87U, 0); // Last byte is still owned after a change.
    put(cs, 0x06db, 3);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_energy_numbers(game, memory, cs, 0x8382, 0).accepted);
}

void test_millennium_dos_energy_number_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, eg6 = 0x6000, data = 0x8000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-number-draw-source", true, {}};
    const auto put = [&](NativeRuntimeAddressSpace space, std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, {space, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = NativeRuntimeAddressSpace::dos_segmented;
    for (const auto& [start, count] : {std::pair{0x073cU, 0x42U}, {0x04efU, 0x2aU}, {0x077eU, 0x3fU}, {0x068aU, 0x1cU}})
        for (unsigned i = 0; i < count; ++i) put(dos, cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(dos, eg6, i, driver[i]);
    put(dos, cs, 0xda05, 4); put(dos, cs, 0x05c8, 0);
    put(dos, 0, 0x024c, 0); put(dos, 0, 0x024d, 0);
    put(dos, 0, 0x024e, 0); put(dos, 0, 0x024f, 0x60);
    assert(memory.apply(setup).accepted);
    setup = {"test-energy-number-draw-colour", true, {}};
    put(dos, eg6, 0x0688, 0x78); put(dos, eg6, 0x0689, 0x06);
    put(dos, eg6, 0x068a, 0x08); put(dos, eg6, 0x068b, 0x06);
    put(dos, eg6, 0x0022, 0); put(dos, eg6, 0x0023, 0);
    assert(memory.apply(setup).accepted);
    const auto position = position_millennium_dos_energy_number(game, driver, memory, cs, eg6, 0x0e07);
    assert(position.accepted && memory.apply(position.effects).accepted);
    assert(memory.read_dos_owned_byte(eg6, 0x0020) == 0x0e);
    assert(memory.read_dos_owned_byte(eg6, 0x0021) == 0x23);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto draw = draw_millennium_dos_energy_number(game, driver, memory, vga, cs, eg6, '4');
    assert(draw.accepted && !draw.ports.empty() && memory.apply(draw.effects).accepted);
    assert(memory.read_dos_owned_byte(eg6, 0x0020) == 0x10);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 0x230e}));
    assert(!draw_millennium_dos_energy_number(game, driver, memory, vga, cs, eg6, 'X').accepted);
    setup = {"test-energy-batteries-source", true, {}};
    put(dos, cs, 0x05c8, 1); put(dos, cs, 0x0116, 0); put(dos, cs, 0x0117, 0x80);
    for (unsigned i = 0; i < 2; ++i) put(dos, data, 0xb8U + i, bank[0xb8U + i]);
    for (unsigned i = 0; i < 13; ++i) put(dos, data, 0x6c3U + i, bank[0x6c3U + i]);
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned y = 0; y < 8; ++y)
        for (unsigned x = 0; x < 18; ++x)
            put(NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                (56U + y) * 80U + x, 0xff);
    assert(memory.apply(setup).accepted);
    const auto text_position = position_millennium_dos_energy_number(game, driver, memory, cs, eg6, 0x0700);
    assert(text_position.accepted && memory.apply(text_position.effects).accepted);
    const auto battery = draw_millennium_dos_energy_batteries_text(game, bank, driver, memory, vga,
        cs, data, eg6, 0x06c3, 0);
    assert(battery.accepted && battery.background_pixels.size() == 144U * 8U && !battery.ports.empty());
    assert(memory.apply(battery.effects).accepted);
    assert(memory.read_dos_owned_byte(eg6, 0x0020) == 0x82);
    assert(!draw_millennium_dos_energy_batteries_text(game, bank, driver, memory, vga,
        cs, data, eg6, 0x06cc, 5).accepted);
    setup = {"test-energy-unit-source", true, {}};
    for (unsigned i = 0; i < 2; ++i) put(dos, data, 0x7eU + i, bank[0x7eU + i]);
    for (unsigned i = 0; i < 3; ++i) put(dos, data, 0x5beU + i, bank[0x5beU + i]);
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned y = 0; y < 8; ++y)
        for (unsigned x = 0; x < 4; ++x) {
            put(NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                (72U + y) * 80U + 24U + x, 0xff);
            put(NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                (88U + y) * 80U + 24U + x, 0xff);
        }
    for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < 2; ++x)
        put(NativeRuntimeAddressSpace::ega_planar, 0, (72U + y) * 80U + 14U + x, 0xff);
    assert(memory.apply(setup).accepted);
    const auto number_position = position_millennium_dos_energy_number(game, driver, memory, cs, eg6, 0x0907);
    assert(number_position.accepted && memory.apply(number_position.effects).accepted);
    const auto transparent_digit = draw_millennium_dos_energy_number(game, driver, memory, vga, cs, eg6, '7', true);
    assert(transparent_digit.accepted && memory.apply(transparent_digit.effects).accepted);
    for (const auto coordinate : {0x090cU, 0x0b0cU}) {
        const auto pos = position_millennium_dos_energy_number(game, driver, memory, cs, eg6,
            static_cast<std::uint16_t>(coordinate));
        assert(pos.accepted && memory.apply(pos.effects).accepted);
        const auto unit = draw_millennium_dos_energy_unit_text(game, bank, driver, memory, vga,
            cs, data, eg6, 0x05be);
        assert(unit.accepted && unit.background_pixels.size() == 32U * 8U && !unit.ports.empty());
        assert(memory.apply(unit.effects).accepted);
        const auto next = draw_millennium_dos_energy_unit_text(game, bank, driver, memory, vga,
            cs, data, eg6, 0x05bf);
        assert(next.accepted && next.background_pixels.empty() && memory.apply(next.effects).accepted);
    }
}

#include "engine/millennium_dos_secondary_special_text.hpp"

#include <cassert>

void test_millennium_dos_secondary_special_glyph(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x6000, eg6 = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"special-glyph-source", true, {}};
    const auto put = [&](NativeRuntimeAddressSpace space, std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, {space, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put(NativeRuntimeAddressSpace::dos_segmented, seg, at, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        dos(seg, at, static_cast<std::uint8_t>(value)); dos(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x05f1U, 0x21U}, {0x077eU, 0x3fU},
             {0x0666U, 0x1bU}, {0x830fU, 0x2dU}})
        for (unsigned i = 0; i < count; ++i) dos(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) dos(data, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) dos(eg6, i, driver[i]);
    assert(memory.apply(setup).accepted);
    setup = {"special-glyph-state", true, {}};
    word(cs, 0x0116, data); dos(cs, 0x05c8, 0); word(0, 0x024c, 0); word(0, 0x024e, eg6);
    word(cs, 0xda2e, 0x62);
    word(eg6, 0x20, 0x0b40); word(eg6, 0x22, 0); word(eg6, 0x688, 0x608); word(eg6, 0x68a, 0x608);
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x122;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const unsigned offset = bank[0x62 * 2] | (static_cast<unsigned>(bank[0x62 * 2 + 1]) << 8U);
    const auto glyph = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga,
        cs, data, eg6, 0x62, static_cast<std::uint16_t>(offset), false, false, 0, false, false, false, false, true);
    assert(glyph.accepted && !glyph.ports.empty() && glyph.next_offset == offset + 1U);
    assert(glyph.ports.size() == 66);
    unsigned port = 0;
    for (unsigned row = 0; row < 8; ++row) for (unsigned plane = 0; plane < 4; ++plane) {
        assert((glyph.ports[port++] == MillenniumDosInt93EgaPortWrite{0x03c4, 2}));
        assert((glyph.ports[port++] == MillenniumDosInt93EgaPortWrite{0x03c5, static_cast<std::uint8_t>(1U << plane)}));
    }
    assert((glyph.ports[port++] == MillenniumDosInt93EgaPortWrite{0x03c4, 2}));
    assert((glyph.ports[port] == MillenniumDosInt93EgaPortWrite{0x03c5, 15}));
    assert(memory.apply(glyph.effects).accepted);
    assert(!step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga,
        cs, data, eg6, 0x63, static_cast<std::uint16_t>(offset), false, false, 0, false, false, false, false, true).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.map_navigation = true;
    sequence.secondary_special_active = true; sequence.next_instruction = 0x8318;
    const auto rendered = render_millennium_dos_secondary_special_text(
        game, bank, driver, memory, vga, sequence, data, eg6);
    if (!rendered.accepted) std::fprintf(stderr, "%s\n", rendered.error.c_str());
    assert(rendered.accepted && !rendered.ports.empty());
    const auto end = static_cast<std::uint16_t>((bank[0x10f * 2] | (bank[0x10f * 2 + 1] << 8)) + 25);
    assert(memory.read_dos_owned_byte(cs, 0x05ca) == static_cast<std::uint8_t>(end));
    assert(memory.read_dos_owned_byte(cs, 0x05cc) == static_cast<std::uint8_t>(data));
}

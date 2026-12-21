#include "engine/millennium_dos_analysis_short.hpp"
#include "engine/millennium_dos_analysis_pixel_patch.hpp"

#include <cassert>

void test_millennium_dos_analysis_short(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-analysis-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x7e56U, 0x50U}, {0x7c20U, 12U},
             {0x068aU, 0x1cU}, {0x06dcU, 0x3fU}, {0x073cU, 0x42U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(data, i, bank[i]);
    word(cs, 0xda20, 0x12cc); word(cs, 0x0116, data); put(cs, 0xda05, 4);
    word(cs, 0x12fa, 0); put(cs, 0x06db, 0);
    assert(memory.apply(setup).accepted);
    auto plan = plan_millennium_dos_analysis_short(game, bank, memory, cs, 0x7e56);
    assert(plan.accepted && plan.calls.size() == 4 && plan.calls.back().argument == 191
        && plan.calls.back().bank_offset == 0x0c1c && plan.return_instruction == 0x7f6a);
    setup = {"test-analysis-short", true, {}};
    word(cs, 0x12fa, 17); word(cs, 0x282e, 191); put(cs, 0x2833, 42);
    assert(memory.apply(setup).accepted);
    plan = plan_millennium_dos_analysis_short(game, bank, memory, cs, 0x7e56);
    assert(plan.accepted && plan.calls.size() == 6 && plan.calls[4].argument == 213
        && plan.calls[4].bank_offset == 0x0e4e && plan.calls[5].argument == 42);
    setup = {"test-analysis-grazer", true, {}};
    word(cs, 0x282e, 0x43);
    assert(memory.apply(setup).accepted);
    plan = plan_millennium_dos_analysis_short(game, bank, memory, cs, 0x7e56);
    assert(plan.accepted && plan.calls[3].argument == 0x43 && plan.calls[3].bank_offset == 0x05d6
        && plan.calls[4].argument == 0xd5);
    setup = {"test-analysis-sios", true, {}};
    word(cs, 0x288e, 0x47); word(cs, 0x12fa, 0x71);
    put(cs, 0x2893, 10);
    assert(memory.apply(setup).accepted);
    plan = plan_millennium_dos_analysis_short(game, bank, memory, cs, 0x7e56);
    assert(plan.accepted && plan.calls[3].argument == 0x47 && plan.calls[3].bank_offset == 0x05fb
        && plan.calls[4].argument == 0xd5 && plan.calls[5].argument == 10);
    setup = {"test-analysis-sios-detached", true, {}};
    put(data, 0x05fb, static_cast<std::uint8_t>(bank[0x05fb] ^ 1U));
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_analysis_short(game, bank, memory, cs, 0x7e56).accepted);
    setup = {"test-analysis-grazer-restore", true, {}};
    word(cs, 0x12fa, 17); word(cs, 0x282e, 0x43);
    assert(memory.apply(setup).accepted);
    setup = {"test-analysis-grazer-detached", true, {}};
    put(data, 0x05d6, static_cast<std::uint8_t>(bank[0x05d6] ^ 1U));
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_analysis_short(game, bank, memory, cs, 0x7e56).accepted);
    auto digits = plan_millennium_dos_analysis_digits(memory, cs, 42);
    assert(digits.accepted && digits.glyphs[0] == '4' && digits.glyphs[1] == '2');
    digits = plan_millennium_dos_analysis_digits(memory, cs, 3);
    assert(digits.accepted && digits.glyphs[0] == ' ' && digits.glyphs[1] == '3');
    setup = {"test-analysis-diagram", true, {}};
    put(cs, 0x2833, 100);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_analysis_short(game, bank, memory, cs, 0x7e56).accepted);
    assert(!plan_millennium_dos_analysis_short(game, bank, memory, cs, 0x7e57).accepted);

    // Both partial and complete numeric patches must read all four planes.
    NativeRuntimeMemory video;
    NativeRuntimeEffectBatch planes{"test-analysis-patch-planes", true, {}};
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 8; ++row)
            for (unsigned col = 0; col < 4; ++col)
                planes.effects.push_back({planes.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                        (104U + row) * 80U + 52U + col},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                    static_cast<std::uint16_t>(plane == 0 ? 0x80 : plane == 2 ? 0x40 : 0)});
    assert(video.apply(planes).accepted);
    MillenniumDosPostGxSequenceCheckpoint patch_sequence;
    patch_sequence.map_analysis_panel = true;
    patch_sequence.analysis_short = true;
    for (const auto& [phase, width] : {std::pair{7U, 16U}, {8U, 32U}}) {
        patch_sequence.analysis_phase = static_cast<std::uint8_t>(phase);
        const auto patch = millennium_dos_analysis_digit_patch(video, patch_sequence);
        assert(patch && patch->x == 416 && patch->y == 104 && patch->width == width
            && patch->height == 8 && patch->pixels.size() == width * 8U);
        assert(patch->pixels[0] == 1 && patch->pixels[1] == 4 && patch->pixels[2] == 0);
    }
    patch_sequence.analysis_short = false;
    assert(!millennium_dos_analysis_digit_patch(video, patch_sequence));

    // $6cf's $32 selects $798 in EG6. AH=2 reads the foreground
    // pointer at $688 and preserves the existing framebuffer outside
    // the glyph mask. The $798 words must never be treated as a palette.
    constexpr std::uint16_t eg6 = 0x6000;
    NativeRuntimeMemory glyph_memory;
    NativeRuntimeEffectBatch glyph_setup{"test-analysis-first-glyph", true, {}};
    auto& saved_setup = setup;
    saved_setup = std::move(glyph_setup);
    for (const auto& [start, count] : {std::pair{0x05f1U, 0x20U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(eg6, i, driver[i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(data, i, bank[i]);
    word(cs, 0x0116, data); put(cs, 0x05c8, 1);
    word(0, 0x024c, 0); word(0, 0x024e, eg6);
    assert(glyph_memory.apply(saved_setup).accepted);
    setup = {"test-analysis-glyph-state", true, {}};
    word(eg6, 0x0020, 7712); word(eg6, 0x0022, 0);
    word(eg6, 0x0688, 0x0608); word(eg6, 0x068a, 0x0798);
    for (unsigned row = 0; row < 8; ++row)
        for (unsigned col = 0; col < 2; ++col)
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::ega_planar, 0, 7712U + row * 80U + col},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0xff});
    assert(glyph_memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto glyph = step_millennium_dos_f4_selected_text(game, bank, driver, glyph_memory, vga,
        cs, data, eg6, 0xbf, 0x0c1c, true);
    assert(glyph.accepted && !glyph.ports.empty() && glyph.next_offset == 0x0c1d);
    const auto grazer = step_millennium_dos_f4_selected_text(game, bank, driver, glyph_memory, vga,
        cs, data, eg6, 0x43, 0x05d6, true);
    assert(grazer.accepted && !grazer.ports.empty() && grazer.next_offset == 0x05d7);
    const auto sios = step_millennium_dos_f4_selected_text(game, bank, driver, glyph_memory, vga,
        cs, data, eg6, 0x47, 0x05fb, true);
    assert(sios.accepted && !sios.ports.empty() && sios.next_offset == 0x05fc);
    assert(!step_millennium_dos_f4_selected_text(game, bank, driver, glyph_memory, vga,
        cs, data, eg6, 0x47, 0x05fb).accepted);
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    MillenniumDosPostGxSequenceCheckpoint label_sequence;
    label_sequence.analysis_indices[0] = 0x47;
    label_sequence.analysis_drawn[0] = 9;
    label_sequence.analysis_color[0] = 0;
    const auto label_view = millennium_dos_analysis_presentation(label_sequence, admitted);
    assert(label_view.selected_text.size() == 1
        && label_view.selected_text[0].text.id == "millennium.dos.research-project.sios"
        && label_view.selected_text[0].width == 144 && label_view.selected_text[0].complete);
    assert(!step_millennium_dos_f4_selected_text(game, bank, driver, glyph_memory, vga,
        cs, data, eg6, 0x43, 0x05d6).accepted);
    // The decimal writer uses the same owned EG6 glyph path after the
    // position reset. Its cursor advances by one 16-pixel cell.
    const auto digit = draw_millennium_dos_analysis_digit(game, driver, glyph_memory, vga, cs, eg6, '4');
    assert(digit.accepted && !digit.ports.empty());
    assert(glyph_memory.apply(digit.effects).accepted);
    assert(glyph_memory.read_dos_owned_byte(eg6, 0x0020) == 0x22);
    assert(glyph_memory.read_dos_owned_byte(eg6, 0x0021) == 0x1e);
    bool changed_pixel = false;
    for (unsigned row = 0; row < 8; ++row)
        for (unsigned col = 0; col < 2; ++col) {
            const auto value = glyph_memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0,
                7712U + row * 80U + col});
            if (value && *value != 0xff) changed_pixel = true;
        }
    assert(changed_pixel);
    setup = {"test-analysis-invalid-foreground", true, {}};
    word(eg6, 0x0688, 0x0798);
    assert(glyph_memory.apply(setup).accepted);
    assert(!step_millennium_dos_f4_selected_text(game, bank, driver, glyph_memory, vga,
        cs, data, eg6, 0xbf, 0x0c1c, true).accepted);
}

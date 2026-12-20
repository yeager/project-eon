#include "engine/millennium_dos_f4_ega_rectangle.hpp"
#include "engine/millennium_dos_f4_ega_selected_highlight.hpp"
#include "engine/millennium_dos_f5_bulletin_prefix.hpp"
#include "engine/millennium_dos_analysis_short.hpp"

#include <cassert>

void test_millennium_dos_f4_ega_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text_driver, std::span<const std::uint8_t> video_driver) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000, text = 0x5800, video = 0x6000, buffer = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f4-rectangle-source", true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t owner, std::uint16_t at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, owner, at}, value);
    };
    for (const auto& [start, count] : {std::pair{0xba5eU, 6U}, {0x4d2cU, 0x40U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}, {0x49beU, 12U},
             {0x4d28U, 4U}, {0x4e17U, 0x38U}, {0x4e4fU, 0x27U}, {0x06cfU, 0x0cU},
             {0x0131U, 13U}, {0x06c3U, 12U}, {0x0b1bU, 0x10U}, {0x0b2bU, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            dos(segment, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    for (std::size_t i = 0; i < text_driver.size(); ++i)
        dos(text, static_cast<std::uint16_t>(i), text_driver[i]);
    for (std::size_t i = 0; i < video_driver.size(); ++i)
        dos(video, static_cast<std::uint16_t>(i), video_driver[i]);
    dos(segment, 0x0107, 0); dos(segment, 0x0108, 0xa0);
    dos(segment, 0x010a, 0); dos(segment, 0x010b, 0);
    dos(segment, 0x010c, 0); dos(segment, 0x010d, 0x70);
    dos(segment, 0xda05, 4); dos(segment, 0x07d8, 0); dos(segment, 0x07d9, 1);
    dos(0, 0x024c, 0); dos(0, 0x024d, 0); dos(0, 0x024e, 0); dos(0, 0x024f, 0x58);
    dos(0, 0x0244, 0); dos(0, 0x0245, 0); dos(0, 0x0246, 0); dos(0, 0x0247, 0x60);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 16000; ++i)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), i}, 0x55);
    assert(memory.apply(setup).accepted);
    const auto completed_color = set_millennium_dos_analysis_color(game, text_driver, memory, segment, text, true, 1);
    assert(completed_color.accepted && memory.apply(completed_color.effects).accepted);
    assert(memory.read_dos_owned_byte(segment, 0x011f) == 1);
    assert(!set_millennium_dos_analysis_color(game, text_driver, memory, segment, video, true, 1).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_graphics_controller_known_mask = 0x13a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto save = save_millennium_dos_f4_ega_screen(game, memory, vga, segment, 0xba61, 0x4d2c, 5);
    assert(save.accepted && memory.apply(save.effects).accepted);
    const auto draw = draw_millennium_dos_f4_ega_rectangle(
        game, memory, vga, segment, text_driver, text, video_driver, video, save);
    assert(draw.accepted && draw.requires_vga_port_commit && memory.apply(draw.effects).accepted);
    assert(memory.read_dos_owned_byte(buffer, 0) == 0x55);
    for (unsigned plane = 0; plane < 4; ++plane) {
        const auto read = [&](unsigned at) {
            return memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), at});
        };
        assert(read(48U * 80U + 7U) == (plane < 3 ? 255 : 0));
        assert(read(175U * 80U + 72U) == (plane < 3 ? 255 : 0));
        assert(read(48U * 80U + 6U) == 0x55 && read(176U * 80U + 7U) == 0x55);
    }
    setup = {"test-f5-rectangle-source", true, {}};
    for (const auto& [start, count] : {std::pair{0xbe2eU, 0x18U}, {0x4a7eU, 12U}})
        for (unsigned i = 0; i < count; ++i)
            dos(segment, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 16000; ++i)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), i}, 0x55);
    assert(memory.apply(setup).accepted);
    const auto bulletin_save = save_millennium_dos_f4_ega_screen(game, memory, vga, segment, 0xbe31, 0x4d2c, 0x15);
    assert(bulletin_save.accepted && bulletin_save.bulletin_panel && memory.apply(bulletin_save.effects).accepted);
    const auto bulletin_draw = draw_millennium_dos_f4_ega_rectangle(
        game, memory, vga, segment, text_driver, text, video_driver, video, bulletin_save);
    assert(bulletin_draw.accepted && memory.apply(bulletin_draw.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane) {
        const auto read = [&](unsigned at) {
            return memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), at});
        };
        assert(read(36U * 80U + 1U) == (plane < 3 ? 255 : 0));
        assert(read(125U * 80U + 78U) == (plane < 3 ? 255 : 0));
        assert(read(35U * 80U + 1U) == 0x55 && read(126U * 80U + 1U) == 0x55);
        assert(read(36U * 80U) == 0x55 && read(36U * 80U + 79U) == 0x55);
    }
    MillenniumDosPostGxSequenceCheckpoint bulletin;
    bulletin.generation = 1; bulletin.game_segment = segment; bulletin.map_navigation = true;
    bulletin.map_function_five = true; bulletin.next_instruction = 0xbe31; bulletin.next_target = 0x4d2c; bulletin.ax = 0x15;
    const auto finish = finish_millennium_dos_f5_rectangle(game, bulletin, memory, bulletin_save);
    assert(finish.accepted && finish.checkpoint.next_instruction == 0xbe39
        && finish.checkpoint.next_target == 0x0666 && finish.checkpoint.ax == 0x15f);
    setup = {"test-industry-rectangle-source", true, {}};
    for (const auto& [start, count] : {std::pair{0x7529U, 6U}, {0x4adeU, 12U}})
        for (unsigned i = 0; i < count; ++i)
            dos(segment, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 16000; ++i)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), i}, 0x55);
    assert(memory.apply(setup).accepted);
    const auto industry_save = save_millennium_dos_f4_ega_screen(game, memory, vga, segment, 0x752e, 0x4d2c, 0x1d);
    assert(industry_save.accepted && industry_save.industry_panel && !industry_save.bulletin_panel
        && memory.apply(industry_save.effects).accepted);
    const auto industry_draw = draw_millennium_dos_f4_ega_rectangle(
        game, memory, vga, segment, text_driver, text, video_driver, video, industry_save);
    assert(industry_draw.accepted && memory.apply(industry_draw.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane) {
        const auto read = [&](unsigned at) {
            return memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), at});
        };
        assert(read(40U * 80U + 33U) == (plane < 3 ? 255 : 0));
        assert(read(115U * 80U + 76U) == (plane < 3 ? 255 : 0));
        assert(read(39U * 80U + 33U) == 0x55 && read(116U * 80U + 33U) == 0x55);
        assert(read(40U * 80U + 32U) == 0x55 && read(40U * 80U + 77U) == 0x55);
    }
    setup = {"test-f4-selected-highlight-source", true, {}};
    // The F5 bulletin rectangle overlaps the untouched sentinel checked below.
    // Start the independent highlight fixture with a fresh planar background.
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 16000; ++i)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), i}, 0x55);
    for (const auto& [start, count] : {std::pair{0xba90U, 8U}, {0x4d36U, 0x40U},
             {0x04d8U, 0x16U}, {0x0498U, 0x20U}, {0x4ad2U, 12U}})
        for (unsigned i = 0; i < count; ++i)
            dos(segment, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    dos(segment, 0xda13, 7); dos(segment, 0xda1e, 9); dos(segment, 0x9726, 1); dos(segment, 0x9727, 0);
    assert(memory.apply(setup).accepted);
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    const auto highlight = draw_millennium_dos_f4_ega_selected_highlight(
        game, memory, vga, segment, text_driver, text, video_driver, video);
    assert(highlight.accepted && highlight.next_instruction == 0x4d6a && memory.apply(highlight.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane) {
        const auto read = [&](unsigned at) {
            return memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), at});
        };
        assert(read(36U * 80U + 23U) == (plane < 3 ? 255 : 0));
        assert(read(187U * 80U + 74U) == (plane < 3 ? 255 : 0));
        assert(read(36U * 80U + 22U) == 0x55 && read(188U * 80U + 23U) == 0x55);
    }
}

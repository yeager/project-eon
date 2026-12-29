#include "engine/millennium_dos_secondary_special_wait.hpp"

#include <cassert>

void test_millennium_dos_secondary_special_dialog(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"special-dialog-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < bank.size(); ++i) put(data, i, bank[i]);
    for (const auto& [start, count] : {std::pair{0x9f17U, 0xb6U}, {0x9cb8U, 0x17U},
             {0x830fU, 0x2dU}, {0x0666U, 0x1bU}, {0x05f7U, 0x1bU}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU},
             {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}, {0x0124U, 13U},
             {0x4d2cU, 10U}, {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}, {0x4bf7U, 0x70U},
             {0x0b76U, 0x61U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (const auto& [at, value] : {std::pair{0xda20U, 0xccU}, {0xda21U, 0x12U},
             {0x9726U, 1U}, {0x9727U, 0U}, {0x972aU, 0x22U}, {0x972bU, 0x9aU},
             {0x972cU, 0x22U}, {0x972dU, 0x9aU}, {0x972eU, 1U}, {0x972fU, 0U},
             {0x9a22U, 20U}, {0x0116U, 0U}, {0x0117U, 0x60U}, {0x07d8U, 0U},
             {0x0121U, 1U}, {0x0122U, 4U}, {0xd0c7U, 6U}, {0xd0c8U, 1U}, {0x12e8U, 1U},
             {0x0107U, 0U}, {0x0108U, 0xa0U}, {0x010aU, 0U}, {0x010bU, 0U},
             {0x010cU, 0U}, {0x010dU, 0x70U}, {0xda05U, 4U}, {0x12ccU, 0x34U}})
        put(cs, at, static_cast<std::uint8_t>(value));
    constexpr unsigned record = 0x281c + 19 * 0x1c;
    put(cs, record, 0x12); put(cs, record + 6, 100); put(cs, record + 7, 100);
    put(cs, record + 0x1a, 25); put(cs, record + 0x1b, 0);
    assert(memory.apply(setup).accepted);
    auto selection = select_millennium_dos_secondary_special(game, memory, 1, cs, 0x4bf7, 0x9f1d);
    assert(selection.accepted && selection.project == 19 * 0x1c + 1 && selection.next_instruction == 0x9f67);
    assert(memory.apply(selection.effects).accepted);
    auto branch = branch_millennium_dos_secondary_special(game, memory, 1, cs, 0x9f67, record);
    assert(branch.accepted && branch.target == 0x830f && memory.apply(branch.effects).accepted);
    auto dialog = plan_millennium_dos_secondary_special_dialog(game, bank, memory, cs, data, branch);
    assert(dialog.accepted && dialog.screen_target == 0x4d2c && dialog.indices[0] == 0x6e
        && dialog.indices[1] == 0x62 && dialog.indices[2] == 0x6f && dialog.indices[3] == 0x10f);
    for (auto size : dialog.sizes) assert(size > 0);
    auto assignment_branch = branch;
    assignment_branch.next_instruction = 0xa067; assignment_branch.dx = 8;
    setup = {"assignment-dialog-caller", true, {}};
    put(cs, 0xda2e, 8); put(cs, 0xda2f, 0);
    assert(memory.apply(setup).accepted);
    for (const auto message : {0x16bU, 0x16dU, 0x16fU}) {
        assignment_branch.ax = static_cast<std::uint16_t>(message);
        const auto planned = plan_millennium_dos_secondary_special_dialog(game, bank, memory, cs, data, assignment_branch);
        assert(planned.accepted && planned.indices[0] == message - 1U && planned.indices[1] == 8
            && planned.indices[2] == message && planned.indices[3] == 0x10f);
    }
    setup = {"assignment-dialog-caller-restore", true, {}};
    put(cs, 0xda2e, 0x62); assert(memory.apply(setup).accepted);
    assert(!prepare_millennium_dos_secondary_special_sound(game, memory, 1, cs, 0x8332, dialog).accepted);
    const auto sound = prepare_millennium_dos_secondary_special_sound(game, memory, 1, cs, 0x832c, dialog);
    assert(sound.accepted && sound.target == 0xd104 && sound.ax == 0x0e);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    std::uint8_t required_voice = 0;
    assert(service_millennium_dos_secondary_special_sound(game, memory, 1, cs, sound,
        {}, 0, {}, 0, vga, nullptr, nullptr, &required_voice));
    assert(required_voice == 0xff); // $d0c9 returns immediately for nonzero $0121.
    setup = {"special-dialog-screen", true, {}};
    for (unsigned i = 0; i < 4; ++i) for (unsigned j = 0; j < 0x2f80; ++j)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(i), 0x0b40U + j},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(i + 1U)});
    assert(memory.apply(setup).accepted);
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x0e;
    vga.ega_mode_graphics_controller_known_mask = 1U << 5U;
    const auto screen = save_millennium_dos_secondary_special_screen(game, memory, vga, cs, dialog);
    assert(screen.accepted && screen.effects.effects.size() == 0xbe00 && memory.apply(screen.effects).accepted);
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x12a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto restored = restore_millennium_dos_secondary_special_screen(
        game, memory, vga, 1, cs, 0x8335, {0x7000, 0}, 1);
    assert(restored.accepted && restored.next_instruction == 0x8338
        && restored.effects.effects.size() == 0xbe00 && memory.apply(restored.effects).accepted);
    assert(!restore_millennium_dos_secondary_special_screen(
        game, memory, vga, 1, cs, 0x8335, {0x7000, 0}, 2).accepted);
    const auto stream = begin_millennium_dos_secondary_special_stream(game, memory, cs, dialog, 0);
    assert(stream && memory.apply(*stream).accepted && memory.read_dos_owned_byte(cs, 0x05c8) == 0);
    assert(!begin_millennium_dos_secondary_special_stream(game, memory, cs, dialog, 4));
    setup = {"special-dialog-mouse", true, {}}; put(cs, 0x07f9, 0);
    assert(memory.apply(setup).accepted);
    auto input = poll_millennium_dos_secondary_special_input(game, memory, cs, 0x8332, false,
        MillenniumDosMouseState{0, 0, 1});
    assert(input.accepted && input.down && !input.complete && !input.released);
    input = poll_millennium_dos_secondary_special_input(game, memory, cs, 0x8332, false,
        MillenniumDosMouseState{0, 0, 0});
    assert(input.accepted && input.released && !input.complete);
    input = poll_millennium_dos_secondary_special_input(game, memory, cs, 0x8332, true,
        MillenniumDosMouseState{0, 0, 1});
    assert(input.accepted && input.complete);
    // The $9fa6 continuation clears the second slot and preserves the first.
    assert(!finish_millennium_dos_secondary_special(memory, 1, cs, 0x830f, 0x833b).accepted);
    const auto finished = finish_millennium_dos_secondary_special(memory, 1, cs, 0x830f, 0x9fa6);
    assert(finished.accepted && finished.next_instruction == 0x7fcd && memory.apply(finished.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x12cc) == 0x34);
    for (unsigned at : {0x1300U, 0x1301U, 0x1302U, 0x1303U, 0x1306U, 0x1308U, 0x1309U})
        assert(memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)) == 0);
    input = poll_millennium_dos_secondary_special_input(game, memory, cs, 0x8338, false,
        MillenniumDosMouseState{0, 0, 2});
    assert(input.accepted && !input.complete);
    input = poll_millennium_dos_secondary_special_input(game, memory, cs, 0x8338, false,
        MillenniumDosMouseState{0, 0, 0});
    assert(input.accepted && input.complete);
    setup = {"special-dialog-detached-bank", true, {}}; put(data, dialog.offsets[0], 0);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_secondary_special_dialog(game, bank, memory, cs, data, branch).accepted);
}

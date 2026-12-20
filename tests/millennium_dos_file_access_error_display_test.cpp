#include "data/zip_archive.hpp"
#include "engine/millennium_dos_file_access_error_display.hpp"
#include "engine/millennium_dos_file_access_error_text.hpp"
#include "engine/millennium_dos_file_access_error_services.hpp"
#include "engine/millennium_dos_file_error_reinitialization.hpp"
#include "engine/millennium_dos_file_panel_cursor_return.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2) return 77;
    const auto path = std::filesystem::path(argv[1]) / "Millennium-Return-to-Earth_DOS_EN.zip";
    if (!std::filesystem::exists(path)) return 77;
    const auto archive = ZipArchive::open_verified(path,
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123");
    const auto game = archive.extract_asset_by_sha256(
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto video = archive.extract_asset_by_sha256(
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a");
    const auto bank = archive.extract_asset_by_sha256(
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    assert(game && video && bank);
    constexpr std::uint16_t cs = 0x2000, vs = 0x5000, bs = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch init{"file-error-display-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, unsigned value) {
        init.effects.push_back({init.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xc652U, 0x23U}, {0x4d36U, 0x35U},
             {0x4e17U, 0x38U}, {0x04d8U, 0x17U}, {0x0498U, 0x20U}, {0x0124U, 13U},
             {0x0bd7U, 8U}, {0x4b26U, 12U}, {0x0596U, 0x11U}, {0x0b9dU, 0x3aU},
             {0xc980U, 0x2cU}, {0x0121U, 1U}, {0x4b56U, 12U}, {0xca37U, 1U},
             {0x741dU, 0x38U}, {0x7511U, 0x10U}, {0x76cfU, 0x21U}, {0x09faU, 0x2aU},
             {0xd3d5U, 6U}, {0x7601U, 0x19U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, (*game)[start + i - 0x100U]);
    for (unsigned i = 0; i < video->size(); ++i) put(vs, i, (*video)[i]);
    for (unsigned i = 0; i < bank->size(); ++i) put(bs, i, (*bank)[i]);
    put(cs, 0xda00, 2); put(cs, 0xda01, 0);
    put(cs, 0x07d8, 0); put(cs, 0xda05, 4); put(cs, 0x011f, 7);
    put(0, 0x0244, 0); put(0, 0x0245, 0); put(0, 0x0246, 0); put(0, 0x0247, 0x50);
    assert(memory.apply(init).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x13a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const MillenniumDosFileAccessContinuation returned{0xc657, 2, true};
    const auto draw = draw_millennium_dos_file_access_error_rectangle(*game, memory, vga, *video, vs, cs, returned);
    assert(draw.accepted && draw.return_instruction == 0xc668);
    auto other_foreground = memory;
    assert(other_foreground.apply({"file-error-prior-text-color", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x011f},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 15}}}).accepted);
    assert(draw_millennium_dos_file_access_error_rectangle(
        *game, other_foreground, vga, *video, vs, cs, returned).accepted);
    auto other_registers = vga;
    other_registers.ega_mode_graphics_controller_known_mask = 1U << 5U;
    other_registers.ega_mode_graphics_controller_registers[1] = 15;
    other_registers.ega_mode_graphics_controller_registers[3] = 0x18;
    other_registers.ega_mode_graphics_controller_registers[8] = 0;
    assert(draw_millennium_dos_file_access_error_rectangle(
        *game, memory, other_registers, *video, vs, cs, returned).accepted);
    other_registers.ega_mode_graphics_controller_registers[5] = 1;
    assert(!draw_millennium_dos_file_access_error_rectangle(
        *game, memory, other_registers, *video, vs, cs, returned).accepted);
    assert(!finish_millennium_dos_file_access_error_rectangle(memory, *game, cs, returned, draw));
    assert(memory.apply(draw.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x011f) == 7);
    const auto next = finish_millennium_dos_file_access_error_rectangle(memory, *game, cs, returned, draw);
    assert(next && next->instruction == 0xc66c && next->target == 0x0666);
    const auto text = plan_millennium_dos_file_access_error_text(memory, *bank, bs, cs, *game, returned, *next);
    assert(text && text->size() == 4 && text->back().text && text->back().size == 13);
    assert(!plan_millennium_dos_file_access_error_text(memory, *bank, bs + 1, cs, *game, returned, *next));
    auto other = returned;
    other.instruction = 0xc652;
    const auto save_text = plan_millennium_dos_file_access_error_text(memory, *bank, bs, cs, *game, other, *next);
    assert(save_text && save_text->size() == 4 && save_text->back().offset == 0x2b1c);
    assert(memory.apply({"file-error-other", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda00},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 3}}}).accepted);
    other = {0xc657, 3, true};
    const auto load_text = plan_millennium_dos_file_access_error_text(memory, *bank, bs, cs, *game, other, *next);
    assert(load_text && load_text->size() == 4 && load_text->back().offset == 0x2b31);
    assert(memory.apply({"file-error-detach-bank", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, bs, 0x2b31},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}}).accepted);
    assert(!plan_millennium_dos_file_access_error_text(memory, *bank, bs, cs, *game, other, *next));
    const auto close = advance_millennium_dos_file_access_error_service(memory, *game, cs, *next);
    assert(close && close->instruction == 0xc66f && close->target == 0x0596);
    const auto input = advance_millennium_dos_file_access_error_service(memory, *game, cs, *close);
    assert(input && input->instruction == 0xc672 && input->target == 0x0b9d);
    const auto panel = advance_millennium_dos_file_access_error_service(memory, *game, cs, *input);
    assert(panel && panel->instruction == 0xc980 && panel->target == 0);
    const auto closed = close_millennium_dos_file_error_handle(memory, cs, *game, other, *close, {});
    assert(closed && closed->requested_handle == 3 && closed->ax == 6 && closed->carry
        && closed->next.instruction == 0xc672);
    const std::uint16_t active[] = {3};
    assert(!close_millennium_dos_file_error_handle(memory, cs, *game, other, *close, active));
    using Phase = MillenniumDosFileErrorInputPhase;
    const auto set_byte = [&](unsigned at, std::uint8_t value) {
        assert(memory.apply({"file-error-input-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value}}}).accepted);
    };
    set_byte(0x07f9, 1); set_byte(0x2f36, 1); set_byte(0x2f23, 0);
    const auto poll = [&](Phase phase, std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
        return poll_millennium_dos_file_error_input(memory, cs, *game, closed->next, phase, mouse);
    };
    assert(poll(Phase::release)->phase == Phase::release);
    set_byte(0x2f36, 0);
    assert(poll(Phase::release)->phase == Phase::press);
    assert(poll(Phase::press)->phase == Phase::press);
    set_byte(0x2f23, 1);
    assert(poll(Phase::press)->phase == Phase::complete);
    set_byte(0x07f9, 0); set_byte(0x07d9, 1);
    assert(!poll(Phase::release));
    assert(poll(Phase::release, MillenniumDosMouseState{0, 0, 1})->phase == Phase::release);
    assert(poll(Phase::release, MillenniumDosMouseState{0, 0, 2})->phase == Phase::press);
    assert(poll(Phase::press, MillenniumDosMouseState{0, 0, 1})->next.instruction == 0xc980);
    assert(!poll(Phase::complete));
    const auto completed_input = poll(Phase::press, MillenniumDosMouseState{0, 0, 1});
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.cx = 0x7511; prior.map_navigation = true;
    prior.next_instruction = 0xc980;
    assert(!begin_millennium_dos_file_error_reinit(*game, memory, prior, *poll(Phase::release,
        MillenniumDosMouseState{0, 0, 0})));
    auto reinit = begin_millennium_dos_file_error_reinit(*game, memory, prior, *completed_input);
    assert(reinit && reinit->ds == cs && reinit->es == cs && reinit->checkpoint.ax == 0x23);
    auto load_prior = prior;
    load_prior.cx = 0x7519;
    const auto load_reinit = begin_millennium_dos_file_error_reinit(*game, memory, load_prior, *completed_input);
    assert(load_reinit && load_reinit->checkpoint.cx == 0x7519);
    load_prior.cx = 0x7415;
    assert(!begin_millennium_dos_file_error_reinit(*game, memory, load_prior, *completed_input));
    for (const auto& [call, target, returned_to, next_call, next_target, ax] : {
        std::array<unsigned, 6>{0xc989, 0x4d36, 0xc98c, 0xc98f, 0x4d36, 0x27},
        {0xc98f, 0x4d36, 0xc992, 0xc995, 0x0666, 0x12e},
        {0xc995, 0x0666, 0xc998, 0xc9a4, 0x0666, 0x184},
        {0xc9a4, 0x0666, 0xc9a7, 0xc9a9, 0x06cf, 7}}) {
        if (call == 0xc989 || call == 0xc98f) {
            assert(!draw_millennium_dos_file_panel_init_rectangle(
                *game, memory, vga, reinit->checkpoint, *video, vs).accepted);
            assert(draw_millennium_dos_file_error_reinit_rectangle(
                *game, memory, vga, *reinit, *video, vs).accepted);
        }
        assert(!resume_millennium_dos_file_error_reinit(*game, memory, *reinit, call, target, returned_to + 1));
        reinit = resume_millennium_dos_file_error_reinit(*game, memory, *reinit, call, target, returned_to);
        assert(reinit && reinit->checkpoint.next_instruction == next_call
            && reinit->checkpoint.next_target == next_target && reinit->checkpoint.ax == ax);
    }
    // Error reentry returns through $76e9 and never resaves the hit lists.
    set_byte(0x75aa, 0x11); set_byte(0x75ab, 0x75); set_byte(0x6e92, 0);
    set_byte(0xda1e, 0); set_byte(0x75af, 0x10); set_byte(0x75b0, 0x76);
    set_byte(0x75a6, 0x07); set_byte(0x75a7, 0x32); set_byte(0x75a8, 12); set_byte(0x75ae, 0);
    set_byte(0x07d8, 0); set_byte(0x07f9, 1); set_byte(0x2f36, 0); set_byte(0x2f23, 0);
    prior.next_instruction = 0xca37; prior.next_target = 0; prior.si = 0xc652; prior.remaining = 0;
    const auto waiting = finish_millennium_dos_file_error_reinit_list(*game, memory, prior);
    assert(waiting && waiting->cx == 0x7511 && waiting->next_instruction == 0x76e9
        && waiting->next_target == 0x0b76);
    const auto cursor = advance_millennium_dos_file_panel_cursor_wait(*game, memory, *waiting, std::nullopt);
    assert(cursor && cursor->next_instruction == 0x76ec);
    auto returned_cursor = *cursor;
    returned_cursor.next_instruction = 0x76ef; returned_cursor.next_target = 0;
    set_byte(0x07d8, 1);
    const auto after_cursor = finish_millennium_dos_file_panel_cursor_return(*game, memory, returned_cursor);
    assert(after_cursor && after_cursor->cx == 0x7511 && after_cursor->next_instruction == 0xd3d8);
    prior.cx = 0x7519;
    assert(!finish_millennium_dos_file_error_reinit_list(*game, memory, prior));
    set_byte(0x75aa, 0x19); set_byte(0x6e92, 1); set_byte(0x07d8, 0);
    assert(finish_millennium_dos_file_error_reinit_list(*game, memory, prior));
    assert(!advance_millennium_dos_file_access_error_service(memory, *game, cs, {0xc66c, 0x0596}));
    vga.function_zero_complete = false;
    assert(!draw_millennium_dos_file_access_error_rectangle(*game, memory, vga, *video, vs, cs, returned).accepted);
}

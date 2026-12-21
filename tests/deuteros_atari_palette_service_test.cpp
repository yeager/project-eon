#include "engine/deuteros_atari_state0_palette_service.hpp"
#include "engine/deuteros_atari_state0_initial_frame.hpp"
#include "engine/deuteros_atari_state0_setscreen.hpp"
#include "engine/deuteros_atari_state0_second_tick.hpp"
#include "engine/deuteros_atari_state0_initial_sprites.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto game = eon::read_deuteros_atari_physical_raw_range(*disk, 0x4800, 0x4800);
    assert(game);
    const eon::DeuterosAtariState0InitialDispatch dispatch{9, 0, 0x16800, true, 0x138ea};
    const auto payload = eon::read_deuteros_atari_state0_initial_payload(*game, *disk, dispatch);
    assert(payload && payload->requested_bytes == 0x1faee && payload->scratch_read.size() == 0x400
        && payload->payload_read.size() == 0x1fc00);
    eon::DeuterosAtariVirtualPaletteMemory memory;
    memory.generation = 9;
    memory.sequence = 4;
    memory.objects.fill(0xa5);
    memory.display_palette.fill(0x777);
    const auto trap = eon::advance_deuteros_atari_state0_palette_header(*payload, memory);
    assert(trap && trap->stop_before_address == 0x15236 && trap->palette_address == 0x27e40);
    const auto word = [&](std::uint32_t address) {
        const auto i = address - 0x1502e;
        return static_cast<unsigned>((memory.objects[i] << 8U) | memory.objects[i + 1]);
    };
    const auto longword = [&](std::uint32_t address) {
        return (word(address) << 16U) | word(address + 2);
    };
    assert(word(0x1502e) == 0 && word(0x15180) == 4 && longword(0x15182) == 0x27724);
    assert(longword(0x1519e) == 0x27e40 && longword(0x151a2) == 0
        && memory.sprite_1740a == 0x27f78 && longword(0x151a6) == 0x29d7a
        && longword(0x151aa) == 0x29ffa);
    assert(!eon::complete_deuteros_atari_state0_palette_xbios6(*payload, *trap, false, memory));
    assert(memory.sequence == 5 && memory.display_palette[0] == 0x777);
    assert(eon::complete_deuteros_atari_state0_palette_xbios6(*payload, *trap, true, memory));
    assert(memory.sequence == 6 && memory.display_palette[0] == 0);
    assert(!eon::complete_deuteros_atari_state0_palette_xbios6(*payload, *trap, true, memory));
    auto corrupt = *payload;
    corrupt.payload_read[100] ^= 1;
    assert(!eon::project_deuteros_atari_state0_palette(corrupt));
    auto second = dispatch;
    second.selection = 1;
    second.logical_offset = 0x3de00;
    const auto second_payload = eon::read_deuteros_atari_state0_initial_payload(*game, *disk, second);
    assert(second_payload && second_payload->requested_bytes == 0xde10
        && second_payload->payload_read.size() == 0xe000
        && eon::project_deuteros_atari_state0_palette(*second_payload));
    eon::DeuterosAtariVirtualVbl vbl;
    vbl.generation = 9;
    vbl.queue_address = 0x9000;
    assert(!eon::advance_deuteros_atari_state0_vbl(*game, *payload, *trap, false, 42, memory, vbl));
    const auto receipt = eon::advance_deuteros_atari_state0_vbl(*game, *payload, *trap, true, 42, memory, vbl);
    assert(receipt && vbl.slot_4 == 0x14a8e && vbl.saved_clock_14a28 == 42);
    std::array<std::uint8_t, 4 * 0x18> slots{};
    std::array<std::uint8_t, 32000> screen;
    screen.fill(0xa5);
    assert(!eon::advance_deuteros_atari_state0_first_frame(
        *game, *payload, *receipt, vbl, memory, 0, 0, 0x71100, 0, slots, screen));
    assert(screen[0] == 0xa5);
    const auto frame = eon::advance_deuteros_atari_state0_first_frame(
        *game, *payload, *receipt, vbl, memory, 0, 0xb000, 0x71100, 0xb000, slots, screen);
    assert(frame && frame->active_count == 4 && frame->frame_counter == 1
        && frame->screen_address == 0xb000 && frame->stop_before_address == 0x155c4);
    for (auto byte : screen) assert(byte == 0);
    for (std::size_t n = 0; n < 4; ++n) {
        assert(slots[n * 0x18] == 0 && slots[n * 0x18 + 1] == 0xff);
        assert(slots[n * 0x18 + 6] == 0 && slots[n * 0x18 + 7] == 3);
        assert(slots[n * 0x18 + 8] == 0 && slots[n * 0x18 + 9] == 0);
    }
    assert(!eon::advance_deuteros_atari_state0_first_frame(
        *game, *payload, *receipt, vbl, memory, 0, 0xb000, 0x71100, 0xb000, slots, screen));
    eon::DeuterosAtariState0VirtualVideo video;
    video.generation = 9;
    assert(!eon::advance_deuteros_atari_state0_setscreen(*game, *frame, screen, false, video));
    const auto vsync = eon::advance_deuteros_atari_state0_setscreen(*game, *frame, screen, true, video);
    assert(vsync && vsync->stop_before_address == 0x155d0 && video.waiting_vsync
        && video.logical_screen == 0xb000 && video.physical_screen == 0xb000);
    assert(!eon::complete_deuteros_atari_state0_vsync(*vsync, false, video));
    const auto resume = eon::complete_deuteros_atari_state0_vsync(*vsync, true, video);
    assert(resume && *resume == 0x1390e && !video.waiting_vsync);
    assert(!eon::complete_deuteros_atari_state0_vsync(*vsync, true, video));
    assert(!eon::advance_deuteros_atari_state0_setscreen(*game, *frame, screen, true, video));
    std::array<std::uint8_t, 0x3e6> sprites{};
    std::copy_n(game->begin() + (0x16ee4 - 0x13200), sprites.size(), sprites.begin());
    assert(eon::advance_deuteros_atari_state0_initial_sprites(*game, dispatch, std::span(sprites).first(0x358)));
    assert(!eon::advance_deuteros_atari_state0_second_tick(
        *game, *payload, video, memory, false, 1, 0xb000, 0x71100, 0x71100, slots, sprites, screen));
    const auto tick = eon::advance_deuteros_atari_state0_second_tick(
        *game, *payload, video, memory, true, 1, 0xb000, 0x71100, 0x71100, slots, sprites, screen);
    assert(tick && tick->frame_counter == 2 && tick->busy && tick->screen_address == 0x71100);
    assert(slots[0] == 0 && slots[1] == 0xff && slots[7] == 3 && slots[9] == 0);
    assert(slots[2 * 0x18 + 9] == 0x4f && memory.display_palette[1] == 0x443);
    assert(std::all_of(screen.begin(), screen.end(), [](auto byte) { return byte == 0; }));
    assert(!eon::advance_deuteros_atari_state0_second_tick(
        *game, *payload, video, memory, true, 1, 0xb000, 0x71100, 0x71100, slots, sprites, screen));
    const auto tick_vsync = eon::advance_deuteros_atari_state0_tick_setscreen(*tick, true, video);
    assert(tick_vsync && video.physical_screen == 0x71100);
    assert(eon::complete_deuteros_atari_state0_vsync(*tick_vsync, true, video));
    const auto third = eon::advance_deuteros_atari_state0_third_tick(
        *game, *payload, video, 2, 0xb000, 0x71100, 0xb000, slots, screen);
    assert(third && third->frame_counter == 3 && third->screen_address == 0xb000);
    assert(slots[1] == 1 && slots[3] == 8 && slots[5] == 0xb7);
    assert(slots[2 * 0x18 + 9] == 0x4e);
    assert(std::any_of(screen.begin(), screen.end(), [](auto byte) { return byte != 0; }));
    assert(eon::to_hex(eon::sha256(screen)) ==
        "b52e7fd5bf4024d2ef964bf789c6c6624bee9d52ccc05a12bda1c993536648a9");
    assert(eon::advance_deuteros_atari_state0_tick_setscreen(*third, true, video));
}

#include "engine/millennium_dos_command_home_order.hpp"
#include "engine/millennium_dos_home_order_redraw.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    constexpr std::uint16_t cs = 0x4000, pool = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"command-home-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb145U, 0x124U}, {0x5f9aU, 76U},
             {0x76cfU, 0x1aU}, {0xade5U, 16U}, {0xadacU, 9U},
             {0xb269U, 0x0fU}, {0xae89U, 0x37U}, {0x0666U, 0x1cU}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, (*game)[start - 0x100U + i]);
    word(cs, 0x0112, 4); word(cs, 0x0114, pool); word(cs, 0xda2a, 4);
    word(cs, 0x75a6, 0xadb5); put(cs, 0x75a8, 2); word(cs, 0x75aa, 0xb145);
    put(cs, 0xda1e, 7); put(cs, 0xda39, 0); word(cs, 0xadbb, 0xb145);
    put(pool, 4, 6); word(pool, 6, 0x1100); put(pool, 0x12, 0x11); word(pool, 0x1e, 6);
    put(pool, 0x50, 0); put(cs, 0x5e46, 0); put(cs, 0x5e47, (*game)[0x5d47]);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.next_instruction = 0x76e8; prior.next_target = prior.cx = 0xb145;
    const auto order = begin_millennium_dos_command_home_order(*game, memory, prior);
    assert(order.accepted && order.checkpoint.next_instruction == 0xb269);
    auto applied = memory;
    assert(applied.apply(order.effects).accepted);
    assert(applied.read_dos_owned_byte(pool, 0x1e) == 14);
    assert(applied.read_dos_owned_byte(pool, 0x14) == 45);
    assert(applied.read_dos_owned_byte(pool, 0x20) == 0x72);
    assert(applied.read_dos_owned_byte(pool, 0x21) == 0x4b);
    const auto redraw = begin_millennium_dos_home_order_redraw(*game, applied, order);
    assert(redraw.accepted && redraw.checkpoint.next_instruction == 0xaebd
        && redraw.checkpoint.next_target == 0x0666 && redraw.checkpoint.ax == 0x3b);
    assert(applied.apply(redraw.effects).accepted);
    assert(applied.read_dos_owned_byte(cs, 0xda39) == 0x11);
    auto detached = order; detached.checkpoint.next_target = 0x0666;
    assert(!begin_millennium_dos_home_order_redraw(*game, applied, detached).accepted);
    setup = {"command-home-existing", true, {}};
    put(cs, 0x5e46, 1); word(cs, 0x27c4, 0x1384); put(cs, 0x1392, 17);
    assert(memory.apply(setup).accepted);
    const auto existing = begin_millennium_dos_command_home_order(*game, memory, prior);
    assert(existing.accepted && existing.record == 0x1384
        && existing.checkpoint.next_instruction == 0xb22e && existing.checkpoint.next_target == 0x894a);
    setup = {"command-home-unassigned", true, {}};
    word(pool, 6, 0);
    assert(memory.apply(setup).accepted);
    assert(!begin_millennium_dos_command_home_order(*game, memory, prior).accepted);
}

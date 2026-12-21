#include "engine/millennium_dos_home_order_text.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto bank = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    assert(game && bank);
    constexpr std::uint16_t cs = 0x4000, pool = 0x6000, text = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"home-order-text-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0xae89U, 0x3cU}, {0x0666U, 0x1cU}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, (*game)[start - 0x100U + i]);
    for (unsigned i = 0; i < bank->size(); ++i) put(text, i, (*bank)[i]);
    word(cs, 0x0112, 4); word(cs, 0x0114, pool); word(cs, 0x0116, text);
    word(cs, 0xda2a, 4); put(cs, 0xda39, 0x11); put(cs, 0x05c8, 1);
    put(pool, 4, 6); put(pool, 4 + 0x0e, 0x11); word(pool, 4 + 0x1a, 14);
    word(pool, 4 + 0x10, 45); word(pool, 4 + 0x12, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint caller;
    caller.generation = 1; caller.game_segment = cs; caller.map_navigation = true;
    caller.si = 4; caller.ax = 0x3b; caller.next_instruction = 0xaebd; caller.next_target = 0x0666;
    const auto start = start_millennium_dos_home_order_text(*game, *bank, memory, caller);
    assert(start.result.accepted && start.cursor.index == 0x3b);
    assert(start.cursor.start == 0x5a5 && start.cursor.end == 0x5b2);
    auto active = memory;
    assert(active.apply(start.result.effects).accepted);
    assert(active.read_dos_owned_byte(cs, 0x05c8) == 0);
    assert(!finish_millennium_dos_home_order_text(*game, *bank, active, start.cursor).result.accepted);
    // Test the return contract independently of the glyph renderer.
    auto terminal = start.cursor;
    terminal.stream.helper_offset = terminal.end;
    const auto first = finish_millennium_dos_home_order_text(*game, *bank, active, terminal);
    assert(first.result.accepted && first.complete && first.result.checkpoint.next_instruction == 0xaebd);
    assert(active.apply(first.result.effects).accepted);
    const auto name = begin_millennium_dos_home_order_name(*game, *bank, active, first.result.checkpoint);
    assert(name.accepted && name.checkpoint.ax == 0x47 && name.checkpoint.next_instruction == 0xaec5);
    assert(active.apply(name.effects).accepted);
    const auto second = begin_millennium_dos_home_order_text(*game, *bank, active, name.checkpoint);
    assert(second && second->index == 0x47 && second->start == 0x5fb);
    terminal = *second; terminal.stream.helper_offset = terminal.end;
    const auto done = finish_millennium_dos_home_order_text(*game, *bank, active, terminal);
    assert(done.result.accepted && done.result.checkpoint.next_instruction == 0xaec5
        && done.result.checkpoint.next_target == 0);
    auto corrupt = *bank; corrupt[0] ^= 1;
    assert(!begin_millennium_dos_home_order_text(*game, corrupt, active, name.checkpoint));
    terminal.stream.helper_segment = pool;
    assert(!finish_millennium_dos_home_order_text(*game, *bank, active, terminal).result.accepted);
    setup = {"home-order-text-corruption", true, {}};
    put(text, second->start, 0xff);
    assert(active.apply(setup).accepted);
    assert(!begin_millennium_dos_home_order_text(*game, *bank, active, name.checkpoint));
}

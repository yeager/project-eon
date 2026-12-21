#include "engine/millennium_dos_home_order_value.hpp"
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
    NativeRuntimeEffectBatch setup{"home-order-value-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < game->size(); ++i) put(cs, 0x100U + i, (*game)[i]);
    assert(memory.apply(setup).accepted);
    setup = {"home-order-value-fields", true, {}};
    word(cs, 0x112, 4); word(cs, 0x114, pool); word(cs, 0xda2a, 4);
    put(pool, 4, 6); word(pool, 0x1e, 14); word(pool, 0x14, 45); word(pool, 0x16, 0);
    assert(memory.apply(setup).accepted);
    for (unsigned category = 8; category < 46; ++category) {
        auto source = memory;
        NativeRuntimeEffectBatch select{"category-" + std::to_string(category), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, pool, 0x12}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, category}}};
        assert(source.apply(select).accepted);
        MillenniumDosPostGxSequenceCheckpoint caller;
        caller.generation = 1; caller.game_segment = cs; caller.map_navigation = true;
        caller.si = 4; caller.cx = static_cast<std::uint16_t>(0x0e00U | category);
        caller.ax = static_cast<std::uint16_t>(category); caller.next_instruction = 0xaf0e;
        const auto result = advance_millennium_dos_home_order_value(*game, source, caller);
        assert(result.accepted && result.checkpoint.next_instruction == 0xaf28
            && result.checkpoint.ax == 0x6c && result.checkpoint.si == 0x14 && result.checkpoint.dx == 45
            && result.checkpoint.cx == caller.cx);
        caller.ax ^= 1U;
        assert(!advance_millennium_dos_home_order_value(*game, source, caller).accepted);
        caller.ax ^= 1U;
        NativeRuntimeEffectBatch corrupt{"value-corrupt", true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, pool, 0x14}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0}}};
        assert(source.apply(corrupt).accepted);
        assert(!advance_millennium_dos_home_order_value(*game, source, caller).accepted);
    }
}

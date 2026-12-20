#include "engine/millennium_dos_sprite_history_reset.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"sprite-history-source-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned at = 0x7aab; at < 0x7b6f; ++at) put(at, (*game)[at - 0x100U]);
    for (unsigned at = 0xdb48; at < 0xdb55; ++at) put(at, 0xee);
    assert(memory.apply(setup).accepted);
    for (unsigned selector = 8; selector <= 46; ++selector) {
        auto staged = memory;
        const auto plan = plan_millennium_dos_sprite_history_reset(
            *game, staged, cs, cs, 0x7b47, static_cast<std::uint8_t>(selector));
        assert(plan && staged.apply(*plan).accepted);
        const unsigned record = 0x7aabU + (selector - 8U) * 4U;
        const unsigned count = (*game)[record - 0x100U];
        assert(staged.read_dos_owned_byte(cs, 0xda0a) == count);
        assert(staged.read_dos_owned_byte(cs, 0xda09) == 0);
        assert(staged.read_dos_owned_byte(cs, 0xda39) == 0);
        assert(staged.read_dos_owned_byte(cs, 0xdb4b) == 0);
        for (unsigned i = 0; i < count; ++i)
            assert(staged.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xdb4cU + i))
                == (*game)[record + 1U + i - 0x100U]);
        for (unsigned at = 0xdb48; at < 0xdb4b; ++at)
            assert(staged.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)) == 0xee);
        assert(staged.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xdb4cU + count)) == 0xee);
    }
    assert(!plan_millennium_dos_sprite_history_reset(*game, memory, cs, 0, 0x7b47, 8));
    assert(!plan_millennium_dos_sprite_history_reset(*game, memory, cs, cs, 0x7b48, 8));
    assert(!plan_millennium_dos_sprite_history_reset(*game, memory, cs, cs, 0x7b47, 47));
    setup = {"sprite-history-detached-source", true, {}};
    put(0x7aab, 0xff); assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_sprite_history_reset(*game, memory, cs, cs, 0x7b47, 8));
}

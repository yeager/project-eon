#include "engine/millennium_dos_colony_destination.hpp"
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
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"colony-destination-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < 38U * 2U; ++i) put(0x5f9aU + i, (*game)[0x5e9aU + i]);
    // Category 17 resolves to the 12-byte entry at $5e3e, whose
    // index selects the independent production row at $2afa.
    put(0x5e47, (*game)[0x5d47]);
    assert(memory.apply(setup).accepted);
    const auto destination = resolve_millennium_dos_colony_destination(*game, memory, cs, 17, 0x4b72);
    assert(destination.accepted && destination.row == 0x5e3e
        && destination.index == 3 && destination.flag_row == 0x2afa);
    assert(!resolve_millennium_dos_colony_destination(*game, memory, cs, 17, 0x17da).accepted);
    assert(!resolve_millennium_dos_colony_destination(*game, memory, cs, 7, 0x4b72).accepted);
    setup = {"colony-destination-corrupt", true, {}};
    put(0x5fac, 0);
    assert(memory.apply(setup).accepted);
    assert(!resolve_millennium_dos_colony_destination(*game, memory, cs, 17, 0x4b72).accepted);
    setup = {"colony-destination-index-corrupt", true, {}};
    put(0x5fac, (*game)[0x5eac]); put(0x5e47, 4);
    assert(memory.apply(setup).accepted);
    assert(!resolve_millennium_dos_colony_destination(*game, memory, cs, 17, 0x4b72).accepted);
}

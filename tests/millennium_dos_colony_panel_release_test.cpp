#include "engine/millennium_dos_colony_panel_release.hpp"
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
    NativeRuntimeEffectBatch setup{"colony-release-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x71caU, 0x57U}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, (*game)[start + i - 0x100U]);
    put(0x6f98, 0x21); put(0x6f99, 0x72); put(0x6e98, 1); put(0xda1e, 8);
    put(0x07f9, 0); put(0x07d9, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.cx = 0x71ca;
    prior.next_instruction = 0x7220; prior.next_target = 0x0b76;
    assert(!advance_millennium_dos_colony_panel_release(*game, memory, prior, std::nullopt).accepted);
    for (unsigned buttons = 0; buttons <= 7; ++buttons) {
        const auto step = advance_millennium_dos_colony_panel_release(
            *game, memory, prior, MillenniumDosMouseState{0, 0, static_cast<std::uint8_t>(buttons)});
        assert(step.accepted && step.checkpoint.next_instruction == ((buttons & 3U) ? 0x7220 : 0x76e9));
    }
    setup = {"colony-release-keyboard", true, {}};
    put(0x07f9, 1); put(0x2f36, 1); put(0x2f23, 0);
    assert(memory.apply(setup).accepted);
    assert(advance_millennium_dos_colony_panel_release(*game, memory, prior, std::nullopt)
        .checkpoint.next_instruction == 0x7220);
    setup = {"colony-release-detached", true, {}};
    put(0x2f36, 0); put(0x0b76, 0);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_colony_panel_release(*game, memory, prior, std::nullopt).accepted);
}

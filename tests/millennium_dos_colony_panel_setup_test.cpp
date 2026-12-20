#include "engine/millennium_dos_colony_panel_setup.hpp"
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
    NativeRuntimeEffectBatch setup{"colony-setup-test", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned at = 0x71ca; at < 0x7221; ++at) put(at, (*game)[at - 0x100U]);
    put(0x6f98, 0x21); put(0x6f99, 0x72); put(0x6e98, 1); put(0xda26, 4);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint seq;
    seq.generation = 1; seq.game_segment = cs; seq.eon_owned = true; seq.map_navigation = true;
    seq.cx = 0x71ca; seq.ax = 0x18; seq.next_instruction = 0x71ef; seq.next_target = 0x4d2c;
    assert(!advance_millennium_dos_colony_panel_setup(*game, memory, seq, 0x4d36, 0x71ef).accepted);
    auto step = advance_millennium_dos_colony_panel_setup(*game, memory, seq, 0x4d2c, 0x71ef);
    assert(step.accepted && step.checkpoint.next_instruction == 0x71f5 && step.effects.effects.empty());
    seq = step.checkpoint;
    step = advance_millennium_dos_colony_panel_setup(*game, memory, seq, 0x4d36, 0x71f5);
    assert(step.accepted && step.checkpoint.next_target == 0x72b5);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x6e95) == 3);
    assert(memory.read_dos_owned_byte(cs, 0x6e93) == 0xff);
    for (unsigned i = 0; i < 3; ++i) {
        const auto value = static_cast<std::uint16_t>(0x1384U + 0xc0U * i);
        assert(memory.read_dos_owned_byte(cs, 0x6e99 + 2U * i) == static_cast<std::uint8_t>(value));
        assert(memory.read_dos_owned_byte(cs, 0x6e9a + 2U * i) == static_cast<std::uint8_t>(value >> 8U));
    }
    seq = step.checkpoint;
    step = advance_millennium_dos_colony_panel_setup(*game, memory, seq, 0x72b5, 0x7218);
    assert(step.accepted && memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda1e) == 8);
    seq = step.checkpoint;
    step = advance_millennium_dos_colony_panel_setup(*game, memory, seq, 0x0b76, 0x7220);
    assert(step.accepted && step.checkpoint.next_instruction == 0x76e9);
    setup = {"colony-setup-detached", true, {}};
    put(0x6f98, 0); assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_colony_panel_setup(*game, memory, seq, 0x0b76, 0x7220).accepted);
}

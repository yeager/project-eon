#include "engine/millennium_dos_colony_panel_prefix.hpp"
#include "engine/millennium_dos_native_process.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>
#include <tuple>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"colony-prefix-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned at = 0x71ca; at < 0x71ef; ++at) put(at, (*game)[at - 0x100U]);
    put(0x75aa, 0xca); put(0x75ab, 0x71);
    put(0x6f98, 0); put(0x6f99, 0); put(0x6e98, 0); put(0xda26, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint caller;
    caller.generation = 1; caller.game_segment = cs; caller.eon_owned = true;
    caller.cx = 0x71ca; caller.next_instruction = 0x76e8; caller.next_target = 0x71ca;
    const auto wait = advance_millennium_dos_colony_panel_prefix(*game, memory, caller);
    assert(wait.accepted && wait.checkpoint.map_navigation && wait.checkpoint.next_instruction == 0x71d9);
    const auto held = advance_millennium_dos_colony_panel_prefix(*game, memory, wait.checkpoint, 1);
    assert(held.accepted && held.checkpoint.next_instruction == 0x71d9);
    const auto released = advance_millennium_dos_colony_panel_prefix(*game, memory, held.checkpoint, 0);
    assert(released.accepted && released.checkpoint.next_instruction == 0x76e9
        && released.checkpoint.next_target == 0x0b76);
    setup = {"colony-prefix-available", true, {}};
    put(0xda26, 2); assert(memory.apply(setup).accepted);
    const auto list = advance_millennium_dos_colony_panel_prefix(*game, memory, caller);
    assert(list.accepted && list.checkpoint.next_instruction == 0x71ef
        && list.checkpoint.next_target == 0x4d2c && list.checkpoint.ax == 0x18);
    assert(is_millennium_dos_colony_panel_transition(caller, wait.checkpoint));
    assert(is_millennium_dos_colony_panel_transition(wait.checkpoint, released.checkpoint));
    assert(is_millennium_dos_colony_panel_transition(caller, list.checkpoint));
    auto prior = list.checkpoint;
    for (const auto& [ip, target, ax] : {std::tuple{0x71f5, 0x4d36, 0x19},
             {0x7218, 0x72b5, 0x19}, {0x7220, 0x0b76, 0x19}, {0x76e9, 0x0b76, 0x19}}) {
        auto next = prior;
        next.next_instruction = static_cast<std::uint16_t>(ip);
        next.next_target = static_cast<std::uint16_t>(target);
        next.ax = static_cast<std::uint16_t>(ax);
        assert(is_millennium_dos_colony_panel_transition(prior, next));
        auto detached = next; ++detached.generation;
        assert(!is_millennium_dos_colony_panel_transition(prior, detached));
        detached = next; detached.map_navigation = false;
        assert(!is_millennium_dos_colony_panel_transition(prior, detached));
        prior = next;
    }
    assert(memory.apply(list.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x6f98) == 0x21
        && memory.read_dos_owned_byte(cs, 0x6f99) == 0x72
        && memory.read_dos_owned_byte(cs, 0x6e98) == 1);
    // The dispatch table is mutable. An empty F2 return uses the saved
    // $76e9 frame, while entry seven now points at $afdd.
    setup={"colony-empty-return",true,{}};
    for (const auto& [start,count] : {std::pair{0xd3d5U,3U},{0x7601U,0x11U},{0x76cfU,0x21U},{0x71efU,0x32U}})
        for(unsigned i=0;i<count;++i) put(start+i,(*game)[start-0x100U+i]);
    put(0xda26,1); put(0xda1e,0); put(0xda3a,0); put(0x75bd,0xdd); put(0x75be,0xaf);
    assert(memory.apply(setup).accepted);
    auto returned=caller;
    returned.map_navigation=true; returned.next_instruction=0x76ef; returned.next_target=0;
    const auto empty=finish_millennium_dos_colony_panel_return(*game,memory,returned);
    assert(empty.accepted && !empty.checkpoint.map_navigation && empty.checkpoint.next_instruction==0xd3d8);
    setup={"colony-empty-detached",true,{}}; put(0xda1e,7); put(0x75bd,0);
    assert(memory.apply(setup).accepted);
    assert(!finish_millennium_dos_colony_panel_return(*game,memory,returned).accepted);
    setup = {"colony-prefix-detached", true, {}};
    put(0x71ca, 0); assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_colony_panel_prefix(*game, memory, caller).accepted);
}

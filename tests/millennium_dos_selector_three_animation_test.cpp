#include "engine/millennium_dos_selector_three_animation.hpp"
#include <cassert>

void test_millennium_dos_selector_three_animation(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"selector-three-source-image", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    assert(game.size() == 54391 && to_hex(sha256(game))
        == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    for (unsigned i = 0; i < 65536; ++i)
        put(i, i >= 0x100 && i - 0x100 < game.size() ? game[i - 0x100] : 0);
    assert(memory.apply(setup).accepted);
    setup = {"selector-three-input", true, {}}; put(0xda1d, 3);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.status_update_dispatch = true; prior.next_instruction = 0x7be1; prior.next_target = 0x7b86;
    auto invalid = prior; invalid.next_target = 0x7b7f;
    assert(!render_millennium_dos_selector_three_animation(game, invalid, memory).accepted);
    const auto animation = render_millennium_dos_selector_three_animation(game, prior, memory);
    assert(animation.accepted && animation.memory && animation.checkpoint.next_instruction == 0x7b89
        && animation.checkpoint.next_target == 0x6bc2);
    assert(animation.memory->revision() > memory.revision() + 700);
    setup = {"selector-three-corrupt-code", true, {}};
    put(0x61ae, static_cast<std::uint8_t>(game[0x60ae] ^ 1U));
    assert(memory.apply(setup).accepted);
    assert(!render_millennium_dos_selector_three_animation(game, prior, memory).accepted);
}

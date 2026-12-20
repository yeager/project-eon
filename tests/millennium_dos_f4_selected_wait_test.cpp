#include "engine/millennium_dos_f4_selected_wait.hpp"

#include <cassert>

void test_millennium_dos_f4_selected_wait(std::span<const std::uint8_t> game) {
    using namespace eon;
    using Stage = MillenniumDosF4SelectedWaitStage;
    constexpr std::uint16_t segment = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f4-selected-wait-source", true, {}};
    const auto put = [&](std::uint16_t at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xbaa5U, 15U}, {0x0b9dU, 0x3aU}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(0xda13, 7); put(0xda1e, 9); put(0x07f9, 0); put(0x07d9, 1);
    put(0x2f36, 0); put(0x2f23, 0);
    assert(memory.apply(setup).accepted);
    const auto poll = [&](Stage stage, std::uint16_t ip, std::uint16_t target, std::uint16_t buttons) {
        return poll_millennium_dos_f4_selected_wait(game, memory, segment, ip, target, stage,
            MillenniumDosMouseState{160, 72, buttons});
    };
    auto result = poll(Stage::release_before_press, 0xbaa5, 0x0b9d, 1);
    assert(result.accepted && result.stage == Stage::release_before_press && result.instruction == 0xbaa5);
    result = poll(result.stage, 0xbaa5, 0x0b9d, 0);
    assert(result.accepted && result.stage == Stage::press);
    result = poll(result.stage, 0xbaa5, 0x0b9d, 0);
    assert(result.accepted && result.stage == Stage::press && result.instruction == 0xbaa5);
    result = poll(result.stage, 0xbaa5, 0x0b9d, 1);
    assert(result.accepted && result.stage == Stage::release_after_restore
        && result.instruction == 0xbaa8 && result.target == 0x4bf7);
    assert(!poll(result.stage, 0xbaa8, 0x4bf7, 1).accepted);
    result = poll(result.stage, 0xbaab, 0x0b76, 1);
    assert(result.accepted && result.stage == Stage::release_after_restore);
    result = poll(result.stage, 0xbaab, 0x0b76, 0);
    assert(result.accepted && result.stage == Stage::reopen && result.instruction == 0xbaae && result.target == 0xba5e);
    setup = {"test-f4-selected-wait-keyboard", true, {}};
    put(0x07f9, 1); put(0x2f23, 1);
    assert(memory.apply(setup).accepted);
    assert(poll(Stage::release_before_press, 0xbaa5, 0x0b9d, 0).stage == Stage::release_before_press);
    setup = {"test-f4-selected-wait-keyboard-release", true, {}}; put(0x2f23, 0);
    assert(memory.apply(setup).accepted);
    assert(poll(Stage::release_before_press, 0xbaa5, 0x0b9d, 0).stage == Stage::press);
    setup = {"test-f4-selected-wait-keyboard-press", true, {}}; put(0x2f36, 1);
    assert(memory.apply(setup).accepted);
    assert(poll(Stage::press, 0xbaa5, 0x0b9d, 0).instruction == 0xbaa8);
    assert(poll(Stage::release_after_restore, 0xbaab, 0x0b76, 0).instruction == 0xbaab);
}

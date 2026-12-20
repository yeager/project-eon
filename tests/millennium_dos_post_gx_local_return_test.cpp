#include "engine/millennium_dos_post_gx_local_return_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_caller_return_eon.hpp"

#include <cassert>
#include <utility>

void test_millennium_dos_post_gx_local_return(const std::span<const std::uint8_t> game) {
    using namespace eon;
    MillenniumDosPostGxFinalVideoReturnCheckpoint previous;
    previous.generation = 1; previous.game_segment = 0x4000;
    previous.driver_segment = 0x5000; previous.returned_ax = 0x34;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-local-return", true, {}};
    const auto put = [&](const std::uint16_t offset, const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0xd3a0, 9}, std::pair{0x5b1f, 0x75},
        std::pair{0xd515, 0x16}, std::pair{0xd52b, 10}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[static_cast<std::size_t>(address - 0x100 + i)]);
    put(0x4109, 1); put(0x410a, 0); put(0x55ac, 1); put(0x55ad, 0);
    put(0xd513, 0); put(0xd514, 0x40);
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxLocalReturnEon::execute(game, previous, memory);
    assert(result.accepted && result.checkpoint.ax == 0x34 && result.checkpoint.return_address == 0xd3a6
        && result.checkpoint.next_call == 0xd3a6 && result.checkpoint.next_target == 0x6178);
    previous.next_address = 0xd52c;
    assert(!MillenniumDosPostGxLocalReturnEon::execute(game, previous, memory).accepted);

    batch = {"test-mcga-startup-caller", true, {}};
    // The local-return fixture ends at $5b93. The MCGA caller window
    // also includes $5b94, so admit that final source byte explicitly.
    put(0x5b94, game[0x5a94]);
    for (unsigned i = 0; i < 0x24; ++i)
        put(static_cast<std::uint16_t>(0xd515U + i), game[0xd415U + i]);
    for (unsigned i = 0; i < 9; ++i)
        put(static_cast<std::uint16_t>(0xd3a0U + i), game[0xd2a0U + i]);
    assert(memory.apply(batch).accepted);
    const auto frame = MillenniumDosPostGxMcgaStartupCallerFrame::enter(
        game, 1, previous.game_segment, memory);
    MillenniumDosPostGxEgaReturnCheckpoint comparison;
    comparison.generation = 1; comparison.game_segment = previous.game_segment;
    comparison.ax = 1; comparison.value_changed = true; comparison.next_instruction = 0xd52c;
    MillenniumDosPostGxMcgaInterruptReturn interrupt;
    interrupt.checkpoint.generation = 1; interrupt.checkpoint.game_segment = previous.game_segment;
    interrupt.checkpoint.next_address = 0xd52b;
    interrupt.wrapper_registers_restored = interrupt.flags_restored = true;
    assert(frame.resume(comparison, interrupt) == 0xd3a6);
    comparison.ax = 3;
    bool rejected = false;
    try { static_cast<void>(frame.resume(comparison, interrupt)); }
    catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
}

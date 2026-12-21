#include "engine/millennium_dos_resource_warning.hpp"
#include "engine/millennium_dos_secondary_special_dialog.hpp"

#include <cassert>

void test_millennium_dos_resource_warning(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-resource-warning", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value, std::uint16_t segment) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto put_game = [&](unsigned at, std::uint8_t value) { put(at, value, cs); };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put_game(at, static_cast<std::uint8_t>(value)); put_game(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8233U, 0x3cU}, {0x830fU, 0x2dU},
             {0x76cfU, 0x2aU}, {0x30e7U, 0x10U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U},
             {0x0666U, 0x1bU}, {0x05f7U, 0x1bU}})
        for (unsigned i = 0; i < count; ++i) put_game(start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(i, bank[i], data);
    word(0x0116, data); word(0xda20, 0x12cc); word(0xda2e, 0x11); word(0x75aa, 0x8233);
    word(0x75a6, 0x30e7); put_game(0x75a8, 3); put_game(0x75a9, 0); put_game(0x07d8, 0); put_game(0xda1f, 0);
    put_game(0x12f7, 0); word(0x12de, 10); word(0x12e0, 7); word(0x12f4, 30); word(0x12dc, 100);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.next_instruction = 0x76e8;
    prior.next_target = prior.cx = 0x8233;
    auto warning = prepare_millennium_dos_resource_warning(game, prior, memory);
    assert(warning.accepted && warning.ax == 0x109 && warning.dx == 0x11);
    auto dialog = plan_millennium_dos_secondary_special_dialog(game, bank, memory, cs, data, warning);
    assert(dialog.accepted && dialog.indices == (std::array<std::uint16_t, 4>{0x108, 0x11, 0x109, 0x10f}));
    setup = {"test-resource-warning-population", true, {}};
    word(0x12f4, 0); word(0x12dc, 49); assert(memory.apply(setup).accepted);
    warning = prepare_millennium_dos_resource_warning(game, prior, memory);
    assert(warning.accepted && warning.ax == 0x183);
    dialog = plan_millennium_dos_secondary_special_dialog(game, bank, memory, cs, data, warning);
    assert(dialog.accepted && dialog.indices == (std::array<std::uint16_t, 4>{0x182, 0x11, 0x183, 0x10f}));
    setup = {"test-resource-warning-sufficient", true, {}};
    word(0x12dc, 50); assert(memory.apply(setup).accepted);
    assert(!prepare_millennium_dos_resource_warning(game, prior, memory).accepted);
    prior.secondary_special_active = true; prior.map_navigation = true;
    prior.next_instruction = 0x8338; prior.next_target = 0; prior.dx = 0x109;
    prior.research_secondary_saved_generation = 1; prior.research_secondary_saved_segment = 0x6000;
    prior.research_secondary_saved_sha256 = std::string(64, '0');
    MillenniumDosSecondarySpecialInput input;
    assert(!finish_millennium_dos_resource_warning(game, prior, memory, input));
    input.accepted = input.complete = true;
    const auto next = finish_millennium_dos_resource_warning(game, prior, memory, input);
    assert(next && next->next_instruction == 0x76e9 && next->resource_phase == 5 && next->cx == 0x8180);
    setup = {"test-resource-warning-held", true, {}};
    put_game(0x07f9, 1); put_game(0x2f36, 0); put_game(0x2f23, 1); assert(memory.apply(setup).accepted);
    const auto held = advance_millennium_dos_resource_warning_wait(game, *next, memory, std::nullopt);
    assert(held.accepted && held.checkpoint.resource_phase == 5);
    setup = {"test-resource-warning-released", true, {}};
    put_game(0x2f23, 0); assert(memory.apply(setup).accepted);
    const auto released = advance_millennium_dos_resource_warning_wait(game, *next, memory, std::nullopt);
    assert(released.accepted && released.checkpoint.resource_phase == 4
        && released.checkpoint.next_instruction == 0x76ec && released.checkpoint.next_target == 0x0bdf);
}

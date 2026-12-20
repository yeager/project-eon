#include "engine/millennium_dos_f4_selected_text.hpp"

#include <cassert>

void test_millennium_dos_f4_selected_text_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000, bank_segment = 0x8000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f4-selected-text-plan-source", true, {}};
    const auto put = [&](std::uint16_t seg, std::uint16_t at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, std::uint16_t at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, static_cast<std::uint16_t>(at + 1U), static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0xbb12U, 0x4dU}, {0x05f1U, 0x20U},
             {0x068aU, 0x1cU}, {0x073cU, 0x42U}})
        for (unsigned i = 0; i < count; ++i)
            put(segment, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(bank_segment, static_cast<std::uint16_t>(i), bank[i]);
    word(segment, 0x0116, bank_segment); word(segment, 0xbad7, 8);
    word(segment, 0xbacf, 0x060d); word(segment, 0x5f9a, 0x6000);
    put(segment, 0x6001, 0); put(segment, 0xbada, 1);
    put(segment, 0xda05, 4); put(segment, 0xda13, 7); put(segment, 0xda1e, 9); word(segment, 0xbacd, 0);
    assert(memory.apply(setup).accepted);
    auto plan = plan_millennium_dos_f4_selected_text(game, bank, memory, segment, 0xbb18, 0x05f1);
    assert(plan.accepted && plan.calls[1].index == 0x130 && plan.calls[2].index == 8
        && plan.calls[3].index == 0x13e);
    setup = {"test-f4-selected-text-plan-zero", true, {}}; put(segment, 0xbada, 0);
    assert(memory.apply(setup).accepted);
    plan = plan_millennium_dos_f4_selected_text(game, bank, memory, segment, 0xbb18, 0x05f1);
    assert(plan.accepted && plan.calls[3].index == 0x13d);
    setup = {"test-f4-selected-text-plan-flag", true, {}};
    put(segment, 0xbada, 1); put(segment, 0x6001, 0x40);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_f4_selected_text(game, bank, memory, segment, 0xbb18, 0x05f1).accepted);
}

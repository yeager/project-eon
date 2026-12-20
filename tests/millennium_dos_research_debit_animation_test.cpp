#include "engine/millennium_dos_research_debit_status.hpp"

#include <cassert>

void test_millennium_dos_research_debit_animation(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    constexpr unsigned project = 1U + 4U * 0x1cU;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-animation-fixture", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x8055U, 0x2aU}, {0x7c20U, 0x0cU},
             {0x7d12U, 0x4eU}, {0x7f9bU, 0x15U}, {0x807fU, 0x1bU}, {0x0124U, 13U},
             {0x4bf7U, 0x70U}, {0x863cU, 0x78U}, {0x7bfcU, 2U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, W::byte, game[start - 0x100U + i]);
    for (unsigned i = 0; i < 0x1c; ++i)
        put(0x281cU + 4U * 0x1cU + i, W::byte, game[0x281cU + 4U * 0x1cU + i - 0x100U]);
    put(0x1302, W::word, project); put(0x1306, W::byte, 0);
    put(0xda20, W::word, 0x12cc); put(0xda13, W::byte, 0);
    put(0x07d8, W::byte, 0); put(0x7c65, W::byte, 0);
    put(0x12e5, W::byte, 0); put(0x12f7, W::byte, 0); put(0x1308, W::word, 100);
    put(0x1300, W::word, 0);
    for (unsigned i = 0; i < 16; ++i) put(0x130aU + 2U * i, W::word, 2000);
    assert(memory.apply(setup).accepted);
    const auto debit = debit_millennium_dos_research_resources(game, memory, 1, cs, 0x7c68, 0x8055, 0x0b17);
    assert(debit.accepted);
    assert(!begin_millennium_dos_research_debit_animation(game, memory, 1, cs, debit).accepted);
    assert(memory.apply(debit.effects).accepted);
    auto animation = begin_millennium_dos_research_debit_animation(game, memory, 1, cs, debit);
    assert(animation.accepted && animation.request.target == 0x0666 && animation.request.argument == 0x12c);
    auto wrong = animation.request;
    ++wrong.generation;
    assert(!resume_millennium_dos_research_debit_animation(game, memory, animation, wrong).accepted);
    // Exercise scheduling only. The live host must issue receipts after servicing each call.
    const auto resume = [&] {
        auto next = resume_millennium_dos_research_debit_animation(game, memory, animation, animation.request);
        assert(next.accepted);
        if (!next.effects.effects.empty()) assert(memory.apply(next.effects).accepted);
        animation = std::move(next);
    };
    resume();
    for (unsigned i = 0; i < 90; ++i) {
        assert(animation.request.target == 0x0124 && animation.request.argument == 0x13
            && animation.request.retrace_index == i);
        resume();
    }
    assert(animation.request.target == 0x4bf7 && animation.request.return_instruction == 0x7faf);
    resume();
    assert(memory.read_dos_owned_byte(cs, 0x1300) == 0);
    assert(animation.request.target == 0x863c && animation.request.return_instruction == 0x8092);
    {
        auto alternate = memory;
        NativeRuntimeEffectBatch change{"research-status-alternate", true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1308}, W::word,
            NativeRuntimeByteOrder::little_endian, 2}}};
        assert(alternate.apply(change).accepted);
        auto request = animation;
        request.request.memory_revision = alternate.revision();
        const auto enough = update_millennium_dos_research_debit_status(game, alternate, request);
        assert(enough.accepted && alternate.apply(enough.effects).accepted);
        assert(alternate.read_dos_owned_byte(cs, 0x1300) == 0
            && alternate.read_dos_owned_byte(cs, 0x12e0) == 9);
    }
    const auto status = update_millennium_dos_research_debit_status(game, memory, animation);
    assert(status.accepted && status.next_instruction == 0x8092);
    assert(memory.apply(status.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x1300) == 1
        && memory.read_dos_owned_byte(cs, 0x1301) == 1
        && memory.read_dos_owned_byte(cs, 0x12de) == 10
        && memory.read_dos_owned_byte(cs, 0x12e0) == 7);
    assert(!update_millennium_dos_research_debit_status(game, memory, animation).accepted);
    resume();
    assert(animation.phase == MillenniumDosResearchDebitAnimationPhase::complete
        && animation.next_instruction == 0x809a);
}

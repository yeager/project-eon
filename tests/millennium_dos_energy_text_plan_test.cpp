#include "engine/millennium_dos_energy_text_plan.hpp"

#include <cassert>

void test_millennium_dos_energy_text_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-text-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < 0x90; ++i) put(cs, 0x05f1U + i, game[0x4f1U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(data, i, bank[i]);
    put(cs, 0x0116, 0); put(cs, 0x0117, 0x50); put(cs, 0xda05, 4);
    assert(memory.apply(setup).accepted);
    using K = MillenniumDosEnergyTextKind;
    for (const auto& [index, positions] : {std::pair{0xd1U, 5U}, {0xd2U, 10U}}) {
        const auto plan = plan_millennium_dos_energy_text(game, bank, memory, cs, data,
            static_cast<std::uint16_t>(index));
        assert(plan.accepted && !plan.events.empty());
        unsigned count = 0, repeated = 0, label_glyphs = 0;
        unsigned foreground = 256, background = 256;
        for (const auto& event : plan.events) {
            if (event.kind == K::position) ++count;
            if (event.kind == K::foreground) foreground = event.value;
            if (event.kind == K::background) background = event.value;
            if (event.kind == K::glyph) {
                for (unsigned n = 0; n < millennium_dos_energy_labels.size(); ++n) {
                    const auto& label = millennium_dos_energy_labels[n];
                    if (event.source_offset < label.offset || event.source_offset >= label.offset + label.size) continue;
                    assert(foreground == (n == 3 ? 14U : 15U));
                    assert(background == (n == 3 ? 14U : 0U));
                    ++label_glyphs;
                }
            }
            if (event.source_offset == 0x0dc8 && event.kind == K::glyph) {
                assert(event.value == ' ' && event.repeat_index == repeated);
                ++repeated;
            }
        }
        assert(count == positions && repeated == (index == 0xd1 ? 11U : 0U));
        assert(label_glyphs == (index == 0xd1 ? 33U : 60U));
    }
    assert(!plan_millennium_dos_energy_text(game, bank, memory, cs, data, 0xd0).accepted);
    setup = {"test-energy-text-corrupt", true, {}};
    put(data, 0x0d9d, 0);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_energy_text(game, bank, memory, cs, data, 0xd1).accepted);
}

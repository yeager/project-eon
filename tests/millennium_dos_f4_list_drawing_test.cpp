#include "engine/millennium_dos_f4_list_drawing.hpp"

#include <cassert>

void test_millennium_dos_f4_list_drawing(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f4-draw-source", true, {}};
    const auto put = [&](std::uint16_t offset, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9dd5U, 0xd2U}, {0xba64U, 0x13U},
             {0x2818U, 4U}, {0x97b6U, 12U}, {0x9730U, 8U}, {0x2aa6U, 38U * 0x1cU}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(0xda13, 7);
    assert(memory.apply(setup).accepted);
    const auto prefix = prepare_millennium_dos_f4_list_prefix(game, memory, segment, 0x9dd5, 0xba6c);
    assert(prefix.accepted && memory.apply(prefix.effects).accepted);
    assert(!begin_millennium_dos_f4_list_drawing(game, memory, segment, 0x0666, 0x9e30).accepted);
    auto step = begin_millennium_dos_f4_list_drawing(game, memory, segment, 0x05f7, 0x9e30);
    assert(step.accepted && step.cursor.argument == 0xb8);
    unsigned templates = 0, records = 0;
    for (unsigned i = 0; i < 80 && step.cursor.call != MillenniumDosF4DrawCall::complete; ++i) {
        const auto cursor = step.cursor;
        if (cursor.call == MillenniumDosF4DrawCall::template_stream) {
            assert(cursor.index == templates++);
            const auto lo = memory.read_dos_owned_byte(segment, 0x7c13);
            const auto hi = memory.read_dos_owned_byte(segment, 0x7c14);
            assert(lo == 5U + (cursor.index / 13U) * 10U && hi == 8U + cursor.index % 13U);
        } else if (cursor.call == MillenniumDosF4DrawCall::graphics && cursor.return_instruction == 0x9e7f) {
            assert(cursor.index == records++);
        }
        assert(!advance_millennium_dos_f4_list_drawing(game, memory, cursor, 0, cursor.return_instruction).accepted);
        step = advance_millennium_dos_f4_list_drawing(
            game, memory, cursor, cursor.target, cursor.return_instruction);
        assert(step.accepted);
        if (!step.effects.effects.empty()) assert(memory.apply(step.effects).accepted);
    }
    assert(step.cursor.call == MillenniumDosF4DrawCall::complete && templates == 38 && records == 38);
    assert(memory.read_dos_owned_byte(segment, 0xda1e) == 9);
    assert(memory.read_dos_owned_byte(segment, 0x9726) == 0);
    assert(memory.read_dos_owned_byte(segment, 0x75a9) == 0);
}

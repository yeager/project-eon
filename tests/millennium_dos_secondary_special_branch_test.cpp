#include "engine/millennium_dos_secondary_special_selection.hpp"

#include <cassert>

void test_millennium_dos_secondary_special_branch(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, record = 0x281c + 3 * 0x1c, base = 0x12cc;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-special-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < 0x57; ++i) put(0x9f67 + i, game[0x9e67 + i]);
    put(0xda20, 0xcc); put(0xda21, 0x12);
    put(base + 0x34, 0); put(base + 0x35, 0);
    put(base + 0x36, 3 * 0x1c + 1); put(base + 0x37, 0);
    put(record, 0x12); put(base + 0x1c, 1);
    assert(memory.apply(setup).accepted);
    const auto branch = [&] {
        return branch_millennium_dos_secondary_special(game, memory, 1, cs, 0x9f67, record);
    };
    auto result = branch();
    assert(result.accepted && result.target == 0x830f && result.next_instruction == 0x9fa6);
    assert(result.ax == 0x6f && result.dx == 0x62);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda2e) == 0x62);
    for (unsigned offset : {0x3aU, 0x3cU, 0x3dU}) {
        setup = {"secondary-special-return-byte-" + std::to_string(offset), true, {}};
        put(base + offset, 1);
        assert(memory.apply(setup).accepted);
    }
    assert(!finish_millennium_dos_secondary_special(memory, 1, cs, 0, 0x9fa6).accepted);
    result = finish_millennium_dos_secondary_special(memory, 1, cs, 0x830f, 0x9fa6);
    assert(result.accepted && memory.apply(result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, base + 0x36) == 0);
    setup = {"secondary-special-type-fourteen", true, {}};
    put(base + 0x36, 3 * 0x1c + 1); put(record, 0x14); put(base + 8, 5);
    assert(memory.apply(setup).accepted);
    result = branch(); assert(result.accepted && result.next_instruction == 0x7fcd && !result.target);
    setup = {"secondary-special-threshold", true, {}}; put(base + 8, 6);
    assert(memory.apply(setup).accepted);
    result = branch(); assert(result.accepted && result.ax == 0x5e && result.dx == 0x5f);
    // The completed-list selector installs the same slot before either
    // special branch. A completed progress byte is normalized to zero.
    {
        auto selection_memory = memory;
        setup = {"secondary-special-selection-source", true, {}};
        for (const auto& [start, count] : {std::pair{0x9f17U, 0xb6U}, {0x9cb8U, 0x17U}})
            for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
        const auto word = [&](unsigned at, std::uint16_t value) {
            put(at, static_cast<std::uint8_t>(value)); put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
        };
        word(0x9726, 1); word(0x972a, 0x9a22); word(0x972c, 0x9a22); word(0x972e, 1);
        const auto type = game[0x9cb8U - 0x100U + 0x14U];
        const unsigned selected = 0x281cU + type * 0x1cU;
        put(0x9a22, 0x14); put(selected, 0x14);
        put(selected + 6U, 100); put(selected + 7U, 100); word(selected + 0x1aU, 0x234);
        assert(selection_memory.apply(setup).accepted);
        assert(!select_millennium_dos_secondary_event(game, selection_memory, 1, cs, 0x4bf7, 0x9f1d).accepted);
        const auto selection = select_millennium_dos_secondary_special(game, selection_memory, 1, cs, 0x4bf7, 0x9f1d);
        assert(selection.accepted && selection.project == selected - 0x281cU + 1U);
        assert(selection_memory.apply(selection.effects).accepted);
        assert(selection_memory.read_dos_owned_byte(cs, selected + 6U) == 0);
        assert(selection_memory.read_dos_owned_byte(cs, 0x1302) == selection.project);
        auto selected_branch = branch_millennium_dos_secondary_special(game, selection_memory, 1, cs,
            0x9f67, static_cast<std::uint16_t>(selected));
        assert(selected_branch.accepted && selected_branch.target == 0x830f);
        assert(selection_memory.apply(selected_branch.effects).accepted);
    }
    setup = {"secondary-special-detached-code", true, {}}; put(0x9f67, 0);
    assert(memory.apply(setup).accepted && !branch().accepted);
}

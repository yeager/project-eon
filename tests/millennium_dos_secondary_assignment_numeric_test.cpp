#include "engine/millennium_dos_research_panel_body.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <cassert>

// $80bb's cost and $80c1's insufficient-staff branch choose $128 at
// $811f. A matching receipt must advance to cursor show, while a different
// index must remain detached. The caller services the text before receipt.
void test_millennium_dos_secondary_assignment_numeric(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-staff-status-" + std::to_string(memory.revision()), true, {}};
    for (unsigned i = 0; i < 0x12b; ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x801fU + i}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, game[0x7f1fU + i]});
    for (unsigned i = 0; i < 0xaa; ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x7c68U + i}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, game[0x7b68U + i]});
    for (const auto& [at, value] : {std::pair{0xda20U, 0xccU}, {0xda21U, 0x12U}, {0xda13U, 0U},
             {0x1300U, 1U}, {0x1301U, 7U}, {0x1302U, 0U}, {0x1303U, 0U}, {0x1306U, 0U},
             {0x7bfaU, 0U}, {0x7bfbU, 0U}})
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(value)});
    assert(memory.apply(setup).accepted);
    auto next = advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x811f, 0x128);
    assert(next.accepted && next.target == 0x0b76 && next.return_instruction == 0x8142 && next.argument == 3);
    assert(!advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x811f, 0x123).accepted);
    setup = {"test-active-status", true, {}};
    for (const auto& [at, value] : {std::pair{0x1300U, 0U}, {0x1301U, 0U}, {0x1302U, 1U},
             {0x1306U, 10U}, {0x2822U, 10U}})
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(value)});
    assert(memory.apply(setup).accepted);
    next = advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x8107, 0x120);
    assert(next.accepted && next.target == 0x5a9c && next.return_instruction == 0x810b);
    assert(!advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x8107, 0x129).accepted);
}

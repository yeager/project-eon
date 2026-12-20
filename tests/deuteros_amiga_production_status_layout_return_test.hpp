#pragma once

#include "engine/deuteros_amiga_production_status_layout_return_eon.hpp"
#include "deuteros_amiga_production_status_empty_render_test.hpp"
#include <cassert>
#include <iostream>

inline void test_deuteros_amiga_production_status_layout_return_live(
    const eon::DeuterosAmigaProductionStatusLayoutReturnEon& result,
    const eon::NativeRuntimeMemoryCheckpoint& memory) {
    using namespace eon;
    assert(result.accepted && result.eon_applied && !result.original_execution_observed);
    std::cerr << "Deuteros Production layout status_word=" << result.status_word
        << " stop_before=" << result.stop_before_address << '\n';
    const auto read_cell = [&memory](std::uint32_t address, std::uint32_t count) {
        std::uint32_t value = 0, found = 0;
        for (const auto& cell : memory.initialized_bytes) {
            if (cell.location.address_space != NativeRuntimeAddressSpace::linear || cell.location.offset < address
                || cell.location.offset - address >= count) continue;
            value |= static_cast<std::uint32_t>(cell.value) << ((count - 1U
                - static_cast<std::uint32_t>(cell.location.offset - address)) * 8U);
            ++found;
        }
        if (found != count) throw std::runtime_error("Production layout return live cell is unowned");
        return value;
    };
    const auto language = read_cell(0x1c5da, 2);
    const auto rendered = result.branch == DeuterosAmigaProductionStatusLayoutBranchEon::empty
        ? (language == 0x0c33 ? 8U : 5U) : 0U;
    assert(read_cell(0x1faec, 2) == 0x1f27 && read_cell(0x1f974, 4) == result.cursor + rendered
        && read_cell(0x1f970, 4) == 0x1f8ec && read_cell(0x1f96c, 4) == 0x1f964
        && read_cell(0x19dc6, 2) == result.status_word);
    using Branch = DeuterosAmigaProductionStatusLayoutBranchEon;
    if (!result.status_word) assert(result.branch == Branch::empty && result.stop_before_address == 0x24df4);
    else if (result.status_word & 0x8000U) assert(result.branch == Branch::high_bit && result.stop_before_address == 0x24dc0);
    else assert(result.branch == Branch::indexed && result.stop_before_address == 0x24dd0);
}

// Invoke after the genuine-media wide graphics projection.
inline void test_deuteros_amiga_production_status_layout_return(
    const eon::DeuterosAmigaProductionStatusLayoutGraphicsEon& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    using Branch = DeuterosAmigaProductionStatusLayoutBranchEon;
    auto memory = live;
    const auto before = memory.checksum();
    auto invalid = previous;
    invalid.stop_before_address = 0;
    assert(!advance_deuteros_amiga_production_status_layout_return(invalid, graphics, memory).accepted);
    assert(memory.checksum() == before);
    auto damaged = memory;
    const auto opcode = read(damaged, 0x24d9e, 1);
    if (!opcode) throw std::runtime_error("Production layout return caller is unowned");
    const auto changed = damaged.apply({"test-production-layout-return-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x24d9e}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *opcode ^ 1U}}});
    if (!changed.accepted) throw std::runtime_error(changed.error);
    const auto damaged_before = damaged.checksum();
    assert(!advance_deuteros_amiga_production_status_layout_return(previous, graphics, damaged).accepted);
    assert(damaged.checksum() == damaged_before);
    const auto word = read(memory, 0x19dc6, 2);
    if (!word) throw std::runtime_error("Production layout return status is unowned");
    const auto result = advance_deuteros_amiga_production_status_layout_return(previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Production layout return fixture: " + result.error);
    assert(result.eon_applied && !result.original_execution_observed && result.status_word == *word
        && result.cursor == graphics.display_base + 0x187f && read(memory, 0x1faec, 2) == 0x1f27
        && read(memory, 0x1f974, 4) == result.cursor && read(memory, 0x1f970, 4) == 0x1f8ec
        && read(memory, 0x1f96c, 4) == 0x1f964);
    if (!*word) assert(result.branch == Branch::empty && result.stop_before_address == 0x24df4);
    else if (*word & 0x8000U) assert(result.branch == Branch::high_bit && result.stop_before_address == 0x24dc0);
    else {
        const auto displacement = static_cast<std::uint16_t>((*word - 1U) * 8U);
        assert(result.branch == Branch::indexed && result.stop_before_address == 0x24dd0
            && result.descriptor == (displacement & 0x8000U
                ? 0x197c2U - (0x10000U - displacement) : 0x197c2U + displacement));
    }
    test_deuteros_amiga_production_status_empty_render(result, graphics, memory);
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_layout_return(previous, graphics, memory).accepted);
    assert(memory.checksum() == after && live.checksum() == before);
}

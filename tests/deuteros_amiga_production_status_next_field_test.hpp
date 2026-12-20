#pragma once

#include "engine/deuteros_amiga_production_status_next_field_eon.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_next_field(
    const eon::DeuterosAmigaProductionStatusPositionReturnEon& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    const auto value = read(memory, 0x19dc9, 1);
    if (!value) throw std::runtime_error("Production next field value is unowned");
    const auto index = 0x100U + *value;
    const auto word = read(memory, 0x1c482U + index * 2U, 2);
    if (!word) throw std::runtime_error("Production next field table is unowned");
    const auto displacement = *word & 0x8000U ? static_cast<std::int32_t>(*word) - 0x10000
                                               : static_cast<std::int32_t>(*word);
    const auto field = advance_deuteros_amiga_production_status_next_field(previous, graphics, memory);
    if (!field.accepted) throw std::runtime_error("Production next field fixture: " + field.error);
    assert(field.eon_resolved && !field.original_execution_observed && field.table_index == index
        && static_cast<std::int64_t>(field.stream) == 0x1c482LL + displacement
        && field.stop_before_address == 0x24cf6 && memory.checksum() == checksum);
    auto invalid = previous;
    invalid.stop_before_address = 0;
    assert(!advance_deuteros_amiga_production_status_next_field(invalid, graphics, memory).accepted
        && memory.checksum() == checksum);
    auto damaged = memory;
    const auto code = damaged.read_linear_range(0x24cec, 1);
    if (!code) throw std::runtime_error("Production next field caller is unowned");
    assert(damaged.apply({"test-production-next-field-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x24cec}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*code)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_status_next_field(previous, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
}

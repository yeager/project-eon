#pragma once

#include "engine/deuteros_amiga_production_status_control_eon.hpp"
#include "deuteros_amiga_production_status_glyph_test.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_control(
    const eon::DeuterosAmigaProductionStatusFieldEon& field,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto checksum = memory.checksum();
    auto invalid = field;
    invalid.table_index = 0;
    assert(!advance_deuteros_amiga_production_status_control(invalid, graphics, memory).accepted
        && memory.checksum() == checksum);
    if (field.table_index != 0x79) {
        assert(!advance_deuteros_amiga_production_status_control(field, graphics, memory).accepted
            && memory.checksum() == checksum);
        return;
    }
    const auto bytes = memory.read_linear_range(field.stream, 8);
    if (!bytes) throw std::runtime_error("Production status controls are unowned");
    const auto control = advance_deuteros_amiga_production_status_control(field, graphics, memory);
    if (!control.accepted) throw std::runtime_error("Production status control fixture: " + control.error);
    const auto offset = std::min<std::uint32_t>((*bytes)[6], 0x30U) * 0xa0U + (*bytes)[5];
    assert(control.eon_applied && !control.original_execution_observed && control.stream_next == field.stream + 7U
        && control.stop_before_address == 0x1fa08 && control.cursor == graphics.display_base + offset
        && read(memory, 0x1f974, 4) == control.cursor && read(memory, 0x1f98c, 1) == 0
        && read(memory, 0x1f96c, 4) == 0x1f8ecU + ((*bytes)[1] & 15U) * 8U
        && read(memory, 0x1f970, 4) == 0x1f8ecU + ((*bytes)[3] & 15U) * 8U);
    const auto before_replay = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_control(field, graphics, memory).accepted
        && memory.checksum() == before_replay);
    test_deuteros_amiga_production_status_glyph(control, graphics, memory);
}

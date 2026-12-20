#pragma once

#include "engine/deuteros_amiga_production_status_position_return_eon.hpp"
#include "deuteros_amiga_production_status_next_field_test.hpp"
#include "deuteros_amiga_production_status_known_text_test.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_position_return(
    const eon::DeuterosAmigaProductionStatusSpacingEon& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto checksum = memory.checksum();
    auto invalid = previous;
    invalid.stream_next++;
    assert(!advance_deuteros_amiga_production_status_position_return(invalid, graphics, memory).accepted
        && memory.checksum() == checksum);
    const auto bytes = memory.read_linear_range(0x1ce35, 4);
    const auto pixel = memory.read_linear_range(previous.cursor_after, 1);
    if (!bytes || !pixel) throw std::runtime_error("Production position return fixture is unowned");
    const auto position = advance_deuteros_amiga_production_status_position_return(previous, graphics, memory);
    if (!position.accepted) throw std::runtime_error("Production position return fixture: " + position.error);
    const auto offset = std::min<std::uint32_t>((*bytes)[2], 0x30U) * 0xa0U + (*bytes)[1];
    assert(position.eon_applied && !position.original_execution_observed && position.stream_next == 0x1ce39
        && position.stop_before_address == 0x24cec && position.cursor == graphics.display_base + offset
        && read(memory, 0x1f974, 4) == position.cursor
        && memory.read_linear_range(previous.cursor_after, 1) == pixel);
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_position_return(previous, graphics, memory).accepted
        && memory.checksum() == after);
    test_deuteros_amiga_production_status_next_field(position, graphics, memory);
    const auto field = advance_deuteros_amiga_production_status_next_field(position, graphics, memory);
    test_deuteros_amiga_production_status_known_text(field, position, graphics, memory);
}

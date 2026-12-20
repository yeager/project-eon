#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace eon {

enum class DeuterosAmigaProductionStatusBoundaryEon {
    pending_panel, high_palette, first_color, numeric_caller
};

struct DeuterosAmigaProductionStatusPrefixEon {
    bool accepted = false, eon_resolved = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, status_pointer = 0, record = 0;
    std::uint16_t coordinate = 0, record_index = 0;
    std::uint8_t color_command = 0;
    DeuterosAmigaProductionStatusBoundaryEon boundary = DeuterosAmigaProductionStatusBoundaryEon::pending_panel;
};

struct DeuterosAmigaProductionStatusRenderEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t cursor = 0, cursor_after = 0, foreground = 0, stop_before_address = 0;
};

struct DeuterosAmigaProductionStatusReturnEon {
    bool accepted = false, eon_resolved = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t rendered_records = 0, last_cursor_after = 0, stop_before_address = 0;
};

struct DeuterosAmigaProductionStatusFieldEon {
    bool accepted = false, eon_resolved = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t record = 0, value = 0, table_index = 0, stream = 0, stop_before_address = 0;
};

struct DeuterosAmigaProductionStatusControlEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stream_next = 0, cursor = 0, foreground = 0, background = 0, stop_before_address = 0;
};

struct DeuterosAmigaProductionStatusGlyphEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stream_next = 0, cursor_after = 0, stop_before_address = 0;
};

struct DeuterosAmigaProductionStatusSpacingEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t glyph_count = 0, stream_next = 0, cursor_after = 0, stop_before_address = 0;
};

struct DeuterosAmigaProductionStatusPositionReturnEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t cursor = 0, stream_next = 0, stop_before_address = 0;
};

struct DeuterosAmigaProductionStatusNextFieldEon {
    bool accepted = false, eon_resolved = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t table_index = 0, stream = 0, stop_before_address = 0;
};

struct DeuterosAmigaProductionStatusKnownTextEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error, text_key;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t source_offset = 0, source_size = 0, cursor_after = 0, stop_before_address = 0;
    std::uint32_t d0 = 0, d1 = 0, call_target = 0;
};

struct DeuterosAmigaProductionStatusLayoutEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t status_pointer = 0, progress = 0, descriptor = 0;
    std::uint32_t d0 = 0, d1 = 0, d2_low = 0, a4 = 0, stop_before_address = 0;
};

struct DeuterosAmigaProductionStatusLayoutGraphicsEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t source = 0, source_end = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
};

enum class DeuterosAmigaProductionStatusLayoutBranchEon { empty, high_bit, indexed };

struct DeuterosAmigaProductionStatusLayoutReturnEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t cursor = 0, status_word = 0, descriptor = 0, stop_before_address = 0;
    DeuterosAmigaProductionStatusLayoutBranchEon branch = DeuterosAmigaProductionStatusLayoutBranchEon::empty;
};

} // namespace eon

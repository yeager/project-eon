#pragma once

#include "engine/deuteros_amiga_production_status_known_text_eon.hpp"
#include "deuteros_amiga_production_status_graphics_test.hpp"
#include "deuteros_amiga_production_status_layout_test.hpp"
#include <cassert>

// Exercise the initial zero branch on a private copy of the live fixture.
// Only the status byte is controlled. The live language and its source stay intact.
inline void test_deuteros_amiga_production_status_initial_empty_text(
    const eon::DeuterosAmigaProductionStatusPrefixEon& prefix,
    const eon::DeuterosAmigaProductionStatusReturnEon& status,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto checksum = memory.checksum();
    if (!read(memory, 0x19dc9, 1) || !read(memory, 0x1c5da, 2))
        throw std::runtime_error("Production initial empty fixture state is unowned");
    const auto setup = memory.apply({"test-production-initial-empty-branch", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dc9}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!setup.accepted) throw std::runtime_error("Production initial empty fixture setup failed: " + setup.error);
    const auto field = advance_deuteros_amiga_production_status_field(prefix, status, graphics, memory);
    if (!field.accepted) throw std::runtime_error("Production initial empty field: " + field.error);
    const auto language = read(memory, 0x1c5da, 2);
    const bool english = language == 0x0c33;
    const bool french = language == 0x0d0c;
    const bool german = language == 0x0d22;
    assert((english || french || german) && field.value == 0 && field.table_index == 0x100
        && field.stream == (english ? 0x1d78aU : french ? 0x1d899U : 0x1d8e5U)
        && field.stop_before_address == 0x24cf6);
    const auto before = memory.checksum();
    auto invalid_field = field;
    invalid_field.record++;
    assert(!advance_deuteros_amiga_production_status_initial_empty_text(invalid_field, status, graphics, memory).accepted
        && memory.checksum() == before);
    auto invalid_status = status;
    invalid_status.host_event_count++;
    assert(!advance_deuteros_amiga_production_status_initial_empty_text(field, invalid_status, graphics, memory).accepted
        && memory.checksum() == before);
    auto corrupted = memory;
    const auto first = read(corrupted, field.stream, 1);
    if (!first) throw std::runtime_error("Production initial empty source is unowned");
    const auto damaged = corrupted.apply({"test-production-empty-corrupt-source", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, field.stream}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *first ^ 1U}}});
    if (!damaged.accepted) throw std::runtime_error("Production initial empty corruption failed");
    const auto corrupted_checksum = corrupted.checksum();
    assert(!advance_deuteros_amiga_production_status_initial_empty_text(field, status, graphics, corrupted).accepted
        && corrupted.checksum() == corrupted_checksum);
    auto invalid_palette = memory;
    const auto palette_setup = invalid_palette.apply({"test-production-empty-invalid-palette", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, MemoryTransferElementWidth::longword,
        NativeRuntimeByteOrder::big_endian, 0xdeadbeefU}}});
    if (!palette_setup.accepted) throw std::runtime_error("Production invalid palette setup failed");
    const auto invalid_palette_checksum = invalid_palette.checksum();
    assert(!advance_deuteros_amiga_production_status_initial_empty_text(field, status, graphics, invalid_palette).accepted
        && invalid_palette.checksum() == invalid_palette_checksum);
    const bool background_missing = !read(memory, 0x1f970, 4);
    auto direct = memory;
    const DeuterosAmigaProductionStatusNextFieldEon resolved{true, true, false, {}, field.generation,
        field.selection_sequence, field.host_event_count, field.table_index, field.stream, field.stop_before_address};
    const auto expected = advance_deuteros_amiga_production_status_known_text(resolved, status, graphics, direct);
    const auto actual = advance_deuteros_amiga_production_status_initial_empty_text(field, status, graphics, memory);
    if (!actual.accepted || !expected.accepted)
        throw std::runtime_error("Production initial empty fixture: " + actual.error + " / " + expected.error);
    assert(actual.eon_rendered && !actual.original_execution_observed
        && actual.text_key == (english ? "deuteros.amiga.production.status-empty"
            : french ? "deuteros.amiga.production.status-empty-french" : "deuteros.amiga.production.status-empty-german")
        && actual.source_offset == (english ? 0x7878aU : french ? 0x14817U : 0x170e3U)
        && actual.source_size == (english ? 5U : 4U)
        && actual.cursor_after == status.last_cursor_after + actual.source_size
        && actual.stop_before_address == 0x24d06 && actual.d0 == 0 && actual.d1 == 0x0881
        && actual.call_target == 0x41966 && memory.checksum() == direct.checksum() && live.checksum() == checksum);
    if (background_missing) assert(read(memory, 0x1f970, 4) == 0x1f8ec);
    test_deuteros_amiga_production_status_graphics(actual, graphics, memory);
    auto layout_memory = memory;
    const auto drawn = advance_deuteros_amiga_production_status_graphics(actual, graphics, layout_memory);
    if (!drawn.accepted) throw std::runtime_error("Production layout graphics fixture: " + drawn.error);
    test_deuteros_amiga_production_status_layout(actual, drawn, graphics, layout_memory);
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_initial_empty_text(field, status, graphics, memory).accepted
        && memory.checksum() == after);
}

inline void test_deuteros_amiga_production_status_empty_text(
    const eon::DeuterosAmigaProductionStatusNextFieldEon& field,
    const eon::DeuterosAmigaProductionStatusReturnEon& status,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto checksum = memory.checksum();
    auto invalid = status;
    invalid.stop_before_address = 0;
    assert(!advance_deuteros_amiga_production_status_known_text(field, invalid, graphics, memory).accepted
        && memory.checksum() == checksum);
    if (field.table_index != 0x100 || read(memory, 0x1c5da, 2) != 0x0c33) {
        assert(!advance_deuteros_amiga_production_status_known_text(field, status, graphics, memory).accepted
            && memory.checksum() == checksum);
        return;
    }
    const auto text = memory.read_linear_range(field.stream, 5), font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg_address = read(memory, 0x1f96c, 4), bg_address = read(memory, 0x1f970, 4);
    if (!text || !font || !fg_address || !bg_address) throw std::runtime_error("Production empty text fixture is unowned");
    const auto fg = memory.read_linear_range(*fg_address, 8), bg = memory.read_linear_range(*bg_address, 8);
    if (!fg || !bg) throw std::runtime_error("Production empty text palette is unowned");
    const auto result = advance_deuteros_amiga_production_status_known_text(field, status, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Production empty text fixture: " + result.error);
    assert(result.eon_rendered && !result.original_execution_observed
        && result.text_key == "deuteros.amiga.production.status-empty" && result.source_offset == 0x7878a
        && result.source_size == 5 && result.cursor_after == status.last_cursor_after + 5U
        && result.stop_before_address == 0x24d06 && result.d0 == 0 && result.d1 == 0x0881
        && result.call_target == 0x41966 && read(memory, 0x1f974, 4) == result.cursor_after);
    for (std::uint32_t column = 0; column < 5; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto pixel = read(memory, status.last_cursor_after + column + row * 0x28U + plane * 0x1f40U, 1);
                const auto bits = (*font)[((*text)[column] - 0x20U) * 8U + row];
                const auto expected = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                assert(pixel && *pixel == static_cast<std::uint32_t>(expected));
            }
}

inline void test_deuteros_amiga_production_status_known_text(
    const eon::DeuterosAmigaProductionStatusNextFieldEon& field,
    const eon::DeuterosAmigaProductionStatusPositionReturnEon& position,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto checksum = memory.checksum();
    auto invalid = field;
    invalid.table_index = 0;
    assert(!advance_deuteros_amiga_production_status_known_text(invalid, position, graphics, memory).accepted
        && memory.checksum() == checksum);
    if (field.table_index != 0x101 || read(memory, 0x1c5da, 2) != 0x0c33) {
        assert(!advance_deuteros_amiga_production_status_known_text(field, position, graphics, memory).accepted
            && memory.checksum() == checksum);
        return;
    }
    const auto text = memory.read_linear_range(field.stream, 7);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f93c, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    if (!text || !font || !fg || !bg) throw std::runtime_error("Production known text fixture is unowned");
    const auto result = advance_deuteros_amiga_production_status_known_text(field, position, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Production known text fixture: " + result.error);
    assert(result.eon_rendered && !result.original_execution_observed
        && result.text_key == "deuteros.amiga.production.status-unknown" && result.source_offset == 0x78790
        && result.source_size == 7 && result.stop_before_address == 0x24d06
        && result.d0 == 1 && result.d1 == 0x0881 && result.call_target == 0x41966
        && result.cursor_after == position.cursor + 7U && read(memory, 0x1f974, 4) == result.cursor_after);
    for (std::uint32_t column = 0; column < 7; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto pixel = read(memory, position.cursor + column + row * 0x28U + plane * 0x1f40U, 1);
                const auto bits = (*font)[((*text)[column] - 0x20U) * 8U + row];
                const auto expected = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                assert(pixel && *pixel == static_cast<std::uint32_t>(expected));
            }
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_known_text(field, position, graphics, memory).accepted
        && memory.checksum() == after);
}

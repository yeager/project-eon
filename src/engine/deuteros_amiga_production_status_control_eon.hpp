#pragma once

#include "engine/deuteros_amiga_production_status_field_eon.hpp"
#include <algorithm>

namespace eon {

// The $79 stream starts with colour, background and position controls.
// Apply those controls only, stopping before the first printable byte.
[[nodiscard]] inline DeuterosAmigaProductionStatusControlEon
advance_deuteros_amiga_production_status_control(const DeuterosAmigaProductionStatusFieldEon& field,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusControlEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto language = read(memory, 0x1c5da, 2);
    const std::uint32_t stream_address = language == 0x0d22 ? 0x1cee9U : 0x1ce24U;
    if (!field.accepted || !field.eon_resolved || field.original_execution_observed
        || !field.generation || field.generation != graphics.generation || !field.selection_sequence
        || !field.host_event_count || field.record != 0x19dc6 || !field.value || field.value > 255U
        || (language != 0x0c33 && language != 0x0d22)
        || field.table_index != 0x79 || field.stream != stream_address || field.stop_before_address != 0x24ce6
        || read(memory, 0x19d1e, 4) != field.record || read(memory, field.record + 3U, 1) != field.value
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x1f98e, 1) != 0 || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x24cda, 0x32, "bf4749ba4f02f98d5845e897cbccf3b015886d05cdce7354d79aecd39972c5df")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, field.stream, 7, "aec60e0a73f2ac2ea301311c900bfd274c456e00646996d29c779fe1d6ee50b7"))
        return reject("Deuteros Production status control lacks its owned caller, stream or display");
    const auto table_word = read(memory, 0x1c482U + field.table_index * 2U, 2);
    if (!table_word || static_cast<std::int64_t>(0x1c482) + (*table_word & 0x8000U
            ? static_cast<std::int32_t>(*table_word) - 0x10000 : static_cast<std::int32_t>(*table_word)) != field.stream)
        return reject("Deuteros Production status control table changed");
    const auto bytes = memory.read_linear_range(field.stream, 8);
    if (!bytes || (*bytes)[0] != 0x10 || (*bytes)[2] != 0x11 || (*bytes)[4] != 0x16
        || (*bytes)[7] < 0x20U)
        return reject("Deuteros Production status control sequence differs");
    const auto foreground = 0x1f8ecU + ((*bytes)[1] & 15U) * 8U;
    const auto background = 0x1f8ecU + ((*bytes)[3] & 15U) * 8U;
    const auto offset = std::min<std::uint32_t>((*bytes)[6], 0x30U) * 0xa0U + (*bytes)[5];
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset || offset >= 0x1f40U
        || !memory.read_linear_range(foreground, 8) || !memory.read_linear_range(background, 8))
        return reject("Deuteros Production status control palette or cursor is unowned");
    using Width = MemoryTransferElementWidth;
    NativeRuntimeEffectBatch effects{"deuteros-production-status-control-" + std::to_string(field.generation)
        + "-" + std::to_string(field.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, Width::byte, 0);
    add(0x1f96c, Width::longword, foreground);
    add(0x1f970, Width::longword, background);
    add(0x1f974, Width::longword, cursor);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = field.generation;
    result.selection_sequence = field.selection_sequence;
    result.host_event_count = field.host_event_count;
    result.stream_next = field.stream + 7U;
    result.cursor = cursor;
    result.foreground = foreground;
    result.background = background;
    result.stop_before_address = 0x1fa08;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon

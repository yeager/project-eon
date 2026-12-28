#pragma once

#include "engine/deuteros_amiga_production_status_next_field_eon.hpp"
#include "engine/deuteros_amiga_research_shuttle_names_eon.hpp"

namespace eon {

// Only independently identified status labels are admitted.
// Other table entries remain at the text-service boundary.
[[nodiscard]] inline DeuterosAmigaProductionStatusKnownTextEon
advance_deuteros_amiga_production_status_known_text(const DeuterosAmigaProductionStatusNextFieldEon& field,
    const DeuterosAmigaProductionStatusPositionReturnEon& position,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusKnownTextEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const bool orbital = field.table_index == 0x106 && read(memory, 0x19dc9, 1) == 6;
    const auto project = read(memory, 0x19dc9, 1);
    const bool shuttle = project && (*project == 3 || *project == 4) && field.table_index == 0x100U + *project;
    const bool german = (orbital || shuttle) && read(memory, 0x1c5da, 2) == 0x0d22;
    const auto shuttle_spec = deuteros_research_shuttle_name(project.value_or(3U), german, true);
    const std::uint32_t first_stream = read(memory, 0x1c5da, 2) == 0x0d22 ? 0x1cee9U : 0x1ce24U;
    const auto source = shuttle ? shuttle_spec.address : german ? 0x1d91fU : 0x1d7bbU;
    const auto size = shuttle ? shuttle_spec.size : orbital ? (german ? 10U : 8U) : 7U;
    if (!field.accepted || !field.eon_resolved || field.original_execution_observed
        || !position.accepted || !position.eon_applied || position.original_execution_observed
        || !field.generation || field.generation != graphics.generation || position.generation != field.generation
        || !field.selection_sequence || position.selection_sequence != field.selection_sequence
        || !field.host_event_count || position.host_event_count != field.host_event_count
        || position.stop_before_address != 0x24cec || position.stream_next != first_stream + 21U
        || field.stop_before_address != 0x24cf6
        || !(shuttle ? field.stream == source && (german || read(memory, 0x1c5da, 2) == 0x0c33)
                      : orbital ? field.stream == source && (german || read(memory, 0x1c5da, 2) == 0x0c33)
                      : field.table_index == 0x101 && field.stream == 0x1d790
                        && read(memory, 0x19dc9, 1) == 1 && read(memory, 0x1c5da, 2) == 0x0c33)
        || read(memory, 0x19d1e, 4) != 0x19dc6 || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f974, 4) != position.cursor || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x24cec, 0x10, "b9732d0c39ae4fdb26de311f3ad8032d7dd4860a4b71b30e6c8f49a17c0f07f3")
        || !matches(memory, 0x24cfc, 0x10, "fccda8eb1ae5156ae2f499435f1853bdfc5e67563046a545bd1db260dc95c57b")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !(shuttle ? matches(memory, source, size + 1U, shuttle_spec.hash)
            : orbital ? matches(memory, source, size + 1U, german
                ? "53a2d8e6b5f11ae6450faf0a233374132cb96c462b8fb9f0270b000e6dc7c97f"
                : "6e49bf0b1024edc40db613ec98e769334d45dffc76f8ec3b169a6b3ba0e4731b")
            : matches(memory, 0x1d790, 7, "b764cdc0eab7137467211272fa539f1260d1bf2e71bcf6ff3bdc960f5c16aa14")))
        return reject("Deuteros Production known text lacks its owned English source or caller");
    const auto table_word = read(memory, 0x1c482U + field.table_index * 2U, 2);
    if (!table_word || static_cast<std::int64_t>(0x1c482) + (*table_word & 0x8000U
            ? static_cast<std::int32_t>(*table_word) - 0x10000 : static_cast<std::int32_t>(*table_word)) != field.stream
        || read(memory, field.stream + size, 1) != 0)
        return reject("Deuteros Production known text table or terminator differs");
    const auto foreground_address = read(memory, 0x1f96c, 4), background_address = read(memory, 0x1f970, 4);
    if (!foreground_address || !background_address || *foreground_address != 0x1f93c || *background_address != 0x1f8ec)
        return reject("Deuteros Production known text palette differs");
    const auto foreground = memory.read_linear_range(*foreground_address, 8);
    const auto background = memory.read_linear_range(*background_address, 8);
    const auto text = memory.read_linear_range(field.stream, size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    if (!foreground || !background || !text || !font || position.cursor < graphics.display_base)
        return reject("Deuteros Production known text source or cursor is unowned");
    const auto offset = position.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + size > 0x28U || offset / 0x28U + 8U > 200U)
        return reject("Deuteros Production known text exceeds the display");
    NativeRuntimeEffectBatch effects{"deuteros-production-known-text-" + std::to_string(field.generation)
        + "-" + std::to_string(field.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x1f98c, Width::byte, 0);
    for (std::uint32_t column = 0; column < size; ++column) {
        const auto glyph = (*text)[column];
        if (glyph < 0x20U || glyph >= 0x7fU) return reject("Deuteros Production known text glyph differs");
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = position.cursor + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1))
                    return reject("Deuteros Production known text destination is unowned");
                const auto bits = (*font)[(glyph - 0x20U) * 8U + row];
                const auto pixel = ((*background)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*foreground)[plane * 2U + 1U] & bits);
                add(address, Width::byte, static_cast<std::uint32_t>(pixel));
            }
    }
    add(0x1f974, Width::longword, position.cursor + size);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = field.generation;
    result.selection_sequence = field.selection_sequence;
    result.host_event_count = field.host_event_count;
    result.text_key = shuttle ? shuttle_spec.key : orbital ? (german ? "deuteros.amiga.research.completed-orbital-factory-section-german"
                                       : "deuteros.amiga.research.completed-orbital-factory-section")
                              : "deuteros.amiga.production.status-unknown";
    result.source_offset = shuttle ? (german ? source - 0x6802U : source + 0x5b000U)
        : orbital ? (german ? 0x1711dU : 0x787bbU) : 0x78790U;
    result.source_size = size;
    result.cursor_after = position.cursor + size;
    // The text service returns to $24cfc. The caller then loads the
    // status byte and descriptor before the separate graphics service.
    result.stop_before_address = 0x24d06;
    result.d0 = 1;
    result.d1 = 0x0881;
    result.call_target = 0x41966;
    result.eon_rendered = result.accepted = true;
    return result;
}

// A zero status byte skips $24ce6 entirely and enters $24cf6 with
// the cursor left by the status loop. It has no position-return checkpoint.
[[nodiscard]] inline DeuterosAmigaProductionStatusKnownTextEon
advance_deuteros_amiga_production_status_known_text(const DeuterosAmigaProductionStatusNextFieldEon& field,
    const DeuterosAmigaProductionStatusReturnEon& status,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusKnownTextEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    // The initializer transfers the selected entry while the complete
    // language copy is still owned. The source buffer can later be reused.
    const auto language = read(memory, 0x1c5da, 2);
    const bool english = language == 0x0c33 && field.stream == 0x1d78a;
    const bool french = language == 0x0d0c && field.stream == 0x1d899;
    const bool german = language == 0x0d22 && field.stream == 0x1d8e5;
    const std::uint32_t source = field.stream;
    const std::uint32_t length = english ? 5U : 4U;
    const auto source_hash = english
        ? "c6c094bc0054f9cbe34102ff49f86b3928b5ac09f3d2ac87e170d0500675921f"
        : french ? "b3dfe7b1e9a40a5f5e470b8fb4012af8a43ec8b54c05f69373920cf2643aba42"
                 : "f4e0ac08042c987a9b93827318d8b55f82d604be2d14597c15905aa1e2604d9b";
    if (!field.accepted || !field.eon_resolved || field.original_execution_observed
        || !status.accepted || !status.eon_resolved || status.original_execution_observed
        || !field.generation || field.generation != graphics.generation || status.generation != field.generation
        || !field.selection_sequence || status.selection_sequence != field.selection_sequence
        || !field.host_event_count || status.host_event_count != field.host_event_count
        || status.stop_before_address != 0x24cda || !status.rendered_records
        || field.stop_before_address != 0x24cf6 || field.table_index != 0x100 || !(english || french || german)
        || read(memory, 0x19d1e, 4) != 0x19dc6 || read(memory, 0x19dc9, 1) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f974, 4) != status.last_cursor_after || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Production empty status lacks its owned zero caller state");
    if (!matches(memory, 0x24cda, 0x32, "bf4749ba4f02f98d5845e897cbccf3b015886d05cdce7354d79aecd39972c5df")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return reject("Deuteros Production empty status caller code or font differs");
    if (!matches(memory, source, length, source_hash)) {
        const auto bytes = memory.read_linear_range(source, length);
        result.error = "Deuteros Production empty status selected source differs at "
            + std::to_string(source) + " sha256=" + (bytes ? to_hex(sha256(*bytes)) : "unowned");
        return result;
    }
    const auto word = read(memory, 0x1c482U + 0x100U * 2U, 2);
    if (!word || static_cast<std::int64_t>(0x1c482) + (*word & 0x8000U
            ? static_cast<std::int32_t>(*word) - 0x10000 : static_cast<std::int32_t>(*word)) != field.stream
        || read(memory, source + length, 1) != 0)
        return reject("Deuteros Production empty status table or terminator differs");
    const auto fg_address = read(memory, 0x1f96c, 4);
    const auto owned_bg_address = read(memory, 0x1f970, 4);
    // $1fc56 loads the background pointer unconditionally. The original
    // image initializes $1f970 to $1f8ec (ADF $7a970). The sparse Eon branch
    // may never have admitted this static cell. Restore its original value
    // only when all four bytes are unowned, before applying the glyph.
    bool missing_static_background = !owned_bg_address;
    if (missing_static_background)
        for (std::uint32_t i = 0; i < 4; ++i)
            if (read(memory, 0x1f970U + i, 1))
                return reject("Deuteros Production empty status background is partially owned");
    const std::optional<std::uint32_t> bg_address = owned_bg_address
        ? owned_bg_address : std::optional<std::uint32_t>{0x1f8ecU};
    const auto palette_address = [](std::uint32_t address) {
        return address >= 0x1f8ecU && address <= 0x1f964U && (address - 0x1f8ecU) % 8U == 0;
    };
    if (!fg_address || !bg_address || !palette_address(*fg_address) || !palette_address(*bg_address)) {
        result.error = "Deuteros Production empty status palette differs (foreground="
            + std::to_string(fg_address.value_or(0xffffffffU)) + ", background="
            + std::to_string(bg_address.value_or(0xffffffffU)) + ")";
        return result;
    }
    const auto fg = memory.read_linear_range(*fg_address, 8), bg = memory.read_linear_range(*bg_address, 8);
    const auto text = memory.read_linear_range(source, length), font = memory.read_linear_range(0x1f46e, 0x2f8);
    if (!fg || !bg || !text || !font || status.last_cursor_after < graphics.display_base)
        return reject("Deuteros Production empty status source or cursor is unowned");
    const auto offset = status.last_cursor_after - graphics.display_base;
    // The source glyph service writes linearly across a display-row boundary.
    if (static_cast<std::uint64_t>(offset) + 7U * 0x28U + length > 0x1f40U)
        return reject("Deuteros Production empty status exceeds the display");
    NativeRuntimeEffectBatch effects{"deuteros-production-empty-text-" + std::to_string(field.generation)
        + "-" + std::to_string(field.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    if (missing_static_background) add(0x1f970, Width::longword, *bg_address);
    add(0x1f98c, Width::byte, 0);
    for (std::uint32_t column = 0; column < length; ++column) {
        const auto glyph = (*text)[column];
        if (glyph < 0x20U || glyph >= 0x7fU) return reject("Deuteros Production empty status glyph differs");
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = status.last_cursor_after + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1))
                    return reject("Deuteros Production empty status destination is unowned");
                const auto bits = (*font)[(glyph - 0x20U) * 8U + row];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                add(address, Width::byte, static_cast<std::uint32_t>(pixel));
            }
    }
    add(0x1f974, Width::longword, status.last_cursor_after + length);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = field.generation;
    result.selection_sequence = field.selection_sequence;
    result.host_event_count = field.host_event_count;
    result.text_key = english ? "deuteros.amiga.production.status-empty"
        : french ? "deuteros.amiga.production.status-empty-french" : "deuteros.amiga.production.status-empty-german";
    result.source_offset = english ? 0x7878aU : french ? 0x14817U : 0x170e3U;
    result.source_size = length;
    result.cursor_after = status.last_cursor_after + length;
    result.stop_before_address = 0x24d06;
    result.d0 = 0;
    result.d1 = 0x0881;
    result.call_target = 0x41966;
    result.eon_rendered = result.accepted = true;
    return result;
}

// The first field can take the zero branch directly from $24cda.
[[nodiscard]] inline DeuterosAmigaProductionStatusKnownTextEon
advance_deuteros_amiga_production_status_initial_empty_text(const DeuterosAmigaProductionStatusFieldEon& field,
    const DeuterosAmigaProductionStatusReturnEon& status,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!field.accepted || !field.eon_resolved || field.original_execution_observed
        || field.record != 0x19dc6 || field.value != 0 || field.table_index != 0x100
        || (field.stream != 0x1d78a && field.stream != 0x1d899 && field.stream != 0x1d8e5)
        || field.stop_before_address != 0x24cf6
        || field.generation != status.generation || field.selection_sequence != status.selection_sequence
        || field.host_event_count != status.host_event_count) {
        DeuterosAmigaProductionStatusKnownTextEon result;
        result.error = "Deuteros Production initial empty text lacks its resolved field (record="
            + std::to_string(field.record) + ", value=" + std::to_string(field.value)
            + ", stream=" + std::to_string(field.stream) + ", stop=" + std::to_string(field.stop_before_address)
            + ", generation=" + std::to_string(field.generation) + "/" + std::to_string(status.generation)
            + ", selection=" + std::to_string(field.selection_sequence) + "/" + std::to_string(status.selection_sequence)
            + ", event=" + std::to_string(field.host_event_count) + "/" + std::to_string(status.host_event_count) + ")";
        return result;
    }
    const DeuterosAmigaProductionStatusNextFieldEon resolved{true, true, false, {},
        field.generation, field.selection_sequence, field.host_event_count,
        field.table_index, field.stream, field.stop_before_address};
    return advance_deuteros_amiga_production_status_known_text(resolved, status, graphics, memory);
}

} // namespace eon

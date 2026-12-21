#pragma once

#include "engine/deuteros_amiga_production_status_render_eon.hpp"

namespace eon {

// $24bd4 resumes DBRA after the first glyph. A3 advances only for
// displayed records. D1 survives the colour and glyph services; D0 ends
// with the stream terminator, so a later identity match retains colour 0.
[[nodiscard]] inline DeuterosAmigaProductionStatusReturnEon
advance_deuteros_amiga_production_status_return(const DeuterosAmigaProductionThirdViewEon& previous,
    const DeuterosAmigaProductionStatusPrefixEon& prefix,
    const DeuterosAmigaProductionStatusRenderEon& rendered,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    const DeuterosAmigaProductionOrderReceiptEon* order = nullptr) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto verified = advance_deuteros_amiga_production_status_prefix(previous, graphics, memory, order);
    if (!prefix.accepted || !prefix.eon_resolved || prefix.original_execution_observed
        || !verified.accepted || verified.boundary != DeuterosAmigaProductionStatusBoundaryEon::first_color
        || prefix.boundary != verified.boundary || prefix.stop_before_address != 0x24bc6
        || prefix.generation != verified.generation || prefix.selection_sequence != verified.selection_sequence
        || prefix.host_event_count != verified.host_event_count || prefix.record != verified.record
        || prefix.record_index != verified.record_index || prefix.coordinate != verified.coordinate
        || prefix.color_command != verified.color_command
        || !rendered.accepted || !rendered.eon_rendered || rendered.original_execution_observed
        || rendered.generation != prefix.generation || rendered.selection_sequence != prefix.selection_sequence
        || rendered.host_event_count != prefix.host_event_count || rendered.stop_before_address != 0x24bd4
        || rendered.foreground != 0x1f8ecU + static_cast<std::uint32_t>(prefix.color_command) * 8U
        || read(memory, 0x1f974, 4) != rendered.cursor_after
        || read(memory, 0x1f96c, 4) != rendered.foreground || read(memory, 0x1faec, 2) != prefix.coordinate
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e)
        return reject("Deuteros Production status return lacks its owned first glyph or state");
    const auto first_cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + (prefix.coordinate & 0xffU) * 0xa0U + (prefix.coordinate >> 8U)) & 0xffffU);
    if (rendered.cursor != first_cursor || rendered.cursor_after != first_cursor + 1U
        || !matches(memory, 0x24bd4, 6, "3d02e8dd55eae34769122b55d15b598d996c27d1159fe3c69be1aabb65ef5d97")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x20a8c, 0x1a, "dfa4febd2c08b0a28871e3b013b26831095e50e5540b8c4f00ac9546d99fe7dd")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9f6, 0x0a, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948")
        || !matches(memory, 0x1fa06, 0x22, "5596b80cf922307608f8878ee679a1ba751aaad7635acd433195b00e5069d7bf")
        || !matches(memory, 0x1fabc, 0x0e, "355a2a5ec53d7f369f358bcf76d9e9bb1b406237e3963bfc0bebef3fd6636716")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc9c, 0x6e, "4a9f28164b9d07b6c1b4e273adfa832040c190c3046877b043b2e37bcb391501")
        || !matches(memory, 0x1f646, 8, "658813689a5a70523102ef6936c4ebcf718f24febb44a63afe48d5f5b52ecf2a"))
        return reject("Deuteros Production status return code or cursor differs");
    const auto selected_word = read(memory, 0x19dc6, 2);
    if (!selected_word || (*selected_word & 0x8000U))
        return reject("Deuteros Production status return pointer differs");
    auto next = memory;
    std::uint32_t count = 0, last_cursor = 0;
    bool first_seen = false;
    for (std::uint32_t slot = 0; slot < 32U; ++slot) {
        const auto index = read(next, 0x19e12U + slot * 2U, 2);
        if (!index || *index > 32U) return reject("Deuteros Production remaining status index is unsupported");
        if (!*index) continue;
        const auto record = 0x19e54U + (*index - 1U) * 0x28U;
        const auto progress = read(next, record + 2U, 1);
        if (!progress) return reject("Deuteros Production remaining status progress is unowned");
        if (*progress < 100U) continue;
        const auto identity = read(next, record, 1);
        if (!identity) return reject("Deuteros Production remaining status identity is unowned");
        if (!first_seen) {
            if (record != prefix.record || *index != prefix.record_index)
                return reject("Deuteros Production first status record changed");
            first_seen = true;
            count = 1;
            last_cursor = rendered.cursor_after;
            continue;
        }
        std::uint8_t color = 0; // D0 is zero after the preceding glyph terminator.
        if (*identity != 0xffU) {
            color = 12;
            const auto kind = read(next, record + 1U, 1);
            if (!kind) return reject("Deuteros Production remaining status kind is unowned");
            bool matching_kind = !*kind;
            if (*kind) {
                const auto selected_kind = read(next, 0x19d22, 1);
                if (!selected_kind) return reject("Deuteros Production selected kind is unowned");
                matching_kind = *kind == *selected_kind;
            }
            if (matching_kind) {
                const auto capacity = read(next, deuteros_production_capacity_address(*selected_word), 1);
                const auto required = read(next, record + 3U, 1);
                if (!capacity || !required) return reject("Deuteros Production remaining capacity is unowned");
                color = (*required & 0x80U) || ((*capacity & 7U) >= *required) ? 10 : 13;
            }
        }
        const auto coordinate = read(next, 0x24b20U + count * 2U, 2);
        if (!coordinate || count >= 32U) return reject("Deuteros Production status coordinate is unsupported");
        const auto offset = (*coordinate & 0xffU) * 0xa0U + (*coordinate >> 8U);
        const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
        if (cursor != graphics.display_base + offset || offset / 0x28U + 8U > 200U)
            return reject("Deuteros Production remaining glyph exceeds the display");
        const auto foreground = 0x1f8ecU + static_cast<std::uint32_t>(color) * 8U;
        const auto font = next.read_linear_range(0x1f646, 8);
        const auto masks = next.read_linear_range(foreground, 8);
        if (!font || !masks) return reject("Deuteros Production remaining glyph source is unowned");
        NativeRuntimeEffectBatch effects{"deuteros-production-status-return-" + std::to_string(prefix.generation)
            + "-" + std::to_string(prefix.host_event_count) + "-" + std::to_string(slot), true, {}};
        const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        using Width = MemoryTransferElementWidth;
        add(0x1f96c, Width::longword, foreground);
        add(0x1faec, Width::word, *coordinate);
        add(0x1f98c, Width::byte, 1);
        add(0x1f974, Width::longword, cursor + 1U);
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + row * 0x28U + plane * 0x1f40U;
                const auto old = next.read_linear_range(address, 1);
                if (!old) return reject("Deuteros Production remaining glyph destination is unowned");
                const auto bits = (*font)[row];
                const auto pixel = ((*old)[0] & static_cast<std::uint8_t>(~bits)) | ((*masks)[plane * 2U + 1U] & bits);
                add(address, Width::byte, static_cast<std::uint32_t>(pixel));
            }
        const auto applied = next.apply(effects);
        if (!applied.accepted) return reject(applied.error);
        ++count;
        last_cursor = cursor + 1U;
    }
    if (!first_seen) return reject("Deuteros Production first status record is no longer present");
    result.generation = prefix.generation;
    result.selection_sequence = prefix.selection_sequence;
    result.host_event_count = prefix.host_event_count;
    result.rendered_records = count;
    result.last_cursor_after = last_cursor;
    result.stop_before_address = 0x24cda;
    result.eon_resolved = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon

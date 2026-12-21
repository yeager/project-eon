#pragma once

#include "engine/deuteros_amiga_production_status_prefix_eon.hpp"

namespace eon {

// $24bc6 selects the colour, then $24bcc/$24bce position and draw
// the single '[' control glyph through $20a8e. Stop after that call.
[[nodiscard]] inline DeuterosAmigaProductionStatusRenderEon
advance_deuteros_amiga_production_status_render(const DeuterosAmigaProductionThirdViewEon& previous,
    const DeuterosAmigaProductionStatusPrefixEon& prefix,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    const DeuterosAmigaProductionOrderReceiptEon* order = nullptr) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusRenderEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!prefix.accepted || !prefix.eon_resolved || prefix.original_execution_observed
        || prefix.boundary != DeuterosAmigaProductionStatusBoundaryEon::first_color
        || prefix.stop_before_address != 0x24bc6)
        return reject("Deuteros Production status render lacks its first colour boundary");
    if (!prefix.generation || prefix.generation != graphics.generation || !prefix.selection_sequence
        || prefix.generation != previous.generation
        || prefix.selection_sequence != (order ? order->selection_sequence : previous.selection_sequence)
        || prefix.host_event_count != (order ? order->host_event_count : previous.host_event_count)
        || !prefix.host_event_count || prefix.status_pointer != 0x19dc6
        || prefix.record_index < 1 || prefix.record_index > 32
        || prefix.record != 0x19e54U + (prefix.record_index - 1U) * 0x28U
        || prefix.coordinate != 0x2305 || (prefix.color_command != 10 && prefix.color_command != 12
            && prefix.color_command != 13 && prefix.color_command != 14)
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x20a8c, 0x1a, "dfa4febd2c08b0a28871e3b013b26831095e50e5540b8c4f00ac9546d99fe7dd")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9f6, 0x0a, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948")
        || !matches(memory, 0x1fa06, 0x22, "5596b80cf922307608f8878ee679a1ba751aaad7635acd433195b00e5069d7bf")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc9c, 0x6e, "4a9f28164b9d07b6c1b4e273adfa832040c190c3046877b043b2e37bcb391501")
        || !matches(memory, 0x1f646, 8, "658813689a5a70523102ef6936c4ebcf718f24febb44a63afe48d5f5b52ecf2a"))
        return reject("Deuteros Production status render lacks owned code or display");
    const auto verified = advance_deuteros_amiga_production_status_prefix(previous, graphics, memory, order);
    if (!verified.accepted || verified.boundary != prefix.boundary || verified.record != prefix.record
        || verified.record_index != prefix.record_index || verified.coordinate != prefix.coordinate
        || verified.color_command != prefix.color_command)
        return reject("Deuteros Production status prefix changed");
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + (prefix.coordinate & 0xffU) * 0xa0U + (prefix.coordinate >> 8U)) & 0xffffU);
    if (cursor != graphics.display_base + (prefix.coordinate & 0xffU) * 0xa0U + (prefix.coordinate >> 8U))
        return reject("Deuteros Production status glyph crosses the display segment");
    const auto foreground = 0x1f8ecU + static_cast<std::uint32_t>(prefix.color_command) * 8U;
    const auto font = memory.read_linear_range(0x1f646, 8);
    const auto masks = memory.read_linear_range(foreground, 8);
    if (!font || !masks) return reject("Deuteros Production status glyph is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-production-status-render-" + std::to_string(prefix.generation)
        + "-" + std::to_string(prefix.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x1f96c, Width::longword, foreground);
    add(0x1faec, Width::word, prefix.coordinate);
    add(0x1f98c, Width::byte, 1);
    add(0x1f974, Width::longword, cursor + 1U);
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = cursor + row * 0x28U + plane * 0x1f40U;
            const auto old = memory.read_linear_range(address, 1);
            if (!old) return reject("Deuteros Production status glyph destination is unowned");
            const auto bits = (*font)[row];
            const auto pixel = ((*old)[0] & static_cast<std::uint8_t>(~bits)) | ((*masks)[plane * 2U + 1U] & bits);
            add(address, Width::byte, static_cast<std::uint32_t>(pixel));
        }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = prefix.generation;
    result.selection_sequence = prefix.selection_sequence;
    result.host_event_count = prefix.host_event_count;
    result.cursor = cursor;
    result.cursor_after = cursor + 1U;
    result.foreground = foreground;
    result.stop_before_address = 0x24bd4;
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon

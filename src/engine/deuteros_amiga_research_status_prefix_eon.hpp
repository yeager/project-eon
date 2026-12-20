#pragma once

#include "engine/deuteros_amiga_research_buffer_blit_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchStatusPrefixEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t status_pointer = 0, stop_before_address = 0;
    std::uint16_t saved_d0 = 0, saved_d1 = 0, saved_d3 = 0;
    std::uint8_t color_command = 0, first_value = 0;
    bool eon_resolved = false, original_execution_observed = false;
};

struct DeuterosAmigaResearchStatusColorEon {
    std::uint8_t command, selected_color;
};

// $251a2..$251ca and $251e6..$2520e differ in D1 for
// the second row, where the two MOVEQ instructions both target D2.
[[nodiscard]] constexpr DeuterosAmigaResearchStatusColorEon
deuteros_amiga_research_status_color_eon(std::uint8_t progress, bool second_row, bool selected) {
    return {static_cast<std::uint8_t>(selected ? 14U
                : progress == 1U ? 13U : progress < 100U ? 12U : 10U),
        static_cast<std::uint8_t>(progress == 1U ? 1U : second_row ? 3U : progress < 100U ? 2U : 3U)};
}

// $25298 calls $25178. Scan the sixteen status bars in source order,
// stopping before the first color/text service call.
[[nodiscard]] inline DeuterosAmigaResearchStatusPrefixEon
advance_deuteros_amiga_research_status_prefix_eon(const DeuterosAmigaResearchBufferBlitEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchStatusPrefixEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_copied || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.source != 0x256c0 || previous.destination != graphics.display_base + 0x3c6U
        || previous.copied_bytes != 0x3640 || previous.stop_before_address != 0x25298
        || !matches(memory, 0x25298, 0x2e, "6e9c3c5355a58cac8d54251bfaef6f7f32013004aac6f301bfb90529aed352bf")
        || !matches(memory, 0x25178, 0xc8, "1a63c8167da3dd2af228bb3ed6b3e8f0ba5a43806d16282577038ec65d1b300c"))
        return reject("Deuteros Research status lacks its owned caller or code");
    const auto pointer = read(memory, 0x19d24, 4);
    if (!pointer || *pointer != 0x19dfc)
        return reject("Deuteros Research status pointer is unowned or unsupported");
    const auto selected = read(memory, *pointer + 3U, 1);
    if (!selected) return reject("Deuteros Research status selection is unowned");
    const auto selected_byte = *selected ? *selected : 0xffU;
    for (std::uint32_t bar = 0; bar < 16; ++bar) {
        const auto address = 0x19e54U + (bar / 2U) * 0x28U + (bar % 2U) * 0x280U;
        const auto identity = read(memory, address, 1);
        const auto progress = read(memory, address + 2U, 1);
        if (!identity || !progress) return reject("Deuteros Research status values are unowned");
        if (!*progress) continue;
        const bool selected_bar = *identity == selected_byte;
        const bool second_row = bar % 2U != 0;
        const auto color = deuteros_amiga_research_status_color_eon(
            static_cast<std::uint8_t>(*progress), second_row, selected_bar);
        result.generation = previous.generation;
        result.selection_sequence = previous.selection_sequence;
        result.status_pointer = *pointer;
        result.saved_d0 = static_cast<std::uint16_t>(0x2307U + (bar / 2U) * 2U);
        result.saved_d1 = static_cast<std::uint16_t>(0x2507U + (bar / 2U) * 2U);
        result.saved_d3 = *selected ? static_cast<std::uint16_t>(*selected) : 0xffffU;
        result.color_command = color.command;
        result.first_value = static_cast<std::uint8_t>(selected_byte);
        result.stop_before_address = bar % 2U ? 0x25214 : 0x251d0;
        // The selected branch writes $202b8 before the service call.
        if (selected_bar) {
            const auto applied = memory.apply({
                "deuteros-research-status-prefix-" + std::to_string(previous.generation)
                    + "-" + std::to_string(previous.selection_sequence) + std::string(scope), true, {
                {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202b8},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, color.selected_color}}});
            if (!applied.accepted) return reject("Deuteros Research status color write was rejected");
        }
        result.eon_resolved = result.accepted = true;
        return result;
    }
    return reject("Deuteros Research status has no admitted nonempty bar");
}

} // namespace eon

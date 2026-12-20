#pragma once

#include "engine/deuteros_amiga_research_status_prefix_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchStatusRenderEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t cursor = 0, cursor_after = 0, foreground = 0, stop_before_address = 0;
    bool eon_rendered = false, original_execution_observed = false;
};

// $251d0/$25214 select the foreground, then $20a8e positions and
// renders the '[' control byte as a transparent glyph. The following
// zero byte terminates the stream. Stop before the caller restores D3.
[[nodiscard]] inline DeuterosAmigaResearchStatusRenderEon
advance_deuteros_amiga_research_status_render_eon(const DeuterosAmigaResearchStatusPrefixEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchStatusRenderEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_resolved || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || previous.status_pointer != 0x19dfc
        || (previous.stop_before_address != 0x251d0 && previous.stop_before_address != 0x25214)
        || (previous.color_command != 10 && previous.color_command != 12
            && previous.color_command != 13 && previous.color_command != 14)
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || !matches(memory, previous.stop_before_address, 0x10,
            "0d695dbd4c26cb1cb1060047ee4904a13918d4957bf8ee120b02ae07933857fb")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x20a8c, 0x1a, "dfa4febd2c08b0a28871e3b013b26831095e50e5540b8c4f00ac9546d99fe7dd")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9f6, 0x0a, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948")
        || !matches(memory, 0x1fa06, 0x22, "5596b80cf922307608f8878ee679a1ba751aaad7635acd433195b00e5069d7bf")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc9c, 0x6e, "4a9f28164b9d07b6c1b4e273adfa832040c190c3046877b043b2e37bcb391501")
        || !matches(memory, 0x1f646, 8, "658813689a5a70523102ef6936c4ebcf718f24febb44a63afe48d5f5b52ecf2a"))
        return reject("Deuteros Research status service lacks owned code or display");
    const auto word = previous.stop_before_address == 0x251d0 ? previous.saved_d0 : previous.saved_d1;
    // $1fb0c reads the high byte as the column, $1fb10 the low
    // byte as the row.
    const auto x = static_cast<std::uint32_t>(word >> 8U);
    const auto y = std::min<std::uint32_t>(word & 0xffU, 0x30U);
    const auto offset = y * 0xa0U + x;
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    const auto foreground = 0x1f8ecU + static_cast<std::uint32_t>(previous.color_command) * 8U;
    const auto font = memory.read_linear_range(0x1f646, 8);
    const auto masks = memory.read_linear_range(foreground, 8);
    if (!font || !masks || x >= 0x28U || offset / 0x28U + 8U > 200U
        || cursor != graphics.display_base + offset)
        return reject("Deuteros Research status glyph exceeds owned display");
    NativeRuntimeEffectBatch effects{"deuteros-research-status-render-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence) + std::string(scope), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x1f96c, Width::longword, foreground);
    add(0x1faec, Width::word, word);
    add(0x1f98c, Width::byte, 1);
    add(0x1f974, Width::longword, cursor + 1U);
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = cursor + row * 0x28U + plane * 0x1f40U;
            const auto old = memory.read_linear_range(address, 1);
            if (!old) return reject("Deuteros Research status glyph destination is unowned");
            const auto bits = (*font)[row];
            const auto pixel = ((*old)[0] & static_cast<std::uint8_t>(~bits)) | ((*masks)[plane * 2U + 1U] & bits);
            add(address, Width::byte, static_cast<std::uint32_t>(pixel));
        }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.cursor = cursor;
    result.cursor_after = cursor + 1U;
    result.foreground = foreground;
    result.stop_before_address = previous.stop_before_address == 0x251d0 ? 0x251deU : 0x25222U;
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon

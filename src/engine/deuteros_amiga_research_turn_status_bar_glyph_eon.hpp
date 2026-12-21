#pragma once
#include "engine/deuteros_amiga_research_turn_status_redraw_eon.hpp"

namespace eon {
struct DeuterosResearchTurnStatusBarGlyphEon {
    bool accepted = false, original_execution_observed = false;
    std::uint32_t bar = 0, cursor = 0, cursor_after = 0, foreground = 0, stop_before_address = 0;
    std::string error;
};

// Recover the live marker rectangle after the local redraw receipt is gone.
// Only the glyph's covered bits are determined by the transparent writer.
[[nodiscard]] inline std::optional<std::uint32_t> deuteros_research_turn_status_bar_glyph_projection(
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!graphics.generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x22d34, 2) != 5 || read(memory, 0x19d24, 4) != 0x19dfc
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x1f98c, 1) != 1
        || read(memory, 0x1f99c, 4) != 0x1f46e
        || !matches(memory, 0x20a8c, 0x1a, "dfa4febd2c08b0a28871e3b013b26831095e50e5540b8c4f00ac9546d99fe7dd")
        || !matches(memory, 0x1f646, 8, "658813689a5a70523102ef6936c4ebcf718f24febb44a63afe48d5f5b52ecf2a"))
        return std::nullopt;
    const auto coordinate = read(memory, 0x1faec, 2), foreground = read(memory, 0x1f96c, 4);
    if (!coordinate || !foreground || *foreground < 0x1f8ec || *foreground > 0x1f964
        || (*foreground - 0x1f8ecU) % 8U || (*coordinate & 0xffU) != 7U) return std::nullopt;
    const auto x = *coordinate >> 8U;
    if (x < 0x23U || x > 0x33U || !(x & 1U)) return std::nullopt;
    const auto cursor = graphics.display_base + 7U * 0xa0U + x;
    if (read(memory, 0x1f974, 4) != cursor + 1U) return std::nullopt;
    const auto font = memory.read_linear_range(0x1f646, 8), masks = memory.read_linear_range(*foreground, 8);
    if (!font || !masks) return std::nullopt;
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto pixel = read(memory, cursor + row * 0x28U + plane * 0x1f40U, 1);
            if (!pixel || (*pixel & (*font)[row]) != ((*masks)[plane * 2U + 1U] & (*font)[row]))
                return std::nullopt;
        }
    return cursor;
}

// Draw the first status marker after the $25178 scan. The marker uses the
// transparent glyph branch and returns to the saved row coordinates.
[[nodiscard]] inline DeuterosResearchTurnStatusBarGlyphEon advance_deuteros_research_turn_status_bar_glyph(
    const DeuterosResearchTurnStatusRedrawEon& scan, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory, std::uint64_t execution_id = 0) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchTurnStatusBarGlyphEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!scan.accepted || scan.original_execution_observed || scan.bar >= 16
        || scan.stop_before_address != (scan.bar % 2U ? 0x25214U : 0x251d0U)
        || !graphics.generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f970, 4) != 0x1f8ec
        || !matches(memory, scan.stop_before_address, 0x10, "0d695dbd4c26cb1cb1060047ee4904a13918d4957bf8ee120b02ae07933857fb")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x20a8c, 0x1a, "dfa4febd2c08b0a28871e3b013b26831095e50e5540b8c4f00ac9546d99fe7dd")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc9c, 0x6e, "4a9f28164b9d07b6c1b4e273adfa832040c190c3046877b043b2e37bcb391501")
        || !matches(memory, 0x1f646, 8, "658813689a5a70523102ef6936c4ebcf718f24febb44a63afe48d5f5b52ecf2a"))
        return reject("Research status glyph lacks its owned caller or source");
    const auto selection = read(memory, 0x19dff, 1);
    const auto at = 0x19e54U + (scan.bar / 2U) * 0x28U + (scan.bar % 2U) * 0x280U;
    const auto identity = read(memory, at, 1), progress = read(memory, at + 2U, 1);
    if (!selection || !identity || !progress || !*progress) return reject("Research status glyph record is unowned");
    const bool selected = *identity == (*selection ? *selection : 0xffU);
    const auto color = deuteros_amiga_research_status_color_eon(static_cast<std::uint8_t>(*progress), scan.bar % 2U != 0, selected);
    if (selected != scan.selected || color.command != scan.color_command
        || scan.saved_d0 != 0x2307U + (scan.bar / 2U) * 2U
        || scan.saved_d1 != 0x2507U + (scan.bar / 2U) * 2U
        || (selected && read(memory, 0x202b8, 1) != color.selected_color))
        return reject("Research status glyph record changed");
    const auto coordinate = scan.bar % 2U ? scan.saved_d1 : scan.saved_d0;
    const auto offset = (coordinate & 0xffU) * 0xa0U + (coordinate >> 8U);
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    const auto foreground = 0x1f8ecU + color.command * 8U;
    const auto font = memory.read_linear_range(0x1f646, 8), masks = memory.read_linear_range(foreground, 8);
    if (!font || !masks || cursor != graphics.display_base + offset || offset / 0x28U + 8U > 200U)
        return reject("Research status glyph exceeds owned display");
    NativeRuntimeEffectBatch effects{"research-status-bar-glyph-" + std::to_string(memory.revision())
        + (execution_id ? "-execution-" + std::to_string(execution_id) : ""), true, {}};
    const auto add = [&effects](std::uint32_t address, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f96c, Width::longword, foreground); add(0x1faec, Width::word, coordinate);
    add(0x1f98c, Width::byte, 1); add(0x1f974, Width::longword, cursor + 1U);
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = cursor + row * 0x28U + plane * 0x1f40U;
            const auto old = read(memory, address, 1);
            if (!old) return reject("Research status glyph destination is unowned");
            const auto bits = (*font)[row];
            add(address, Width::byte, (*old & static_cast<std::uint8_t>(~bits)) | ((*masks)[plane * 2U + 1U] & bits));
        }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    out.bar = scan.bar; out.cursor = cursor; out.cursor_after = cursor + 1U; out.foreground = foreground;
    out.stop_before_address = scan.bar % 2U ? 0x25222U : 0x251deU;
    out.accepted = true;
    return out;
}
} // namespace eon

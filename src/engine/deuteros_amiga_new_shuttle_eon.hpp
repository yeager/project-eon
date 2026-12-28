#pragma once

#include "engine/deuteros_amiga_mode_six_panel_eon.hpp"

namespace eon {

// $21692's first rectangle dispatches $32200. The source checks the
// selected empty shuttle slot before consuming the chassis at $323b6.
[[nodiscard]] constexpr bool deuteros_amiga_new_shuttle_position(unsigned x, unsigned y) {
    return x >= 72 && x < 96 && y >= 10 && y < 26;
}

[[nodiscard]] constexpr bool deuteros_amiga_is_new_shuttle_key(std::string_view key) {
    return key == "deuteros.amiga.new-shuttle" || key == "deuteros.amiga.new-shuttle-french"
        || key == "deuteros.amiga.new-shuttle-german";
}

struct DeuterosAmigaNewShuttleEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
};

struct DeuterosAmigaNewShuttleHoverEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t cursor = 0;
    std::string_view text_key;
};

// $21692/$225ce resolves the first rectangle to selector $f3 and
// dispatch index 38. $22484 draws the corresponding source label.
[[nodiscard]] inline DeuterosAmigaNewShuttleHoverEon
advance_deuteros_amiga_new_shuttle_hover(const DeuterosAmigaModeSixPanelEon& panel,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaNewShuttleHoverEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22, french = language == 0x0d0c;
    const auto source = german ? 0x1d7acU : french ? 0x1d759U : 0x1d666U;
    const auto size = german ? 12U : french ? 16U : 11U;
    if (!panel.accepted || !panel.eon_rendered || panel.installed_map != 0x21692
        || !panel.generation || panel.generation != graphics.generation || !input.accepted
        || (!german && !french && language != 0x0c33)
        || input.checkpoint.generation != panel.generation || !input.checkpoint.host_event_count
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion || event.repeated
        || !deuteros_amiga_new_shuttle_position(event.mouse_x, event.mouse_y)
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0xff}
        || input.checkpoint.last_mouse_x != std::optional{event.mouse_x}
        || input.checkpoint.last_mouse_y != std::optional{event.mouse_y}
        || read(memory, 0x222b2, 4) != 0x21692 || read(memory, 0x22d34, 2) != 6
        || read(memory, 0x1ffd4, 2).value_or(3U) & 3U
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || !matches(memory, 0x21692, 0x1a, "bfbdaf96e19e0c9e0fa936ffec431f6311392b62190d8a2d6b4a62456d49b353")
        || !matches(memory, 0x225ce, 0x100, "1179f671ee359ee63b22063731a79671276046181ba55f5a88653216f0a0e109")
        || !matches(memory, 0x22484, 0x8e, "396d4be76a908b3fa49f665210877d4e3f0ac9a433086dbbee1de715eb84f75d")
        || !matches(memory, source, size + 1U, german
            ? "7fa44f9b9a7de947676049c546ceb3a86338e03c1a1758b38ce81f5de7417268"
            : french ? "f604a3500c8539c0021217d290748066202914330f9c2f77a64921c1f4ce372c"
            : "6c4b5d7a18b5ec6a8cf7f02499c6f530309dcd7f60d1c546f9a34c0ca42fd71b")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return fail("New Shuttle hover lacks owned input, descriptor or source");
    const auto entry = read(memory, 0x1c482U + 0xf3U * 2U, 2);
    const auto column = read(memory, 0x1c7c4, 1), line = read(memory, 0x1c7c5, 1);
    const auto flags = read(memory, 0x3f7be, 2);
    const auto row = memory.read_linear_range(0x3fb96, 14), label = memory.read_linear_range(source, size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    const auto mode = read(memory, 0x3f77e, 2);
    if (!entry || static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*entry) != source
        || !column || !line || !flags || !row || !label || !font || !fg || !bg || !mode
        || ((*row)[0] & 0x80U) || *line >= 0x31U || *column + 30U > 0x28U)
        return fail("New Shuttle hover text or cursor is unowned");
    const auto offset = *line * 0xa0U + *column;
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset || offset + 7U * 0x28U + 30U > 0x1f40U)
        return fail("New Shuttle hover exceeds the display");
    NativeRuntimeEffectBatch effects{"deuteros-new-shuttle-hover-" + std::to_string(panel.generation)
        + "-" + std::to_string(input.checkpoint.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1ffc8, W::word, event.mouse_x * 2U + 16U); add(0x1ffce, W::word, event.mouse_y + 6U);
    add(0x3f77c, W::word, *mode); add(0x222a0, W::word, 0); add(0x222be, W::byte, 0);
    add(0x2229e, W::word, 38); add(0x22292, W::longword, 0xf3);
    add(0x3f7be, W::word, *flags | 4U);
    for (unsigned i = 0; i < row->size(); ++i) add(0x3f7deU + i, W::byte, (*row)[i]);
    add(0x1f98c, W::byte, 0); add(0x1f970, W::longword, 0x1f8ec); add(0x1f96c, W::longword, 0x1f964);
    for (unsigned x = 0; x < 30; ++x) {
        if (x < size && ((*label)[x] < 32 || (*label)[x] > 126)) return fail("New Shuttle glyph differs");
        for (unsigned y = 0; y < 8; ++y) for (unsigned p = 0; p < 4; ++p) {
            const auto at = cursor + x + y * 0x28U + p * 0x1f40U;
            if (!memory.read_linear_range(at, 1)) return fail("New Shuttle display is unowned");
            const auto bits = x < size ? (*font)[((*label)[x] - 32U) * 8U + y] : 0U;
            add(at, W::byte, static_cast<std::uint32_t>(((*bg)[p * 2U + 1U] & ~bits) | ((*fg)[p * 2U + 1U] & bits)));
        }
    }
    add(0x1f974, W::longword, cursor + 20U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = panel.generation; out.host_event_count = input.checkpoint.host_event_count;
    out.cursor = cursor; out.text_key = german ? "deuteros.amiga.new-shuttle-german"
        : french ? "deuteros.amiga.new-shuttle-french" : "deuteros.amiga.new-shuttle";
    out.accepted = true;
    return out;
}

// Project the first New Shuttle action only. The caller owns the real
// button prefix and the mode-6 display. The next redraw is a separate
// source boundary at $32444.
[[nodiscard]] inline DeuterosAmigaNewShuttleEon
advance_deuteros_amiga_new_shuttle(const DeuterosAmigaModeSixPanelEon& panel,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaNewShuttleEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!panel.accepted || !panel.eon_rendered || !panel.generation || panel.installed_map != 0x21692
        || !button.eon_applied || button.original_execution_observed || button.generation != panel.generation
        || button.stop_before_address != 0x22354 || !(button.input_word & 1U)
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down
        || event.mouse_button != 1 || event.repeated || !deuteros_amiga_new_shuttle_position(event.mouse_x, event.mouse_y)
        || !input.accepted || input.checkpoint.generation != button.generation
        || input.checkpoint.host_event_count != button.host_event_count
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x68}
        || input.checkpoint.last_mouse_x != std::optional{event.mouse_x}
        || input.checkpoint.last_mouse_y != std::optional{event.mouse_y}
        || button.pointer_x != event.mouse_x * 2U + 16U || button.pointer_y != event.mouse_y + 6U
        || read(memory, 0x22d34, 2) != 6 || read(memory, 0x222b2, 4) != 0x21692
        || read(memory, 0x22292, 4) != 0xf3 || read(memory, 0x2229e, 2) != 38
        || read(memory, 0x222a0, 2) != 0 || read(memory, 0x21348, 4) != 0x32200
        || read(memory, 0x19d28, 4) != 0x19e04 || read(memory, 0x19e04, 4) != 0
        || read(memory, 0x19e08, 2) != 0 || read(memory, 0x19d16, 4) != 0x19d84
        || read(memory, 0x19d1a, 1) != 0 || read(memory, 0x19d48, 1) != 0
        || read(memory, 0x13036, 4) != 0x13024
        || read(memory, 0x1a379, 1) != 0 || read(memory, 0x1bf36, 1) != 0
        || !matches(memory, 0x21692, 0x1a, "bfbdaf96e19e0c9e0fa936ffec431f6311392b62190d8a2d6b4a62456d49b353")
        || !matches(memory, 0x32200, 0x32, "b8f594ce95f8c30126a3b36f60c9409117b57f343679998b002d1ac82f48ef0f")
        || !matches(memory, 0x32380, 0xe6, "55e749845596ce551c7e38ace1c84f24474e86518e52e848440b142bb64918b9")
        || !matches(memory, 0x2fb46, 0x46, "20822c58b70e77a8ae867245dfe46d87bffb72e73f815aa63e04060ee6b10a5d")
        || !matches(memory, 0x2fb2a, 0x1a, "11a44c3415529f1a1a21ba240c715ee3c2a02e6a7b9bf92ad46ad716e7d9dd3e")
        || !matches(memory, 0x24028, 0x4a, "7044671ed1a1441221a160c197e17cd6d0009588181af89f8fd58d2c31a231f6")
        || !matches(memory, 0x2415c, 0x70, "a7a2e01dadc88f588379be2d327c063a41964d64d265cfab00bd452cbc2aae8e"))
        return fail("New Shuttle lacks its owned input, empty slot or source");
    const auto chassis = read(memory, 0x19da8, 1), fuel = read(memory, 0x19db5, 1);
    const auto lower = read(memory, 0x1301e, 2), availability = read(memory, 0x1305e, 2);
    if (!chassis || !*chassis || !fuel || !lower || !availability)
        return fail("New Shuttle requires a stocked chassis and owned masks");
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-new-shuttle-" + std::to_string(button.generation)
        + "-" + std::to_string(button.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // $2fb46 clears the 24-byte record, then initializes it. $2fb2a
    // consumes optional fuel, and $323fc consumes the chassis.
    for (unsigned i = 0; i < 24; ++i) add(0x1a376U + i, W::byte, 0);
    const auto cleared = next.apply(effects);
    if (!cleared.accepted) return fail(cleared.error);
    effects.effects.clear();
    effects.id += "-initialize";
    add(0x1a379, W::byte, 1); add(0x1a37a, W::byte, 1);
    add(0x1a37b, W::byte, *fuel ? 0x37 : 0x17);
    add(0x19da8, W::byte, *chassis - 1U);
    if (*fuel) add(0x19db5, W::byte, *fuel - 1U);
    add(0x19e04, W::word, 1); add(0x19e06, W::byte, 1);
    add(0x3237e, W::word, 4); add(0x1301e, W::word, *lower | 0x10U);
    add(0x1305e, W::word, *availability | 0x10U);
    const auto applied = next.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    memory = std::move(next);
    out.generation = button.generation; out.host_event_count = button.host_event_count;
    out.stop_before_address = 0x32444; out.accepted = true;
    return out;
}

} // namespace eon

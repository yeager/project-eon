#pragma once

#include "engine/deuteros_amiga_research_descriptor_service_eon.hpp"
#include "engine/deuteros_amiga_research_status_blit_eon.hpp"

namespace eon {
// Admit the item-five/six, incomplete-progress branch with an unqualified team.
// $254f8 draws the name and required level. $253ae returns after the
// one-space stream, and $25568 updates the department before $25178.
[[nodiscard]] inline DeuterosResearchDescriptorServiceEon
advance_deuteros_research_unqualified_service(const DeuterosResearchDescriptorTextEon& title,
    const DeuterosAmigaResearchDescriptorDetailEon& detail,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view selected_language, const Translator& translator) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchDescriptorServiceEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto item = detail.record >= 0x19e54U && (detail.record - 0x19e54U) % 0x28U == 0
        ? (detail.record - 0x19e54U) / 0x28U + 1U : 0U;
    const bool shuttle = item == 3 || item == 4;
    const auto shuttle_name = deuteros_research_shuttle_name(item, detail.stream == 0x1ce33, false);
    const bool german = detail.stream == 0x1ce33;
    const auto name_address = shuttle ? shuttle_name.address : german ? (item == 5 ? 0x1cba4U : 0x1cbc2U)
                                     : (item == 5 ? 0x1cb44U : 0x1cb5bU);
    const auto name_size = shuttle ? shuttle_name.size : german ? (item == 5 ? 29U : 24U) : (item == 5 ? 22U : 23U);
    if (!title.accepted || title.original_execution_observed || !detail.accepted
        || !title.generation || title.generation != graphics.generation || title.generation != detail.generation
        || !title.host_event_count || title.host_event_count != detail.host_event_count
        || title.next_control != (german ? 0x1ce4dU : 0x1cd9cU) || (!shuttle && item != 5 && item != 6)
        || read(memory, 0x1f974, 4) != title.cursor_after || read(memory, 0x1f96c, 4) != 0x1f954
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1fe54, 1) != 0 || read(memory, 0x1c5da, 2) != (german ? 0x0d22U : 0x0c33U)
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || read(memory, 0x19d24, 4) != 0x19dfc
        || !matches(memory, title.next_control, 6, "5b0d44300de23db82f4ebba5bd79c2798d31d283e67f65f29a52b40f3629899d")
        || !matches(memory, name_address, name_size + 1U, shuttle ? shuttle_name.hash : german
            ? (item == 5 ? "8e51f1a1f7f3f7bf66b8675f83e9f613f62066496a44d5458de30dbe52e176da"
                         : "20532030e4b47d7fdec97ab54839fb734345b3828551b912f862bd4ac483903f")
            : (item == 5 ? "9fd732f6b7b6bb67950faaadd96b942eba0af2c32fab50e1bf1dcb54300d5b8e"
                         : "e5ba195083a1834c2389dbdf5ebe20f8c87e54dd071a99781355eec2eb4f6a4d"))
        || !matches(memory, 0x1c7d1, 2, "869f1dfb999a452f497a4cf7f44db2d6ee661f74a9e7e05251bc1420e50672d4")
        || !matches(memory, 0x254f8, 0x46, "a28d3cd37e712af82d0bac74d9f7e081489b14484c192af449fdb095458ed1ff")
        || !matches(memory, 0x253ae, 0x62, "41e51aa0b621766d8e1f9e4eee54b420787e33153c0838ad749c8fdfe13ffea4")
        || !matches(memory, 0x25564, 0x5a, "27868cfcb9d4dfa42635699de1eaeb09fab2ef42737f7f9d76cd0d47046e5383")
        || !matches(memory, 0x1fe88, 0x56, "3bceeb85309fe419982f510c70079a27549af36c5b79545f1dd030bf14df5273")
        || !matches(memory, 0x1fc9c, 0x6e, "4a9f28164b9d07b6c1b4e273adfa832040c190c3046877b043b2e37bcb391501"))
        return reject("Deuteros Research detail service lacks its owned source or state");
    const auto id = read(memory, detail.record, 1), progress = read(memory, detail.record + 2U, 1);
    const auto required = read(memory, detail.record + 3U, 1), technology = read(memory, 0x19dfc, 2);
    if (id != item || !progress || !*progress || *progress >= 100 || !required || !*required
        || *required > 7 || !technology || *technology > 170
        || read(memory, 0x1c482U + 2U * (0x50U + item), 2) != name_address - 0x1c482U)
        return reject("Deuteros Research detail is outside the admitted item or progress");
    const auto skill = *technology ? read(memory, 0x197c2U + (*technology - 1U) * 8U, 1)
                                   : std::optional<std::uint32_t>{0};
    const auto status = *technology && skill && (*skill & 7U) >= *required ? 2U : 3U;
    if (!skill)
        return reject("Deuteros Research detail team is unowned");
    if (!*technology || status != 3U)
        return reject("Deuteros Research detail does not require the unqualified-team message");
    const auto name = memory.read_linear_range(name_address, name_size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto masks = memory.read_linear_range(0x1f964, 8);
    if (!name || !font || !masks || read(memory, name_address + name_size, 1) != 0)
        return reject("Deuteros Research detail name or glyphs are unowned");
    const auto shuttle_glyphs = shuttle ? deuteros_research_shuttle_glyphs(shuttle_name, !german, item, memory) : std::optional<std::string>{};
    if (shuttle && !shuttle_glyphs) return reject("Deuteros Shuttle name expansion differs");
    const std::string original_name = shuttle ? *shuttle_glyphs : std::string(name->begin(), name->end());
    LocalizedGameText localized;
    try {
        localized = localize_game_text(Game::deuteros, Platform::amiga, deuteros_research_marker_disk_hash,
            original_name, selected_language, translator);
    } catch (const std::exception& error) { return reject(error.what()); }
    if (localized.id != (shuttle ? std::string(shuttle_name.key) : german
            ? (item == 5 ? "deuteros.amiga.research.hydrogen-methanol-fuel-german"
                         : "deuteros.amiga.research.orbital-factory-section-german")
            : (item == 5 ? "deuteros.amiga.research.hydrogen-methanol-fuel"
                         : "deuteros.amiga.research.orbital-factory-section"))
        || localized.source_offset != (german ? name_address - 0x6802U : name_address + 0x5b000U))
        return reject("Deuteros Research detail name is not localized");
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + 7U * 0xa0U + 7U) & 0xffffU);
    if (cursor != graphics.display_base + 7U * 0xa0U + 7U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Research detail position exceeds display");
    std::vector<std::uint8_t> glyphs(original_name.begin(), original_name.end());
    // $1fe88 emits a suppressed tens digit as a space, then the units digit.
    glyphs.push_back(' '); glyphs.push_back(static_cast<std::uint8_t>('0' + *required));
    // $253ea selects message index $9b, pending at $253fe.
    if (7U + glyphs.size() > 0x28U) return reject("Deuteros Research detail exceeds its row");
    NativeRuntimeEffectBatch batch{"deuteros-research-unqualified-service-" + std::to_string(title.generation)
        + "-" + std::to_string(title.host_event_count) + (detail.status_call ? "-status" : "-action"), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t x = 0; x < glyphs.size(); ++x) {
        if (glyphs[x] < 0x20 || glyphs[x] > 0x7e) return reject("Deuteros Research detail glyph is unsupported");
        for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = cursor + x + row * 0x28U + plane * 0x1f40U;
            const auto old = memory.read_linear_range(address, 1);
            if (!old) return reject("Deuteros Research detail destination is unowned");
            const auto bits = (*font)[(glyphs[x] - 0x20U) * 8U + row];
            add(address, MemoryTransferElementWidth::byte,
                static_cast<std::uint8_t>(((*old)[0] & ~bits) | ((*masks)[plane * 2U + 1U] & bits)));
        }
    }
    using Width = MemoryTransferElementWidth;
    add(0x1f96c, Width::longword, 0x1f964);
    add(0x1f974, Width::longword, cursor + static_cast<std::uint32_t>(glyphs.size()));
    add(0x1fe54, Width::byte, 0);
    // $25534 clears text mode before $253c0 dispatches the message.
    add(0x1f98c, Width::byte, 0);
    if (!detail.status_call) {
        add(0x19dff, Width::byte, *id); add(0x19e01, Width::byte, status);
        add(0x19dfe, Width::byte, status);
    }
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = title.generation; result.selection_sequence = title.host_event_count;
    result.record = detail.record; result.stop_before_address = 0x253feU;
    result.name_position = cursor; result.name_size = name_size;
    result.cursor_after = cursor + static_cast<std::uint32_t>(glyphs.size());
    result.localized = std::move(localized); result.accepted = true;
    return result;
}

struct DeuterosResearchUnqualifiedMessageEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t stop_before_address = 0, cursor_after = 0;
    std::array<LocalizedGameText, 3> text;
};

// $253ea selects index $9b. Its three position controls precede
// the return to $25568 or $252c6, depending on the caller.
[[nodiscard]] inline DeuterosResearchUnqualifiedMessageEon
advance_deuteros_research_unqualified_message(const DeuterosResearchDescriptorServiceEon& service,
    const DeuterosAmigaResearchDescriptorDetailEon& detail,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view selected_language, const Translator& translator) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchUnqualifiedMessageEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto technology = read(memory, 0x19dfc, 2);
    if (!service.accepted || service.original_execution_observed || !detail.accepted
        || !service.generation || service.generation != graphics.generation
        || service.generation != detail.generation || service.selection_sequence != detail.host_event_count
        || !service.selection_sequence || service.record != detail.record || service.stop_before_address != 0x253fe
        || !technology || !*technology || *technology > 170
        || read(memory, 0x19d24, 4) != 0x19dfc || read(memory, 0x19dfe, 1) != 3
        || read(memory, 0x19e01, 1) != 3 || read(memory, 0x1f974, 4) != service.cursor_after
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f96c, 4) != 0x1f964
        || read(memory, 0x1c5da, 2) != 0x0c33 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1c482U + 2U * 0x9bU, 2) != 0xb05
        || !matches(memory, 0x1cf87, 51, "f476c331feced394e1d3399a568a6ca1082da6a8c5afa76bb8ed1bdfe0757245")
        || !matches(memory, 0x253c0, 0x4e, "b8c25122da7265e2636a96f011627ff4a8bc1c1af309202acc4a218612a9dc0f")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return reject("Deuteros Research unqualified message lacks its owned caller or source");
    const auto required = read(memory, service.record + 3U, 1);
    const auto skill = read(memory, 0x197c2U + (*technology - 1U) * 8U, 1);
    const auto foreground = memory.read_linear_range(0x1f964, 8);
    const auto background = memory.read_linear_range(0x1f8ec, 8);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    if (!required || !skill || (*skill & 7U) >= *required || !foreground || !background || !font)
        return reject("Deuteros Research team is no longer unqualified");
    constexpr std::array<std::uint32_t, 3> sources{0x1cf8a, 0x1cf9b, 0x1cfab};
    constexpr std::array<std::uint32_t, 3> sizes{14, 13, 14};
    constexpr std::array<std::uint32_t, 3> rows{14, 16, 18};
    constexpr std::array<std::string_view, 3> keys{"deuteros.amiga.research.unqualified-leader",
        "deuteros.amiga.research.unqualified-status", "deuteros.amiga.research.unqualified-item"};
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-research-unqualified-message-" + std::to_string(service.generation)
        + "-" + std::to_string(service.selection_sequence) + (detail.status_call ? "-status" : "-action"), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    std::uint32_t cursor = 0;
    for (std::size_t line = 0; line < sources.size(); ++line) {
        const auto text = memory.read_linear_range(sources[line], sizes[line]);
        const auto offset = rows[line] * 0xa0U + 9U;
        if (!text || ((graphics.display_base & 0xffff0000U) |
            ((graphics.display_base + offset) & 0xffffU)) != graphics.display_base + offset
            || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
            return reject("Deuteros Research unqualified message exceeds display");
        try {
            result.text[line] = localize_game_text(Game::deuteros, Platform::amiga, deuteros_research_marker_disk_hash,
                std::string(text->begin(), text->end()), selected_language, translator);
        } catch (const std::exception& error) { return reject(error.what()); }
        if (result.text[line].id != keys[line] || result.text[line].source_offset != sources[line] + 0x5b000U)
            return reject("Deuteros Research unqualified text is not localized");
        const auto position = graphics.display_base + offset;
        for (std::uint32_t x = 0; x < sizes[line]; ++x) {
            const auto glyph = (*text)[x];
            if (glyph < 0x20 || glyph > 0x7e) return reject("Deuteros Research unqualified glyph is unsupported");
            for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = position + x + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) return reject("Deuteros Research message destination is unowned");
                const auto bits = (*font)[(glyph - 0x20U) * 8U + row];
                add(address, MemoryTransferElementWidth::byte, static_cast<std::uint8_t>(
                    ((*background)[plane * 2U + 1U] & ~bits) | ((*foreground)[plane * 2U + 1U] & bits)));
            }
        }
        cursor = position + sizes[line];
    }
    add(0x1f974, MemoryTransferElementWidth::longword, cursor);
    if (!detail.status_call) {
        const auto progress = read(memory, service.record + 2U, 1);
        if (!progress || !*progress || *progress >= 100) return reject("Deuteros Research project progress changed");
        add(0x19e00, MemoryTransferElementWidth::byte, *progress);
    }
    const auto applied = next.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = service.generation; result.selection_sequence = service.selection_sequence;
    result.stop_before_address = detail.status_call ? 0x252c6U : 0x25178U;
    result.cursor_after = cursor;
    result.accepted = true; memory = std::move(next);
    return result;
}

[[nodiscard]] inline DeuterosResearchDescriptorServiceEon
resume_deuteros_research_unqualified_service(const DeuterosResearchUnqualifiedMessageEon& message,
    const DeuterosResearchDescriptorServiceEon& service, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!message.accepted || !service.accepted || message.generation != service.generation
        || message.selection_sequence != service.selection_sequence || service.stop_before_address != 0x253fe
        || (message.stop_before_address != 0x25178 && message.stop_before_address != 0x252c6)
        || read(memory, 0x1f974, 4) != message.cursor_after || read(memory, 0x19dfe, 1) != 3) {
        DeuterosResearchDescriptorServiceEon result;
        result.error = "Deuteros Research unqualified continuation lacks its owned message";
        return result;
    }
    auto result = service;
    result.stop_before_address = message.stop_before_address;
    result.cursor_after = message.cursor_after;
    return result;
}

struct DeuterosResearchUnqualifiedTailEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    LocalizedGameText name;
    DeuterosResearchAfterNoneEon comparison;
};

// A freshly allocated team has zero skill, name index and value.
// $252fc displays its name, index $7c changes colour without a glyph,
// and $2534e returns with unchanged status 3.
[[nodiscard]] inline DeuterosResearchUnqualifiedTailEon
advance_deuteros_research_unqualified_tail(const DeuterosResearchUnqualifiedMessageEon& message,
    const DeuterosResearchDescriptorServiceEon& service, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory, std::string_view selected_language, const Translator& translator) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchUnqualifiedTailEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto team = read(memory, 0x19dfc, 2);
    if (!message.accepted || !service.accepted || !message.generation
        || message.generation != graphics.generation || message.generation != service.generation
        || !message.selection_sequence || message.selection_sequence != service.selection_sequence
        || message.stop_before_address != 0x252c6 || !team || !*team || *team > 170
        || read(memory, 0x19dfe, 1) != 3 || read(memory, 0x19e01, 1) != 3
        || read(memory, 0x19d24, 4) != 0x19dfc || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x1c5da, 2) != 0x0c33 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x252c6, 0x44, "d82006bda6f5890da0c3ae64c53ae3c40e3a51b596d22e43d9abd4367d6db16e")
        || !matches(memory, 0x2534e, 0x26, "461859409fd74b2d8b1a183fa81df9ebac16719176e51a378a2b83ec21b297af"))
        return reject("Deuteros Research unqualified status lacks its owned caller");
    const auto team_record = memory.read_linear_range(0x197c2U + (*team - 1U) * 8U, 8);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), value_fg = memory.read_linear_range(0x1f954, 8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    if (!team_record || std::any_of(team_record->begin(), team_record->end(), [](auto b) { return b != 0; })
        || !font || !fg || !value_fg || !bg || read(memory, 0x1c482U + 2U * 0x7cU, 2) != 0x9d1U
        || !matches(memory, 0x1ce53, 3, "201f6b480820167f9cad72dc6a020745ccb883bb120e265a6330c6d476ea2a4d"))
        return reject("Deuteros Research unqualified status requires a newly allocated team");
    try {
        result.name = localize_game_text(Game::deuteros, Platform::amiga, deuteros_research_marker_disk_hash,
            "None", selected_language, translator);
    } catch (const std::exception& error) { return reject(error.what()); }
    if (result.name.id != "deuteros.amiga.research.status-unassigned-name")
        return reject("Deuteros Research unqualified team name is not localized");
    NativeRuntimeEffectBatch batch{"deuteros-research-unqualified-tail-" + std::to_string(message.generation)
        + "-" + std::to_string(message.selection_sequence), true, {}};
    const auto add = [&batch](std::uint32_t at, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    const auto draw = [&](std::uint32_t offset, std::string_view glyphs, const auto& foreground) {
        const auto cursor = (graphics.display_base & 0xffff0000U)
            | ((graphics.display_base + offset) & 0xffffU);
        if (cursor != graphics.display_base + offset
            || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U) return false;
        for (std::uint32_t x = 0; x < glyphs.size(); ++x) for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto at = cursor + x + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(at, 1)) return false;
                const auto bits = (*font)[(static_cast<unsigned char>(glyphs[x]) - 0x20U) * 8U + row];
                add(at, MemoryTransferElementWidth::byte, static_cast<std::uint8_t>(
                    ((*bg)[plane * 2U + 1U] & ~bits) | (foreground[plane * 2U + 1U] & bits)));
            }
        return true;
    };
    if (!draw(0x186d, "None", *fg) || !draw(0x1aed, "  0", *value_fg))
        return reject("Deuteros Research unqualified status destination is unowned");
    using Width = MemoryTransferElementWidth;
    add(0x1f970, Width::longword, 0x1f8ec); add(0x1f96c, Width::longword, 0x1f954);
    add(0x1f974, Width::longword, graphics.display_base + 0x1af0);
    add(0x1f98c, Width::byte, 0); add(0x1fe54, Width::byte, 0);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = message.generation; result.selection_sequence = message.selection_sequence;
    result.comparison.accepted = true; result.comparison.generation = result.generation;
    result.comparison.selection_sequence = result.selection_sequence;
    result.comparison.status_pointer = 0x19dfc; result.comparison.stop_before_address = 0x25372;
    result.comparison.path = DeuterosResearchAfterNonePath::return_to_caller;
    result.accepted = true;
    return result;
}

} // namespace eon

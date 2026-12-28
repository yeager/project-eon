#pragma once

#include "engine/deuteros_amiga_research_descriptor_text_eon.hpp"
#include "engine/deuteros_amiga_research_shuttle_names_eon.hpp"
#include "engine/deuteros_amiga_research_status_blit_eon.hpp"

namespace eon {
struct DeuterosResearchDescriptorServiceEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t record = 0, stop_before_address = 0, cursor_after = 0, name_position = 0, name_size = 0;
    LocalizedGameText localized;
};

// Admit the item-five/six, incomplete-progress branch.
// $254f8 draws the name and required level. $253ae returns after the
// one-space stream, and $25568 updates the department before $25178.
[[nodiscard]] inline DeuterosResearchDescriptorServiceEon
advance_deuteros_research_descriptor_service(const DeuterosResearchDescriptorTextEon& title,
    const DeuterosAmigaResearchDescriptorDetailEon& detail,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view selected_language, const Translator& translator) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchDescriptorServiceEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto item = detail.record >= 0x19e54U && (detail.record - 0x19e54U) % 0x28U == 0
        ? (detail.record - 0x19e54U) / 0x28U + 1U : 0U;
    const bool french = detail.stream == 0x1ce2d;
    const bool shuttle = item == 3 || item == 4;
    const auto shuttle_name = deuteros_research_shuttle_name(item, detail.stream == 0x1ce33,
        read(memory, detail.record + 2U, 1).value_or(0) >= 100U);
    const bool german = detail.stream == 0x1ce33;
    const auto progress = read(memory, detail.record + 2U, 1);
    const bool completed = progress && *progress >= 100U;
    if (french && (shuttle || completed)) return reject("French Research detail is outside the admitted incomplete projects");
    const auto name_address = french ? (item == 5 ? 0x1cbb0U : 0x1cbbeU)
        : shuttle ? shuttle_name.address : completed ? (german ? (item == 5 ? 0x1d912U : 0x1d91fU)
                                                  : (item == 5 ? 0x1d7b2U : 0x1d7bbU))
        : german ? (item == 5 ? 0x1cba4U : 0x1cbc2U) : (item == 5 ? 0x1cb44U : 0x1cb5bU);
    const auto name_size = french ? (item == 5 ? 13U : 22U)
        : shuttle ? shuttle_name.size : completed ? (german ? (item == 5 ? 12U : 10U) : 8U)
        : german ? (item == 5 ? 29U : 24U) : (item == 5 ? 22U : 23U);
    if (!title.accepted || title.original_execution_observed || !detail.accepted
        || !title.generation || title.generation != graphics.generation || title.generation != detail.generation
        || !title.host_event_count || title.host_event_count != detail.host_event_count
        || title.next_control != (german ? 0x1ce4dU : french ? 0x1ce43U : 0x1cd9cU) || (!shuttle && item != 5 && item != 6)
        || read(memory, 0x1f974, 4) != title.cursor_after || read(memory, 0x1f96c, 4) != 0x1f954
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1fe54, 1) != 0 || read(memory, 0x1c5da, 2) != (german ? 0x0d22U : french ? 0x0d0cU : 0x0c33U)
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || read(memory, 0x19d24, 4) != 0x19dfc
        || !matches(memory, title.next_control, 6, "5b0d44300de23db82f4ebba5bd79c2798d31d283e67f65f29a52b40f3629899d")
        || !matches(memory, name_address, name_size + 1U, french
            ? (item == 5 ? "a96039d24a0134a6c99ab9def6f1d7a3b5409a51c65208c8d415be314a583398"
                         : "29b9f2b4b5b52c0029d7471d87ba1d2bb6d8104d8302630deb3690f63881b067")
            : shuttle ? shuttle_name.hash : completed ? (german
            ? (item == 5 ? "66403109a1fea2e8954737a2425ae273677cd64fe7b671cc4563fa6a300d9aec"
                         : "53a2d8e6b5f11ae6450faf0a233374132cb96c462b8fb9f0270b000e6dc7c97f")
            : (item == 5 ? "954115fc2327e2cea2a143df39abace3cda426a30e1e2f18b72a7f24186956f0"
                         : "6e49bf0b1024edc40db613ec98e769334d45dffc76f8ec3b169a6b3ba0e4731b")) : german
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
    const auto id = read(memory, detail.record, 1);
    const auto required = read(memory, detail.record + 3U, 1), technology = read(memory, 0x19dfc, 2);
    if (id != item || !progress || !*progress || (*progress >= 100 && !completed) || !required || !*required
        || *required > 7 || !technology || *technology > 170
        || read(memory, 0x1c482U + 2U * (0x50U + item + (completed ? 0xb0U : 0U)), 2) != name_address - 0x1c482U)
        return reject("Deuteros Research detail is outside the admitted item or progress");
    const auto skill = *technology ? read(memory, 0x197c2U + (*technology - 1U) * 8U, 1)
                                   : std::optional<std::uint32_t>{0};
    const auto status = completed ? 1U : *technology && skill && (*skill & 7U) >= *required ? 2U : 3U;
    if (!skill)
        return reject("Deuteros Research detail team is unowned");
    if (!completed && *technology && status != 2U)
        return reject("Deuteros Research detail requires an unqualified-team message");
    const auto name = memory.read_linear_range(name_address, name_size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto masks = memory.read_linear_range(0x1f964, 8);
    if (!name || !font || !masks || read(memory, name_address + name_size, 1) != 0)
        return reject("Deuteros Research detail name or glyphs are unowned");
    const auto shuttle_glyphs = shuttle ? deuteros_research_shuttle_glyphs(shuttle_name, !german && !completed, item, memory) : std::optional<std::string>{};
    if (shuttle && !shuttle_glyphs) return reject("Deuteros Shuttle name expansion differs");
    const std::string original_name = shuttle ? *shuttle_glyphs : std::string(name->begin(), name->end());
    LocalizedGameText localized;
    try {
        localized = localize_game_text(Game::deuteros, Platform::amiga, deuteros_research_marker_disk_hash,
            original_name, selected_language, translator);
    } catch (const std::exception& error) { return reject(error.what()); }
    if (localized.id != (shuttle ? std::string(shuttle_name.key) : completed ? (item == 5 ? "deuteros.amiga.research.completed-hydrogen-methanol-fuel"
                                               : "deuteros.amiga.research.completed-orbital-factory-section")
            + std::string(german ? "-german" : "") : french
            ? (item == 5 ? "deuteros.amiga.research.hydrogen-methanol-fuel-french"
                         : "deuteros.amiga.research.orbital-factory-section-french") : german
            ? (item == 5 ? "deuteros.amiga.research.hydrogen-methanol-fuel-german"
                         : "deuteros.amiga.research.orbital-factory-section-german")
            : (item == 5 ? "deuteros.amiga.research.hydrogen-methanol-fuel"
                         : "deuteros.amiga.research.orbital-factory-section"))
        || localized.source_offset != (french ? name_address - 0x9082U : german ? name_address - 0x6802U : name_address + 0x5b000U))
        return reject("Deuteros Research detail name is not localized");
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + 7U * 0xa0U + 7U) & 0xffffU);
    if (cursor != graphics.display_base + 7U * 0xa0U + 7U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Research detail position exceeds display");
    std::vector<std::uint8_t> glyphs(original_name.begin(), original_name.end());
    // $1fe88 emits a suppressed tens digit as a space, then the units digit.
    glyphs.push_back(' ');
    glyphs.push_back(completed ? ' ' : static_cast<std::uint8_t>('0' + *required));
    glyphs.push_back(completed ? static_cast<std::uint8_t>('0' + *required) : ' ');
    if (7U + glyphs.size() > 0x28U) return reject("Deuteros Research detail exceeds its row");
    NativeRuntimeEffectBatch batch{"deuteros-research-detail-service-" + std::to_string(title.generation)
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
    add(0x1f98c, Width::byte, 1);
    if (!detail.status_call) {
        add(0x19dff, Width::byte, *id); add(0x19e01, Width::byte, status);
        add(0x19dfe, Width::byte, status); add(0x19e00, Width::byte, *progress);
    }
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = title.generation; result.selection_sequence = title.host_event_count;
    result.record = detail.record; result.stop_before_address = completed ? 0x25410U
        : detail.status_call ? 0x252c6U : 0x25178U;
    result.name_position = cursor; result.name_size = name_size;
    result.cursor_after = cursor + static_cast<std::uint32_t>(glyphs.size());
    result.localized = std::move(localized); result.accepted = true;
    return result;
}

// $255ba branches to $25178 after the detail service updates A0.
// Resolve its first nonempty bar, then reuse the existing status renderer
// and return path.
[[nodiscard]] inline DeuterosAmigaResearchStatusReturnEon
advance_deuteros_research_descriptor_status(const DeuterosResearchDescriptorServiceEon& service,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchStatusReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!service.accepted || service.original_execution_observed || !service.generation
        || service.generation != graphics.generation || !service.selection_sequence
        || service.stop_before_address != 0x25178
        || (service.record < 0x19e54U + 2U * 0x28U || service.record > 0x19e54U + 5U * 0x28U || (service.record - 0x19e54U) % 0x28U)
        || read(memory, 0x19d24, 4) != 0x19dfc
        || read(memory, 0x1f974, 4) != service.cursor_after
        || !matches(memory, 0x25178, 0xc8, "1a63c8167da3dd2af228bb3ed6b3e8f0ba5a43806d16282577038ec65d1b300c")
        || !matches(memory, 0x25298, 0x2e, "6e9c3c5355a58cac8d54251bfaef6f7f32013004aac6f301bfb90529aed352bf"))
        return reject("Deuteros Research detail status lacks its owned return");
    const auto selected = read(memory, 0x19dff, 1);
    if (!selected || (*selected < 3 || *selected > 6)
        || service.record != 0x19e54U + (*selected - 1U) * 0x28U)
        return reject("Deuteros Research detail status selection changed");
    auto next = memory;
    for (std::uint32_t bar = 0; bar < 16; ++bar) {
        const auto address = 0x19e54U + (bar / 2U) * 0x28U + (bar % 2U) * 0x280U;
        const auto identity = read(next, address, 1), progress = read(next, address + 2U, 1);
        if (!identity || !progress) return reject("Deuteros Research detail status is unowned");
        if (!*progress) continue;
        const auto color = deuteros_amiga_research_status_color_eon(
            static_cast<std::uint8_t>(*progress), (bar % 2U) != 0, *identity == *selected);
        DeuterosAmigaResearchStatusPrefixEon prefix;
        prefix.generation = service.generation; prefix.selection_sequence = service.selection_sequence;
        prefix.status_pointer = 0x19dfc; prefix.saved_d0 = static_cast<std::uint16_t>(0x2307U + (bar / 2U) * 2U);
        prefix.saved_d1 = static_cast<std::uint16_t>(prefix.saved_d0 + 0x200U);
        prefix.saved_d3 = static_cast<std::uint16_t>(*selected);
        prefix.first_value = static_cast<std::uint8_t>(*selected); prefix.color_command = color.command;
        prefix.stop_before_address = bar % 2U ? 0x25214U : 0x251d0U;
        prefix.eon_resolved = prefix.accepted = true;
        const auto scope = std::string("-descriptor-") + std::to_string(service.selection_sequence);
        if (*identity == *selected) {
            const auto write = next.apply({"deuteros-research-detail-status-color-" + std::to_string(service.generation)
                + scope, true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202b8},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, color.selected_color}}});
            if (!write.accepted) return reject(write.error);
        }
        const auto rendered = advance_deuteros_amiga_research_status_render_eon(prefix, graphics, next, scope);
        if (!rendered.accepted) return reject(rendered.error);
        result = advance_deuteros_amiga_research_status_return_eon(prefix, rendered, graphics, next);
        if (!result.accepted) return result;
        memory = std::move(next);
        return result;
    }
    return reject("Deuteros Research detail status has no nonempty bar");
}

// $252c2 calls the same detail service again after restoring the panel.
// The caller now returns to $252c6 instead of $25568.
[[nodiscard]] inline DeuterosAmigaResearchDescriptorDetailEon
advance_deuteros_research_descriptor_status_detail(const DeuterosAmigaResearchStatusBlitEon& blit,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchDescriptorDetailEon result;
    const auto stream = deuteros_research_descriptor_stream(memory);
    result.error = "Deuteros Research status detail lacks its owned caller or controls";
    if (!blit.accepted || !blit.eon_copied || blit.original_execution_observed
        || !blit.generation || blit.generation != graphics.generation || !blit.selection_sequence
        || blit.stop_before_address != 0x252c2
        || (blit.selected_record < 0x19e54U + 2U * 0x28U || blit.selected_record > 0x19e54U + 5U * 0x28U
            || (blit.selected_record - 0x19e54U) % 0x28U)
        || read(memory, 0x19dff, 1) != (blit.selected_record - 0x19e54U) / 0x28U + 1U
        || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x252c2, 4, "fafdf397a8d320e90d7df2ebdbc9df7e786b47b5ec285322589409257a764976")
        || !matches(memory, 0x253ae, 0x10, "fef623842326050bdc2180f2d9c22592f78160e62323fa95ddd907fba478f105")
        || !matches(memory, 0x254f8, 0x46, "a28d3cd37e712af82d0bac74d9f7e081489b14484c192af449fdb095458ed1ff")
        || !matches_deuteros_research_descriptor_stream(memory, stream, false))
        return result;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + 5U * 0xa0U + 7U) & 0xffffU);
    if (cursor != graphics.display_base + 5U * 0xa0U + 7U) return result;
    const auto applied = memory.apply({"deuteros-research-status-detail-" + std::to_string(blit.generation)
        + "-" + std::to_string(blit.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, cursor},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, 0x1f954},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, 0x1f8ec}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = blit.generation; result.host_event_count = blit.selection_sequence;
    result.record = blit.selected_record; result.stream = stream;
    result.next_glyph = result.stream + 7U;
    result.cursor = cursor; result.foreground = 0x1f954; result.stop_before_address = 0x1fa08;
    result.status_call = result.accepted = true; result.error.clear();
    return result;
}
} // namespace eon

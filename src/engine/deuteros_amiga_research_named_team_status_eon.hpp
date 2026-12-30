#pragma once

#include "engine/deuteros_amiga_research_status_zero_return_eon.hpp"
#include "engine/deuteros_amiga_research_status_after_none_eon.hpp"
#include "engine/deuteros_amiga_research_marker_text_definitions.hpp"

namespace eon {

struct DeuterosResearchCompletedTextProjectionEon {
    bool accepted = false;
    std::uint64_t generation = 0;
    std::array<LocalizedGameText, 3> labels;
    std::array<std::uint32_t, 3> positions{};
};

struct DeuterosResearchNamedTeamStatusEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t team = 0, name_source = 0, name_cursor = 0, label_cursor = 0, value_cursor = 0;
    std::string name;
    std::array<LocalizedGameText, 2> localized;
    DeuterosResearchAfterNoneEon comparison;
    std::uint32_t previous_progress = 0;
};

// The live nonzero-team branch at $2530a prints a packed name, a skill
// label, and a numeric value before comparing the displayed status.
[[nodiscard]] inline DeuterosResearchNamedTeamStatusEon
render_deuteros_research_named_team_status(
    std::uint64_t generation, std::uint64_t sequence, std::uint32_t item, std::uint32_t progress,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view selected_language, const Translator& translator, std::string_view scope = {}) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchNamedTeamStatusEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto team = read(memory, 0x19dfc, 2);
    const bool second_team = team == 2;
    const auto record = second_team ? 0x197caU : 0x197c2U;
    const auto name_address = second_team ? 0x40cccU : 0x40cc5U;
    if (!generation || generation != graphics.generation || !sequence || !team || (*team != 1 && *team != 2)
        || !((item == 0 && progress == 0)
            || ((item >= 3 && item <= 6) && progress <= 110))
        || read(memory, 0x19d24, 4) != 0x19dfc || read(memory, 0x19dff, 1) != item
        || read(memory, 0x19dfe, 1) != progress || !read(memory, 0x19e01, 1)
        || read(memory, 0x1f974, 4) != graphics.display_base + 0x186dU
        || read(memory, 0x1f970, 4) != 0x1f8ec || read(memory, 0x1f96c, 4) != 0x1f964
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1fe54, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros named Research team lacks its owned caller or display");
    if (!matches(memory, 0x252f6, 0x3c, "4f1e199772250ab3b39f125ba87d0127c7fa303952656eed4921f25e273561ad")
        || !matches(memory, 0x240ce, 14, "dc95b1e696ac8eeeede405afafd66bf19f6546464e5a466ce98b0a512197b0f1")
        || !matches(memory, 0x1fefe, 0x24, "a8e13cba417578188ae1dd59561950cbdc2d35ae3687c80edb0d73f5f2c03761")
        || !matches(memory, 0x1ff1a, 0xa6, "b48895dd4d1316b78da60339f46cb765614edddbd67c6336c70a425648290723")
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x2534e, 0x26, "461859409fd74b2d8b1a183fa81df9ebac16719176e51a378a2b83ec21b297af"))
        return reject("Deuteros named Research team source differs");
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22;
    const std::uint32_t label_address = german ? 0x1cf34U : 0x1ce5eU;
    const std::size_t label_size = german ? 9U : 10U;
    const auto value = read(memory, record + 2U, 1);
    if ((language != 0x0c33 && !german)
        || read(memory, record, 1) != 0xc1 || read(memory, record + 1U, 1) != (second_team ? 3U : 2U)
        || !value
        || !matches(memory, 0x40b6a, 2, "6b2884fef44bd4288621a2cda9f88ca07b4808619dcf88729412a0bef080a581")
        || read(memory, 0x40b66U + (second_team ? 6U : 4U), 2) != name_address - 0x40b66U
        || !matches(memory, name_address, 7, second_team
            ? "6083842237a80f78b09e0f744d96585c671fd4fd6d0aff2273309090e1bb86f8"
            : "ea18dc118bf0a337edf7875eacb0b132366adade87c2daea245d5234698e997e")
        || read(memory, 0x1c482U + 0x7dU * 2U, 2) != label_address - 0x1c482U
        || !matches(memory, label_address, label_size + 1U, german
            ? "e3969bfabb97484568b4a16c92db46b43dd361980482645ff8d7ae385829a8c8"
            : "ae3d12911134ed35844edcea6dac6654b532a2714c14dc58aaef6ec342bd43f4"))
        return reject("Deuteros named Research team is outside the admitted descriptor");
    const auto packed = memory.read_linear_range(name_address, 7);
    const auto lower = memory.read_linear_range(0x1fede, 16);
    const auto upper = memory.read_linear_range(0x1feee, 16);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto foreground = memory.read_linear_range(0x1f964, 8);
    const auto background = memory.read_linear_range(0x1f8ec, 8);
    const auto label = memory.read_linear_range(label_address, label_size);
    if (!packed || !lower || !upper || !font || !foreground || !background || !label)
        return reject("Deuteros named Research team text is unowned");
    bool alternate = false, terminated = false;
    std::string name;
    for (const auto byte : *packed) {
        for (const auto nibble : {static_cast<unsigned>(byte >> 4U), static_cast<unsigned>(byte & 15U)}) {
            if (!nibble) { terminated = true; break; }
            if (nibble == 1) { alternate = !alternate; continue; }
            const auto glyph = (alternate ? *upper : *lower)[nibble];
            const auto value = glyph - (name.empty() ? 0x20 : 0);
            if (value < 0x20 || value > 0x7e || name.size() >= 16)
                return reject("Deuteros named Research team glyph differs");
            name.push_back(static_cast<char>(value));
        }
        if (terminated) break;
    }
    if (!terminated || name != (second_team ? "Straker " : "Jackson "))
        return reject("Deuteros named Research team name differs");
    try {
        result.localized[0] = localize_game_text(Game::deuteros, Platform::amiga,
            deuteros_research_marker_disk_hash, name, selected_language, translator);
        result.localized[1] = localize_game_text(Game::deuteros, Platform::amiga,
            deuteros_research_marker_disk_hash, std::string(label->begin(), label->end()), selected_language, translator);
    } catch (const std::exception& error) { return reject(error.what()); }
    if (result.localized[0].id != (second_team ? "deuteros.amiga.research.status-straker" : "deuteros.amiga.research.status-jackson")
        || result.localized[0].source_offset != (second_team ? 0x9bcccU : 0x9bcc5U)
        || result.localized[1].id != (german ? "deuteros.amiga.research.status-technician-german"
                                            : "deuteros.amiga.research.status-technician")
        || result.localized[1].source_offset != (german ? 0x16732U : 0x77e5eU))
        return reject("Deuteros named Research team skill localization differs");
    const auto displayed = read(memory, 0x19e01, 1);
    if (!displayed) return reject("Deuteros named Research cached status is unowned");
    result.previous_progress = *displayed;
    const auto base = graphics.display_base;
    const auto name_pos = base + 0x186dU, label_pos = base + 0x19abU, value_pos = base + 0x1aedU;
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-research-named-team-"
        + std::to_string(generation) + "-" + std::to_string(sequence) + std::string(scope), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t v) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, v});
    };
    const auto draw = [&](std::uint32_t position, std::span<const std::uint8_t> glyphs) {
        if (position < base || position - base >= 0x1f40U
            || (position - base) % 0x28U + glyphs.size() > 0x28U
            || (position - base) / 0x28U + 8U > 200U) return false;
        for (std::size_t x = 0; x < glyphs.size(); ++x) {
            if (glyphs[x] < 0x20 || glyphs[x] > 0x7e) return false;
            for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = position + x + row * 0x28U + plane * 0x1f40U;
                if (!next.read_linear_range(address, 1)) return false;
                const auto bits = (*font)[(glyphs[x] - 0x20U) * 8U + row];
                add(static_cast<std::uint32_t>(address), MemoryTransferElementWidth::byte,
                    static_cast<std::uint8_t>(((*background)[plane * 2U + 1U] & ~bits)
                        | ((*foreground)[plane * 2U + 1U] & bits)));
            }
        }
        return true;
    };
    const auto hundreds = *value / 100U, tens = (*value / 10U) % 10U;
    const std::array<std::uint8_t, 3> digits{
        static_cast<std::uint8_t>(hundreds ? '0' + hundreds : ' '),
        static_cast<std::uint8_t>(hundreds || tens ? '0' + tens : ' '),
        static_cast<std::uint8_t>('0' + *value % 10U)};
    if (!draw(name_pos, std::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>(name.data()), name.size()))
        || !draw(label_pos, *label) || !draw(value_pos, digits))
        return reject("Deuteros named Research team display destination is unowned");
    using Width = MemoryTransferElementWidth;
    add(0x1f970, Width::longword, 0x1f8ec); add(0x1f96c, Width::longword, 0x1f964);
    add(0x1f974, Width::longword, value_pos + 3U); add(0x1f98c, Width::byte, 0);
    add(0x1fe54, Width::byte, 0);
    const auto applied = next.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = generation; result.selection_sequence = sequence;
    result.team = *team; result.name_source = name_address; result.name = std::move(name);
    result.name_cursor = name_pos; result.label_cursor = label_pos; result.value_cursor = value_pos;
    result.comparison.accepted = true; result.comparison.generation = generation;
    result.comparison.selection_sequence = sequence;
    result.comparison.status_pointer = 0x19dfc;
    result.comparison.path = progress != *displayed ? DeuterosResearchAfterNonePath::restart_status
        : progress == 2 ? DeuterosResearchAfterNonePath::status_marker
                                         : DeuterosResearchAfterNonePath::return_to_caller;
    if (progress != *displayed) {
        const auto update = next.apply({"deuteros-named-status-cache-" + std::to_string(generation)
            + "-" + std::to_string(sequence) + std::string(scope), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, Width::byte,
            NativeRuntimeByteOrder::big_endian, progress}}});
        if (!update.accepted) return reject(update.error);
    }
    result.comparison.stop_before_address = progress != *displayed ? 0x25298 : progress == 2 ? 0x25374 : 0x25372;
    result.accepted = true; memory = std::move(next);
    return result;
}

[[nodiscard]] inline DeuterosResearchNamedTeamStatusEon
advance_deuteros_research_named_team_status(
    const DeuterosAmigaResearchStatusZeroReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view selected_language, const Translator& translator, std::string_view scope = {}) {
    using namespace deuteros_action_button_detail;
    const auto team = read(memory, 0x19dfc, 2);
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || previous.stop_before_address != 0x2530a || !team || (*team != 1 && *team != 2)
        || previous.descriptor != 0x197c2U + (*team - 1U) * 8U
        || read(memory, 0x1f974, 4) != previous.cursor) {
        DeuterosResearchNamedTeamStatusEon rejected;
        rejected.error = "Deuteros named Research team lacks its owned zero return";
        return rejected;
    }
    return render_deuteros_research_named_team_status(previous.generation, previous.selection_sequence,
        0, 0, graphics, memory, selected_language, translator, scope);
}

} // namespace eon

#pragma once

#include "engine/deuteros_amiga_owned_title_selector.hpp"
#include "engine/deuteros_amiga_title_planar_command_eon_compatibility_service.hpp"
#include "game_text_localization.hpp"
#include "i18n.hpp"

#include <algorithm>
#include <array>
#include <span>

namespace eon {

// This checkpoint describes Eon's execution of the original English
// pre-copy prompt. It contains no keyboard observation or language choice.
struct DeuterosAmigaLanguagePromptEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stream_address = 0x1e4a1;
    std::uint32_t destination = 0;
    std::array<std::uint32_t, 3> label_destinations{};
    std::array<std::uint32_t, 3> next_commands{};
    std::uint32_t stop_before_address = 0x389b0;
    std::uint32_t next_call_target = 0x1f238;
    std::uint32_t next_call_return = 0x389b6;
    bool eon_render_completed = false;
    bool original_key_observed = false;
    bool language_selected = false;
};

struct DeuterosAmigaLanguagePromptEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaLanguagePromptEonCheckpoint checkpoint;
};

// Commit only after every source, cursor, glyph and return check succeeds.
// The caller must establish the loader's zero-selector boundary first.
[[nodiscard]] inline DeuterosAmigaLanguagePromptEonResult
advance_deuteros_amiga_owned_language_prompt(
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const std::span<const AdmittedGameText> admitted, NativeRuntimeMemory& memory) {
    DeuterosAmigaLanguagePromptEonResult result;
    const auto reject = [&result](const std::string& error) {
        result.error = error;
        return result;
    };
    const auto word = memory.read_linear_range(0x12fd8, 2);
    if (!word || (*word)[0] != 0 || (*word)[1] != 0 || !graphics.generation)
        return reject("Deuteros language prompt requires the owned zero selector");
    const std::array<std::string_view, 3> keys{
        "deuteros.amiga.language.english", "deuteros.amiga.language.french",
        "deuteros.amiga.language.german"};
    std::array<const AdmittedGameText*, 3> labels{};
    for (std::size_t i = 0; i < keys.size(); ++i) {
        const auto it = std::ranges::find(admitted, keys[i], &AdmittedGameText::id);
        if (it == admitted.end()) return reject("Deuteros language prompt text is not admitted");
        labels[i] = &*it;
    }
    const auto dispatch = evaluate_deuteros_amiga_title_prompt_dispatch(memory);
    if (!dispatch || dispatch->stream_address != 0x1e4a1 || dispatch->opcode != 0x16)
        return reject("Deuteros pre-copy prompt dispatch is not owned");
    using Service = DeuterosAmigaTitlePlanarCommandEonCompatibilityService;
    auto next = memory;
    const Translator english;
    const auto prefix = Service::advance_pre_copy_prompt_prefix(*dispatch, graphics, next);
    if (!prefix.accepted) return reject(prefix.error);
    const auto spacing = Service::advance_pre_copy_prompt_spacing(prefix, graphics, next);
    if (!spacing.accepted) return reject(spacing.error);
    std::array<DeuterosAmigaTitlePromptLabelEonResult, 3> rows;
    rows[0] = Service::advance_pre_copy_prompt_label(spacing, *labels[0], "en", english,
        graphics, next);
    if (!rows[0].accepted) return reject(rows[0].error);
    for (std::size_t i = 1; i < rows.size(); ++i) {
        rows[i] = Service::advance_next_pre_copy_prompt_label(rows[i - 1], *labels[i - 1],
            *labels[i], "en", english, graphics, next);
        if (!rows[i].accepted) return reject(rows[i].error);
    }
    const auto end = Service::finish_pre_copy_prompt(rows.back(), *labels.back(), "en",
        english, graphics, next);
    if (!end.accepted) return reject(end.error);
    result.checkpoint.generation = graphics.generation;
    result.checkpoint.destination = prefix.destination;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        result.checkpoint.label_destinations[i] = rows[i].destination;
        result.checkpoint.next_commands[i] = rows[i].next_command;
    }
    result.checkpoint.stop_before_address = end.caller_return;
    result.checkpoint.next_call_target = end.next_call_target;
    result.checkpoint.next_call_return = end.next_call_return;
    result.checkpoint.eon_render_completed = true;
    result.checkpoint.original_key_observed = end.original_key_observed;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

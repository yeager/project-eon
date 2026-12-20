#pragma once

#include "engine/millennium_dos_f4_label_presentation.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $15f resolves to the bulletin heading in the English 2200AD4 bank.
// The native stream advances its offset after each committed glyph.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation>
millennium_dos_f5_bulletin_presentation(const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, std::span<const AdmittedGameText> admitted) {
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !(sequence.map_function_five || sequence.busy_bulletin_active)
        || !sequence.map_navigation
        || !(((sequence.f5_bulletin_heading || sequence.f5_bulletin_prompt) && sequence.next_instruction == 0x067b
                && sequence.next_target == 0x05f7)
            || ((sequence.next_instruction == 0xbe3c || sequence.next_instruction == 0xbeae)
            && !sequence.next_target) || (sequence.map_function_five
                && (sequence.next_instruction == 0x759c || sequence.next_instruction == 0x759f))
            || ((sequence.busy_bulletin_active || sequence.map_function_five)
                && (sequence.bulletin_record_phase || sequence.next_instruction == 0xbea0
                    || sequence.next_instruction == 0xbea2 || sequence.next_instruction == 0x73f4
                    || sequence.next_instruction == 0x73fe)))) return std::nullopt;
    const auto byte = [&](std::uint16_t segment, std::uint16_t at) {
        return memory.read_dos_owned_byte(segment, at);
    };
    const auto lo = byte(sequence.game_segment, 0x0116), hi = byte(sequence.game_segment, 0x0117);
    if (!lo || !hi) return std::nullopt;
    const auto bank = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    if (!bank || ((sequence.f5_bulletin_heading || sequence.f5_bulletin_prompt) && sequence.helper_segment != bank)
        || byte(bank, 0x02be) != 0xa9 || byte(bank, 0x02bf) != 0x1d) return std::nullopt;
    const auto token = std::ranges::find_if(admitted, [](const AdmittedGameText& text) {
        return text.id == "millennium.dos.f5.bulletin-board" && text.source_language == "en"
            && text.source_leaf == "2200AD4.BIN"
            && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && text.source_offset == 7600 && text.source_size == 15 && text.original_text.size() == 15;
    });
    if (token == admitted.end()) return std::nullopt;
    std::array<std::uint8_t, 7> prefix{};
    for (unsigned i = 0; i < prefix.size(); ++i) {
        const auto value = byte(bank, static_cast<std::uint16_t>(0x1da9U + i));
        if (!value) return std::nullopt;
        prefix[i] = *value;
    }
    if (to_hex(sha256(prefix)) != "fa655b82cfe51ec0433e56e67add88f4f160e67573082846eaac54a9c4e32f78")
        return std::nullopt;
    for (unsigned i = 0; i < token->source_size; ++i)
        if (byte(bank, static_cast<std::uint16_t>(7600U + i))
            != static_cast<std::uint8_t>(token->original_text[i])) return std::nullopt;
    const unsigned drawn = sequence.f5_bulletin_heading
        ? std::clamp<unsigned>(sequence.helper_offset, 7600U, 7615U) - 7600U : 15U;
    MillenniumDosF4LabelPresentation view;
    view.generation = sequence.generation;
    if (drawn) view.selected_text.push_back({*token, 32, 40, 240, 8,
        static_cast<std::uint16_t>(drawn * 16U), 14, 0, drawn == 15});
    if (sequence.f5_bulletin_prompt || sequence.next_instruction == 0xbeae
        || (sequence.map_function_five && (sequence.next_instruction == 0x759c || sequence.next_instruction == 0x759f))
        || (sequence.busy_bulletin_active && (sequence.next_instruction == 0x73f4 || sequence.next_instruction == 0x73fe))) {
        const auto prompt = std::ranges::find_if(admitted, [](const AdmittedGameText& text) {
            return text.id == "millennium.dos.f5.left-continue" && text.source_language == "en"
                && text.source_leaf == "2200AD4.BIN"
                && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && text.source_offset == 10996 && text.source_size == 32 && text.original_text.size() == 32;
        });
        std::array<std::uint8_t, 5> prompt_prefix{};
        if (prompt == admitted.end() || byte(bank, 0x030c) != 0xef || byte(bank, 0x030d) != 0x2a)
            return std::nullopt;
        for (unsigned i = 0; i < prompt_prefix.size(); ++i) {
            const auto value = byte(bank, static_cast<std::uint16_t>(0x2aefU + i));
            if (!value) return std::nullopt;
            prompt_prefix[i] = *value;
        }
        if (to_hex(sha256(prompt_prefix)) != "f1dfa2af4fc24656038d6129414873dbfa3e3f22273e85f4bc1d2f8b7f3248c7")
            return std::nullopt;
        for (unsigned i = 0; i < prompt->source_size; ++i)
            if (byte(bank, static_cast<std::uint16_t>(10996U + i))
                != static_cast<std::uint8_t>(prompt->original_text[i])) return std::nullopt;
        const unsigned count = sequence.f5_bulletin_prompt
            ? std::clamp<unsigned>(sequence.helper_offset, 10996U, 11028U) - 10996U : 32U;
        if (count) view.selected_text.push_back({*prompt, 32, 112, 512, 8,
            static_cast<std::uint16_t>(count * 16U), 14, 0, count == 32});
    }
    return view;
}

} // namespace eon

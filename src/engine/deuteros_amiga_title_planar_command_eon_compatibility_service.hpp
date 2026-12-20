#pragma once

#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace eon {
struct DeuterosAmigaTitlePromptDispatch;
struct AdmittedGameText;
class Translator;

struct DeuterosAmigaTitlePlanarCommandEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t opcode = 0x20;
    std::uint32_t command_address = 0x1cc82;
    std::uint32_t service_call_address = 0x1fac2;
    std::uint32_t service_target_address = 0x1fbe6;
    std::array<std::uint32_t, 32> write_addresses{};
    std::array<std::uint8_t, 32> write_values{};
    std::uint32_t pointer_cell_address = 0x1f974;
    std::uint32_t pointer_before = 0;
    std::uint32_t pointer_delta = 0;
    std::uint32_t pointer_after = 0;
    std::uint32_t stop_before_address = 0x1fac6;
    bool detached_eon_candidate = true;
    bool original_action_acceptance_observed = false;
    bool gameplay_action_selection = false;
    std::string provenance = "eon-native-detached-zero-mode-planar-write";
};

struct DeuterosAmigaTitlePlanarCommandEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitlePlanarCommandEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct DeuterosAmigaTitlePlanarRunEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t first_command = 0x1cc82;
    std::uint32_t next_command = 0x1cc8b;
    std::uint32_t pointer_before = 0, pointer_after = 0;
    std::uint8_t command_count = 0, next_opcode = 0;
    bool detached_eon_candidate = true;
    bool original_action_acceptance_observed = false;
    bool command_eight_applied = false;
    bool command_end_reached = false;
    bool initializer_dispatcher_return_reached = false;
    std::uint32_t initializer_next_d0 = 0;
    std::uint32_t initializer_table_target = 0;
    std::uint8_t initializer_operation = 0;
    std::uint8_t initializer_dispatch_byte = 0;
    bool initializer_rendered = false;
    std::uint32_t initializer_render_pointer_after = 0;
    std::uint8_t initializer_first_nibble = 0;
    std::uint8_t initializer_second_nibble = 0;
    bool initializer_table_dispatched = false;
    std::uint32_t command_eight_pointer_before = 0, command_eight_pointer_after = 0;
};

struct DeuterosAmigaTitlePlanarRunEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitlePlanarRunEonCheckpoint checkpoint;
};

struct DeuterosAmigaTitleCommandEightEonResult {
    bool accepted = false;
    std::string error;
    std::uint32_t pointer_before = 0, pointer_after = 0;
    std::uint32_t next_command = 0x1cc8c;
};

struct DeuterosAmigaTitleCommandEndEonResult {
    bool accepted = false;
    std::string error;
    std::uint32_t command_address = 0x1cc8c;
    std::uint32_t caller_return = 0x404fe;
    bool original_action_acceptance_observed = false;
};

struct DeuterosAmigaTitleInitializerDispatcherReturnEonResult {
    bool accepted = false;
    std::string error;
    std::uint32_t dispatcher_return = 0x20e70;
    std::uint32_t restored_d0 = 0;
    std::uint32_t next_d0 = 0;
    std::uint32_t next_call = 0x20e7a;
    std::uint32_t next_target = 0x1ff08;
    bool detached_eon_candidate = true;
    bool original_return_observed = false;
};

struct DeuterosAmigaTitleTableDispatchEonResult {
    bool accepted = false;
    std::string error;
    std::uint32_t target = 0;
    std::uint8_t operation = 0;
    std::uint8_t data_byte = 0, first_nibble = 0, second_nibble = 0;
    std::uint32_t next_instruction = 0;
    std::optional<std::uint8_t> translated_byte;
    std::optional<std::uint32_t> next_helper;
};

struct DeuterosAmigaTitleGlyphEonResult {
    bool accepted = false;
    std::string error;
    std::uint32_t pointer_after = 0;
    std::array<std::uint32_t, 32> addresses{};
    std::array<std::uint8_t, 32> values{};
};

struct DeuterosAmigaTitlePromptPairEonResult {
    bool accepted = false;
    std::string error;
    std::array<DeuterosAmigaTitleGlyphEonResult, 2> glyphs;
};

struct DeuterosAmigaTitlePromptPrefixEonResult {
    bool accepted = false;
    std::string error;
    std::uint32_t destination = 0;
    std::uint32_t next_command = 0;
    DeuterosAmigaTitleGlyphEonResult first_glyph;
};

struct DeuterosAmigaTitlePromptSpacingEonResult {
    bool accepted = false;
    std::string error;
    std::uint32_t next_command = 0;
    std::array<DeuterosAmigaTitleGlyphEonResult, 2> glyphs;
};

struct DeuterosAmigaTitlePromptLabelEonResult {
    bool accepted = false;
    std::string error;
    std::string text_key;
    std::string displayed_text;
    std::uint32_t destination = 0;
    std::uint32_t pointer_after = 0;
    std::uint32_t next_command = 0;
};

struct DeuterosAmigaTitlePromptReturnEonResult {
    bool accepted = false;
    std::string error;
    std::uint32_t interpreter_terminator = 0x1e4ca;
    std::uint32_t caller_return = 0x389b0;
    std::uint32_t next_call_target = 0x1f238;
    std::uint32_t next_call_return = 0x389b6;
    std::uint16_t restored_d0_low_word = 0x19e;
    bool original_key_observed = false;
};

struct DeuterosAmigaTitlePromptClearEonResult {
    bool accepted = false;
    std::string error;
    std::uint32_t stream_address = 0x1daf0;
    std::uint32_t next_instruction = 0x389fa;
};

// Applies only the hash-locked opcode-$20 zero/zero route to an already
// detached Eon branch. This does not execute the visible click or create
// guest-observation records.
class DeuterosAmigaTitlePlanarCommandEonCompatibilityService {
public:
    static constexpr std::string_view dispatcher_sha256 =
        "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb";
    static constexpr std::string_view interpreter_sha256 =
        "9f3ee558ee309d4f8b5f73ee11ac085fa9d11510c7536180ee515f40b01546ef";
    static constexpr std::string_view zero_route_sha256 =
        "14bad66df34c5d4200afe7ba9cef8ac114afaf31d9be133d428c1af727c0fe89";
    static constexpr std::string_view command_stream_sha256 =
        "4ab1f73ebb6abe3ed3eb4bf093c268c6019bf834fedd00ba19201bd0b9b897f5";

    [[nodiscard]] static DeuterosAmigaTitlePlanarCommandEonResult advance(
        const DeuterosAmigaTitleInitializerEonCheckpoint& candidate,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics,
        const NativeRuntimeMemory& active_memory,
        NativeRuntimeMemory& detached_branch_memory);
    [[nodiscard]] static DeuterosAmigaTitlePlanarRunEonResult advance_repeated_opcode(
        const DeuterosAmigaTitlePlanarCommandEonCheckpoint& first,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics,
        const NativeRuntimeMemory& active_memory, NativeRuntimeMemory& detached_branch_memory);
    [[nodiscard]] static DeuterosAmigaTitleCommandEightEonResult advance_command_eight(
        const DeuterosAmigaTitlePlanarRunEonCheckpoint& run,
        const NativeRuntimeMemory& active_memory, NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitleCommandEndEonResult finish_command_stream(
        const DeuterosAmigaTitlePlanarRunEonCheckpoint& run, const NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitleInitializerDispatcherReturnEonResult
    advance_initializer_dispatcher_return(
        const DeuterosAmigaTitleInitializerEonCheckpoint& initializer,
        const DeuterosAmigaTitlePlanarRunEonCheckpoint& run, const NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitleTableDispatchEonResult advance_initializer_table_dispatch(
        const DeuterosAmigaTitlePlanarRunEonCheckpoint& run, const NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitleGlyphEonResult advance_initializer_glyph(
        const DeuterosAmigaTitleTableDispatchEonResult& dispatch,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitlePromptLabelEonResult advance_localized_initializer_title(
        const DeuterosAmigaTitleInitializerEonCheckpoint&, const AdmittedGameText&,
        std::string_view selected_language, const Translator&,
        const DeuterosAmigaGraphicsEonCheckpoint&, NativeRuntimeMemory&);
    [[nodiscard]] static DeuterosAmigaTitleGlyphEonResult advance_prompt_glyph(
        const DeuterosAmigaTitlePromptDispatch& prompt,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitlePromptPairEonResult advance_prompt_pair(
        const DeuterosAmigaTitlePromptDispatch& prompt,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitlePromptPrefixEonResult advance_pre_copy_prompt_prefix(
        const DeuterosAmigaTitlePromptDispatch& prompt,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitlePromptSpacingEonResult advance_pre_copy_prompt_spacing(
        const DeuterosAmigaTitlePromptPrefixEonResult& prefix,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitlePromptLabelEonResult advance_pre_copy_prompt_label(
        const DeuterosAmigaTitlePromptSpacingEonResult& spacing, const AdmittedGameText& label,
        std::string_view selected_language, const Translator& translator,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitlePromptLabelEonResult advance_next_pre_copy_prompt_label(
        const DeuterosAmigaTitlePromptLabelEonResult& previous,
        const AdmittedGameText& previous_label, const AdmittedGameText& label,
        std::string_view selected_language, const Translator& translator,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitlePromptReturnEonResult finish_pre_copy_prompt(
        const DeuterosAmigaTitlePromptLabelEonResult& last,
        const AdmittedGameText& last_label, std::string_view selected_language,
        const Translator& translator, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
        const NativeRuntimeMemory& branch);
    [[nodiscard]] static DeuterosAmigaTitlePromptClearEonResult clear_pre_copy_prompt(
        const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory);
};

} // namespace eon

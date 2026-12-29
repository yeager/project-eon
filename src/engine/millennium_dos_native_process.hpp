#pragma once

#include "data/millennium_dos_game_flow.hpp"
#include "engine/millennium_dos_gx_startup_session.hpp"
#include "engine/millennium_dos_startup_memory_eon_compatibility_service.hpp"
#include "engine/millennium_dos_startup_static_data_eon_compatibility_service.hpp"
#include "engine/millennium_dos_startup_allocations_eon_compatibility_service.hpp"
#include "engine/millennium_dos_sibm_startup_eon_compatibility_service.hpp"
#include "engine/millennium_dos_sibm_voice_load_eon_service.hpp"
#include "engine/millennium_dos_post_gx_video_dispatch_eon.hpp"
#include "engine/millennium_dos_post_gx_mode_check_eon.hpp"
#include "engine/millennium_dos_post_gx_video_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_palette_eon.hpp"
#include "engine/millennium_dos_post_gx_palette_return_eon.hpp"
#include "engine/millennium_dos_post_gx_buffer_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_buffer_return_eon.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_record_load_eon.hpp"
#include "engine/millennium_dos_post_gx_record_render_eon.hpp"
#include "engine/millennium_dos_post_gx_caller_preparation_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_video_workspace_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_bridge_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_post_gx_changed_dispatch_eon.hpp"
#include "engine/millennium_dos_post_gx_changed_video_return_eon.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"
#include "engine/millennium_dos_post_gx_local_return_eon.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <cstddef>
#include <cstdint>
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <span>

namespace eon {

[[nodiscard]] inline bool is_millennium_dos_colony_panel_transition(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& next) {
    if (!prior.generation || !prior.game_segment || next.generation != prior.generation
        || next.game_segment != prior.game_segment || !prior.eon_owned || !next.eon_owned
        || prior.original_execution_observed || next.original_execution_observed
        || prior.cx != 0x71ca || next.cx != prior.cx || !next.map_navigation) return false;
    if (prior.next_instruction == 0x76e8 && prior.next_target == 0x71ca)
        return (next.next_instruction == 0x71d9 && next.next_target == 0x09fa && next.ax == prior.ax)
            || (next.next_instruction == 0x71ef && next.next_target == 0x4d2c && next.ax == 0x18);
    if (!prior.map_navigation) return false;
    if (prior.next_instruction == 0x760f && prior.next_target == 0x7256)
        return (next.next_instruction == 0x729c && !next.next_target)
            || (next.next_instruction == 0x76e9 && next.next_target == 0x0b76);
    if (prior.next_instruction == 0x729c && !prior.next_target)
        return next.next_instruction == 0x760f && next.next_target == 0x7256;
    if (prior.next_instruction == 0x71d9 && prior.next_target == 0x09fa)
        return next.ax == prior.ax
            && ((next.next_instruction == 0x71d9 && next.next_target == 0x09fa)
                || (next.next_instruction == 0x76e9 && next.next_target == 0x0b76));
    if (prior.next_instruction == 0x71ef && prior.next_target == 0x4d2c && prior.ax == 0x18)
        return next.next_instruction == 0x71f5 && next.next_target == 0x4d36 && next.ax == 0x19;
    if (prior.next_instruction == 0x71f5 && prior.next_target == 0x4d36 && prior.ax == 0x19)
        return next.next_instruction == 0x7218 && next.next_target == 0x72b5 && next.ax == prior.ax;
    if (prior.next_instruction == 0x7218 && prior.next_target == 0x72b5)
        return (next.next_instruction == 0x72e1 && next.next_target == 0x06c3
                && next.ax == 0x0f && prior.ax == 0x19)
            || (next.next_instruction == 0x7220 && next.next_target == 0x0b76 && next.ax == prior.ax);
    if (prior.next_instruction == 0x72e1 && prior.next_target == 0x06c3)
        return (prior.ax == 0x0e || prior.ax == 0x0f)
            && next.next_instruction == 0x72e5 && next.next_target == 0x073c
            && (next.ax >> 8U) >= 7 && (next.ax >> 8U) <= 16
            && (next.ax & 0xffU) >= 4 && (next.ax & 0xffU) <= 28
            && ((next.ax & 0xffU) - 4U) % 12U == 0
            && prior.ax == (((next.ax >> 8U) & 1U) ? 0x0f : 0x0e);
    if (prior.next_instruction == 0x72e5 && prior.next_target == 0x073c)
        return (prior.ax >> 8U) >= 7 && (prior.ax >> 8U) <= 16
            && (prior.ax & 0xffU) >= 4 && (prior.ax & 0xffU) <= 28
            && ((prior.ax & 0xffU) - 4U) % 12U == 0
            && next.next_instruction == 0x72f3 && next.next_target == 0x0666;
    if (prior.next_instruction == 0x72f3 && prior.next_target == 0x0666)
        return (next.next_instruction == 0x72e1 && next.next_target == 0x06c3
                && (next.ax == 0x0e || next.ax == 0x0f))
            || (next.next_instruction == 0x72f8 && !next.next_target && next.ax == prior.ax);
    if (prior.next_instruction == 0x72f8 && !prior.next_target)
        return next.next_instruction == 0x760f && next.next_target == 0x7256
            || (next.next_instruction == 0x7220 && next.next_target == 0x0b76 && next.ax == 0x19);
    if (prior.next_instruction == 0x7220 && prior.next_target == 0x0b76)
        return next.ax == prior.ax
            && ((next.next_instruction == 0x7220 && next.next_target == 0x0b76)
                || (next.next_instruction == 0x76e9 && next.next_target == 0x0b76));
    return false;
}

[[nodiscard]] inline bool is_millennium_dos_industry_panel_detail_transition(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& next) {
    if (!prior.generation || !prior.game_segment || next.generation != prior.generation
        || next.game_segment != prior.game_segment || !prior.eon_owned || !next.eon_owned
        || prior.original_execution_observed || next.original_execution_observed
        || !prior.map_navigation || !next.map_navigation || prior.cx != 0x7521 || next.cx != prior.cx
        || next.industry_panel_saved_bx != prior.industry_panel_saved_bx) return false;
    if (prior.next_instruction == 0x7575 && prior.next_target == 0x05ce)
        return next.next_instruction == 0x757e && next.next_target == 0x06dc
            && next.ax == static_cast<std::uint8_t>(next.industry_panel_saved_word);
    if (next.industry_panel_saved_word != prior.industry_panel_saved_word) return false;
    struct Step { std::uint16_t from, service, to, target; };
    constexpr Step steps[] = {
        {0x7550,0x06e2,0x7558,0x05ce}, {0x7558,0x05ce,0x755e,0x06dc},
        {0x755e,0x06dc,0x7561,0x05ce}, {0x7561,0x05ce,0x7569,0x06dc},
        {0x7569,0x06dc,0x756c,0x05ce}, {0x756c,0x05ce,0x7572,0x06dc},
        {0x7572,0x06dc,0x7575,0x05ce}, {0x757e,0x06dc,0x7583,0x077e},
        {0x7583,0x077e,0x758b,0x070a}, {0x758b,0x070a,0x7590,0x077e},
        {0x7590,0x077e,0x7593,0x0b9d}, {0x7593,0x0b9d,0x7596,0x4bf7},
        {0x7596,0x4bf7,0x76e9,0x0b76}
    };
    for (const auto& step : steps) {
        if (prior.next_instruction != step.from || prior.next_target != step.service
            || next.next_instruction != step.to || next.next_target != step.target) continue;
        if (step.to == 0x7569 && next.ax > 0xff) return false;
        if (step.to == 0x7583 && next.ax != 0x2e) return false;
        if (step.to == 0x758b && next.ax != (prior.industry_panel_saved_word >> 8U)) return false;
        if (step.to == 0x7590 && next.ax != 0x25) return false;
        return true;
    }
    return false;
}

[[nodiscard]] inline bool is_millennium_dos_industry_panel_prefix_transition(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& next) {
    if (!prior.generation || !prior.game_segment || next.generation != prior.generation
        || next.game_segment != prior.game_segment || !prior.eon_owned || !next.eon_owned
        || prior.original_execution_observed || next.original_execution_observed
        || prior.cx != 0x7521 || next.cx != prior.cx || !next.map_navigation) return false;
    if (!prior.map_navigation && prior.next_instruction == 0x76e8 && prior.next_target == 0x7521)
        return (next.next_instruction == 0x76e9 && next.next_target == 0x0b76 && next.ax)
            || (next.next_instruction == 0x752e && next.next_target == 0x4d2c && next.ax == 0x1d);
    if (!prior.map_navigation) return false;
    if (prior.next_instruction == 0x752e && prior.next_target == 0x4d2c && prior.ax == 0x1d)
        return next.next_instruction == 0x7534 && next.next_target == 0x073c && next.ax == 0x0612;
    if (prior.next_instruction == 0x7534 && prior.next_target == 0x073c && prior.ax == 0x0612)
        return next.next_instruction == 0x753a && next.next_target == 0x0666 && next.ax == 0x012a;
    if (prior.next_instruction == 0x753a && prior.next_target == 0x0666 && prior.ax == 0x012a)
        return next.next_instruction == 0x754a && next.next_target == 0x0666
            && next.ax >= 0x01a2 && next.ax <= 0x02a1;
    if (prior.next_instruction == 0x754a && prior.next_target == 0x0666
        && prior.ax >= 0x01a2 && prior.ax <= 0x02a1)
        return next.next_instruction == 0x7550 && next.next_target == 0x06e2
            && next.industry_panel_saved_bx == prior.industry_panel_saved_bx;
    return false;
}

// The file error calls retain the active Save/Load panel until $c980.
// The host must service each call before committing its return.
[[nodiscard]] inline bool is_millennium_dos_file_error_transition(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& next) {
    if (!prior.generation || !prior.game_segment || next.generation != prior.generation
        || next.game_segment != prior.game_segment || !prior.eon_owned || !next.eon_owned
        || prior.original_execution_observed || next.original_execution_observed
        || !prior.map_navigation || !next.map_navigation || next.cx != prior.cx
        || (prior.cx != 0x7511 && prior.cx != 0x7519)) return false;
    if (!prior.next_target && ((prior.cx == 0x7511 && prior.next_instruction == 0xc652)
        || (prior.cx == 0x7519 && prior.next_instruction == 0xc657)))
        return next.next_instruction == 0xc668 && !next.next_target
            && (prior.cx == 0x7511 ? next.ax == 0x187 : (next.ax == 0x188 || next.ax == 0x18a));
    if (prior.next_instruction == 0xc668 && !prior.next_target)
        return next.next_instruction == 0xc66c && next.next_target == 0x0666
            && next.ax == prior.ax
            && (prior.cx == 0x7511 ? prior.ax == 0x187 : (prior.ax == 0x188 || prior.ax == 0x18a));
    if (prior.next_instruction == 0xc66c && prior.next_target == 0x0666)
        return (prior.cx == 0x7511 ? prior.ax == 0x187 : (prior.ax == 0x188 || prior.ax == 0x18a))
            && next.next_instruction == 0xc66f && next.next_target == 0x0596;
    if (prior.next_instruction == 0xc66f && prior.next_target == 0x0596)
        return next.next_instruction == 0xc672 && next.next_target == 0x0b9d;
    if (prior.next_instruction == 0xc672 && prior.next_target == 0x0b9d)
        return next.next_instruction == 0xc980 && !next.next_target;
    if (prior.next_instruction == 0xc980 && !prior.next_target)
        return next.next_instruction == 0xc989 && next.next_target == 0x4d36 && next.ax == 0x23;
    // Error reentry jumps to $c980. Its $ca37 RET consumes the outer
    // dispatcher return, bypassing the initial $742b activation.
    if (prior.next_instruction == 0xca37 && !prior.next_target
        && prior.si == 0xc652 && prior.dx == 0x0c04 && prior.ax == 0x189 && !prior.remaining)
        return next.next_instruction == 0x76e9 && next.next_target == 0x0b76
            && next.si == prior.si && next.dx == prior.dx && next.ax == prior.ax && !next.remaining;
    return false;
}

[[nodiscard]] inline bool is_millennium_dos_file_panel_init_color_transition(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& next) {
    if (!prior.generation || !prior.game_segment || next.generation != prior.generation
        || next.game_segment != prior.game_segment || !prior.eon_owned || !next.eon_owned
        || prior.original_execution_observed || next.original_execution_observed
        || !prior.map_navigation || !next.map_navigation || next.cx != prior.cx
        || (prior.cx != 0x7415 && prior.cx != 0x7511 && prior.cx != 0x7519)) return false;
    if (prior.next_instruction == 0xc9a4 && prior.next_target == 0x0666
        && (prior.ax == 0x184 || prior.ax == 0x185))
        return next.next_instruction == 0xc9a9 && next.next_target == 0x06cf && next.ax == 7;
    if (prior.next_instruction == 0xc9a9 && prior.next_target == 0x06cf && prior.ax == 7)
        return next.next_instruction == 0xc9bb && next.next_target == 0x053a
            && next.dx == 0xc60c && next.remaining == 4;
    return false;
}

// One manually recompiled, hash-bound continuation of the English DOS game.
// It never decodes arbitrary x86 and cannot cross a native call by itself.
enum class MillenniumDosNativeProcessState {
    startup_first_private_interrupt,
    startup_selected_private_interrupt,
    startup_local_return_boundary,
    startup_palette_interrupt_boundary,
    startup_palette_interrupt_return_observed,
    startup_palette_loop_return_boundary,
    startup_palette_caller_return_boundary,
    startup_dos_memory_interrupt_boundary,
    startup_game_data_open_boundary,
    startup_game_data_allocation_boundary,
    startup_mode_file_open_boundary,
    startup_mode_file_close_call_boundary,
    startup_mode_file_get_vector_boundary,
    startup_mode_file_vector_installed,
    startup_tail_mode_call_boundary,
    startup_int95_boundary,
    startup_sibm_voice_load_boundary,
    startup_sibm_voices_loaded,
    startup_post_voice_call,
    startup_post_voice_video_return,
    startup_post_voice_static_data_loaded,
    startup_post_voice_gx_loaded,
    startup_post_gx_private_interrupt,
    startup_post_gx_video_helper,
    startup_post_gx_video_helper_return,
    startup_post_gx_display_clear,
    startup_post_gx_selector_complete,
    startup_post_gx_overlay_complete,
    startup_post_gx_game_init,
    startup_post_gx_buffer,
    startup_post_gx_cassette_complete,
    startup_post_gx_local_state,
    startup_post_gx_local_record,
    startup_post_gx_timer_hook,
    startup_post_gx_keyboard_hook,
    startup_post_gx_directory,
    startup_post_gx_mode_checked,
    startup_post_gx_video_setup,
    startup_post_gx_palette_complete,
    startup_post_gx_palette_return,
    startup_post_gx_buffer_setup,
    startup_post_gx_buffer_return,
    startup_post_gx_index_setup,
    startup_post_gx_record_loaded,
    startup_post_gx_record_rendered,
    startup_post_gx_caller_prepared,
    startup_post_gx_mcga_prefix,
    startup_post_gx_mcga_caller,
    startup_post_gx_mcga_copied,
    startup_post_gx_ega_bridged,
    startup_post_gx_ega_copied,
    startup_post_gx_ega_returned,
    startup_post_gx_changed_dispatched,
    startup_post_gx_changed_video_returned,
    startup_post_gx_final_video_returned,
    startup_post_gx_mcga_video_boundary,
    startup_post_gx_mcga_workspace,
    startup_post_gx_mcga_workspace_cleared,
    startup_post_gx_mcga_workspace_accumulated,
    startup_post_gx_mcga_dac_pending,
    startup_post_gx_mcga_dac_returned,
    startup_post_gx_mcga_handler_return,
    startup_post_gx_mcga_dispatcher_return,
    startup_post_gx_mcga_interrupt_return,
    startup_post_gx_local_returned,
    startup_post_gx_table_call_prepared,
    startup_post_gx_table_prefix_executed,
    startup_post_gx_drawing_prefix_executed,
    startup_post_gx_table_loop_executed,
    startup_post_gx_sequence_prepared,
    gx_private_interrupt,
    gx_mode_byte,
    gx_adapter_return,
    gx_post_overlay_call_return,
    gx_post_overlay_mode_byte,
    gx_post_overlay_private_interrupt,
};

enum class MillenniumDosNativeBoundaryKind {
    private_interrupt,
    bios_interrupt,
    observed_bios_interrupt_return,
    runtime_byte,
    native_call_return,
    native_call,
    local_return,
    dos_interrupt,
    native_continuation,
};

struct MillenniumDosNativeBiosInterruptReturnObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_instruction_address = 0;
    std::uint8_t interrupt_number = 0;
    std::uint16_t return_code_segment = 0;
    std::uint16_t return_instruction_pointer = 0;
    std::uint16_t ax = 0;
    std::uint16_t flags = 0;
    constexpr bool operator==(const MillenniumDosNativeBiosInterruptReturnObservation&) const = default;
};

struct MillenniumDosNativeBoundary {
    MillenniumDosNativeBoundaryKind kind = MillenniumDosNativeBoundaryKind::private_interrupt;
    std::uint16_t address = 0;
    std::optional<std::uint8_t> interrupt;
    std::optional<std::uint16_t> runtime_byte_address;
    std::size_t ordinal = 0;
    constexpr bool operator==(const MillenniumDosNativeBoundary&) const = default;
};

struct MillenniumDosNativeStartupPaletteCallerCheckpoint {
    std::uint16_t palette_return_address = 0x047c;
    std::uint16_t caller_entry_address = 0xd1c3;
    std::uint16_t selector_address = 0xda05;
    std::uint8_t selector_value = 0;
    std::uint8_t compare_value = 0x02;
    std::uint16_t optional_store_address = 0x0107;
    std::optional<std::uint16_t> optional_store_value;
    std::uint16_t next_return_address = 0xd1d0;
    bool exact_caller_admitted = false;
    bool eon_owned_input = false;
};

struct MillenniumDosNativeStartupDosMemoryRequest {
    std::uint16_t caller_instruction_address = 0xd2e8;
    std::uint16_t callee_entry_address = 0xd1fa;
    std::uint16_t interrupt_instruction_address = 0xd201;
    std::uint16_t interrupt_return_address = 0xd203;
    std::uint16_t call_return_address = 0xd2eb;
    std::uint8_t interrupt_number = 0x21;
    std::uint8_t ah = 0x4a;
    std::optional<std::uint8_t> al;
    std::uint16_t bx = 0x1000;
    std::uint16_t es = 0;
    bool exact_executable_admitted = false;
    bool exact_continuation_admitted = false;
    bool eon_owned_request = true;
    bool original_dos_return_observed = false;
};

struct MillenniumDosStartupPostVoiceCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t process_segment = 0;
    std::uint16_t available_paragraphs = 0;
    std::uint16_t pointer_offset = 0;
    std::uint16_t pointer_segment = 0;
    std::uint16_t allocation_result_ax = 8;
    std::uint16_t free_result_ax = 9;
    std::uint16_t next_call_address = 0xd32f;
    std::uint16_t next_call_target = 0x6bf2;
    bool allocation_failed_by_eon_policy = true;
    bool free_rejected_by_eon_policy = true;
    bool original_dos_results_observed = false;
};

struct MillenniumDosStartupVideoSetupCheckpoint {
    std::uint8_t mode = 0;
    std::uint16_t cx = 0;
    std::uint16_t dx = 0;
    std::uint16_t bx = 0xffff;
    bool fallback_table_writes = false;
};

struct MillenniumDosStartupFileReadCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t destination_segment = 0;
    std::uint16_t eon_handle = 1;
    std::uint32_t byte_count = 0;
    std::string source_sha256;
    std::uint16_t next_call_address = 0xd335;
    std::uint16_t next_call_target = 0x11ce;
    bool eon_handle_closed = false;
    bool original_dos_results_observed = false;
};

// `startup()` begins only at 2200AD.EXE's independently verified entry.
// `post_gx_loader()` is a separate recovery entry and deliberately does not
// claim that the title/startup path reached it. The caller must keep both
// authenticated source spans alive for the lifetime of this object.
class MillenniumDosNativeProcess {
public:
    [[nodiscard]] static MillenniumDosNativeProcess startup(
        std::span<const std::uint8_t> game_executable);
    [[nodiscard]] static MillenniumDosNativeProcess post_gx_loader(
        std::span<const std::uint8_t> game_executable,
        std::span<const std::uint8_t> gx_overlay_executable);

    [[nodiscard]] MillenniumDosNativeProcessState state() const { return state_; }
    [[nodiscard]] MillenniumDosNativeBoundary boundary() const;

    // Observations are accepted only at the exact currently published
    // boundary. Address arguments prevent a result from being replayed at a
    // different INT, call, or native byte read.
    void observe_private_interrupt_return(std::uint16_t address, std::uint16_t ax);
    void observe_bios_interrupt_return(
        const MillenniumDosNativeBiosInterruptReturnObservation& observation);
    // Apply the native adapter's bounded AH=10h/AL=00h startup palette
    // service for the exact hash-admitted game loop. These are Eon-owned
    // register-write intents, not observed BIOS effects.
    [[nodiscard]] std::array<MillenniumDosEgaPaletteRegisterWrite, 16>
    execute_eon_startup_palette_loop();
    [[nodiscard]] MillenniumDosNativeStartupPaletteCallerCheckpoint
    execute_eon_startup_palette_caller();
    [[nodiscard]] MillenniumDosNativeStartupDosMemoryRequest
    execute_eon_startup_memory_prefix(std::uint16_t child_code_segment);
    [[nodiscard]] MillenniumDosStartupMemoryEonResult
    prepare_eon_startup_memory_continuation(
        std::uint16_t child_code_segment, MillenniumDosCompatibilityRunner& runner);
    void commit_eon_startup_memory_continuation(
        const MillenniumDosStartupMemoryEonCheckpoint& checkpoint);
    [[nodiscard]] MillenniumDosStartupStaticDataEonResult
    prepare_eon_startup_static_data_continuation(
        std::span<const std::uint8_t> exact_static_data_bytes,
        MillenniumDosCompatibilityRunner& runner) const;
    void commit_eon_startup_static_data_continuation(
        const MillenniumDosStartupStaticDataEonCheckpoint& checkpoint);
    [[nodiscard]] MillenniumDosStartupAllocationsEonResult
    prepare_eon_startup_allocations_continuation(
        std::span<const std::uint8_t> exact_gx_bytes,
        MillenniumDosCompatibilityRunner& runner) const;
    void commit_eon_startup_allocations_continuation(
        const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint);
    [[nodiscard]] MillenniumDosStartupAllocationsEonResult
    prepare_eon_startup_mode_file_read(
        std::span<const std::uint8_t> exact_mode_file_bytes) const;
    void commit_eon_startup_mode_file_read(
        const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint);
    [[nodiscard]] MillenniumDosStartupAllocationsEonResult
    prepare_eon_startup_mode_file_close() const;
    void commit_eon_startup_mode_file_close(
        const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint);
    [[nodiscard]] MillenniumDosStartupAllocationsEonResult
    prepare_eon_mode_file_int93_vector() const;
    void commit_eon_mode_file_int93_vector(
        const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint);
    [[nodiscard]] MillenniumDosStartupAllocationsEonResult
    prepare_eon_startup_tail_mode(std::uint8_t observed_psp_byte) const;
    void commit_eon_startup_tail_mode(
        const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint);
    [[nodiscard]] MillenniumDosStartupInt95RequestProfile
    advance_eon_to_startup_int95_boundary(std::uint8_t selector_value);
    void commit_eon_sibm_startup(
        const MillenniumDosSibmStartupEonCheckpoint& checkpoint);
    void commit_eon_sibm_voices(const MillenniumDosSibmVoiceLoadEonResult& result);
    void commit_eon_post_voice(const MillenniumDosStartupPostVoiceCheckpoint& checkpoint);
    [[nodiscard]] MillenniumDosStartupVideoSetupCheckpoint execute_eon_post_voice_video_setup(
        std::uint8_t mode);
    void commit_eon_post_voice_static_data(const MillenniumDosStartupFileReadCheckpoint& checkpoint);
    void commit_eon_post_voice_gx(const MillenniumDosStartupFileReadCheckpoint& checkpoint);
    // Reaches the wrapper's INT without supplying a private-service result.
    void advance_eon_to_post_gx_private_interrupt();
    void commit_eon_post_gx_video_dispatch(const MillenniumDosPostGxVideoDispatchEonCheckpoint& checkpoint);
    void commit_eon_post_gx_video_helper(const MillenniumDosPostGxVideoHelperEonCheckpoint& checkpoint);
    void commit_eon_post_gx_display_clear(const MillenniumDosPostGxDisplayClearEonCheckpoint& checkpoint);
    void commit_eon_post_gx_selector(const MillenniumDosPostGxSelectorEonCheckpoint& checkpoint);
    void commit_eon_post_gx_overlay(const MillenniumDosPostGxOverlayEonCheckpoint& checkpoint);
    void commit_eon_post_gx_game_init(const MillenniumDosPostGxGameInitEonCheckpoint& checkpoint);
    void commit_eon_post_gx_buffer(const MillenniumDosPostGxBufferEonCheckpoint& checkpoint);
    void commit_eon_post_gx_cassette(const MillenniumDosPostGxCassetteEonCheckpoint& checkpoint);
    void commit_eon_post_gx_local_state(const MillenniumDosPostGxLocalStateEonCheckpoint& checkpoint);
    void commit_eon_post_gx_local_record(const MillenniumDosPostGxLocalRecordEonCheckpoint& checkpoint);
    void commit_eon_post_gx_timer_hook(const MillenniumDosPostGxTimerHookEonCheckpoint& checkpoint);
    void commit_eon_post_gx_keyboard_hook(const MillenniumDosPostGxKeyboardHookEonCheckpoint& checkpoint);
    void commit_eon_post_gx_directory(const MillenniumDosPostGxDirectoryEonCheckpoint& checkpoint);
    void commit_eon_post_gx_mode(const MillenniumDosPostGxModeCheckpoint& checkpoint);
    void commit_eon_post_gx_video_setup(const MillenniumDosPostGxVideoSetupCheckpoint& checkpoint);
    void commit_eon_post_gx_palette(const MillenniumDosPostGxPaletteCheckpoint& checkpoint);
    void commit_eon_post_gx_palette_return(
        const MillenniumDosPostGxPaletteReturnCheckpoint& checkpoint);
    void commit_eon_post_gx_buffer_setup(const MillenniumDosPostGxBufferSetupCheckpoint& checkpoint);
    void commit_eon_post_gx_buffer_return(const MillenniumDosPostGxBufferReturnCheckpoint& checkpoint);
    void commit_eon_post_gx_index_setup(const MillenniumDosPostGxIndexSetupCheckpoint& checkpoint);
    void commit_eon_post_gx_record_load(const MillenniumDosPostGxRecordLoadCheckpoint& checkpoint);
    void commit_eon_post_gx_record_render(const MillenniumDosPostGxRecordRenderCheckpoint& checkpoint);
    void commit_eon_post_gx_caller_preparation(const MillenniumDosPostGxCallerPreparationCheckpoint& checkpoint);
    void commit_eon_post_gx_mcga_prefix(const MillenniumDosPostGxMcgaPrefix& checkpoint);
    void commit_eon_post_gx_mcga_sprite_resume(const MillenniumDosPostGxSequenceCheckpoint& checkpoint);
    void commit_eon_post_gx_mcga_caller(const MillenniumDosPostGxMcgaCaller& checkpoint);
    void commit_eon_post_gx_mcga_copy(const MillenniumDosPostGxMcgaCopy& checkpoint);
    void commit_eon_post_gx_mcga_return(const MillenniumDosPostGxEgaReturnCheckpoint& checkpoint);
    [[nodiscard]] const auto& post_gx_mcga_caller() const { return post_gx_mcga_caller_; }
    [[nodiscard]] const auto& post_gx_mcga_copy() const { return post_gx_mcga_copy_; }
    [[nodiscard]] const auto& post_gx_mcga_prefix() const { return post_gx_mcga_prefix_; }
    void commit_eon_post_gx_ega_bridge(const MillenniumDosPostGxEgaBridgeOutcome& checkpoint);
    void commit_eon_post_gx_sprite_bridge(const MillenniumDosPostGxEgaBridgeOutcome& checkpoint);
    void commit_eon_post_gx_sprite_copy(const MillenniumDosPostGxEgaCopyCheckpoint& checkpoint);
    void commit_eon_post_gx_ega_copy(const MillenniumDosPostGxEgaCopyCheckpoint& checkpoint);
    void commit_eon_post_gx_ega_return(const MillenniumDosPostGxEgaReturnCheckpoint& checkpoint);
    void commit_eon_post_gx_changed_dispatch(const MillenniumDosPostGxChangedDispatchCheckpoint& checkpoint);
    void commit_eon_post_gx_changed_video_return(const MillenniumDosPostGxChangedVideoReturnCheckpoint& checkpoint);
    void commit_eon_post_gx_final_video_return(const MillenniumDosPostGxFinalVideoReturnCheckpoint& checkpoint);
    void commit_eon_post_gx_mcga_workspace(const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint);
    void commit_eon_post_gx_mcga_workspace_clear(const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint);
    void commit_eon_post_gx_mcga_workspace_accumulation(const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint);
    void commit_eon_post_gx_mcga_dac(const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint);
    void commit_eon_post_gx_mcga_dispatcher(const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint);
    void commit_eon_post_gx_mcga_interrupt(const MillenniumDosPostGxMcgaInterruptReturn& checkpoint);
    [[nodiscard]] const auto& post_gx_mcga_workspace() const { return post_gx_mcga_workspace_; }
    void commit_eon_post_gx_local_return(const MillenniumDosPostGxLocalReturnCheckpoint& checkpoint);
    void commit_eon_post_gx_table_call(const MillenniumDosPostGxTableCallCheckpoint& checkpoint);
    void commit_eon_post_gx_table_prefix(const MillenniumDosPostGxTablePrefixCheckpoint& checkpoint);
    void commit_eon_post_gx_drawing_prefix(const MillenniumDosPostGxDrawingPrefixCheckpoint& checkpoint);
    void commit_eon_post_gx_table_loop(const MillenniumDosPostGxTableLoopCheckpoint& checkpoint);
    void commit_eon_post_gx_sequence(const MillenniumDosPostGxSequenceCheckpoint& checkpoint);
    void observe_runtime_byte(std::uint16_t instruction_address,
        std::uint16_t runtime_address, std::uint8_t value);
    void observe_native_call_return(std::uint16_t call_address,
        std::uint16_t return_address);

    [[nodiscard]] std::optional<std::uint8_t> runtime_byte(std::uint16_t address) const;
    [[nodiscard]] std::optional<std::uint8_t> gx_overlay_byte(std::uint16_t offset) const;
    [[nodiscard]] const std::optional<MillenniumDosNativeBiosInterruptReturnObservation>&
    startup_bios_return() const { return startup_bios_return_; }
    [[nodiscard]] const std::optional<std::array<MillenniumDosEgaPaletteRegisterWrite, 16>>&
    startup_palette_register_writes() const { return startup_palette_register_writes_; }
    [[nodiscard]] std::optional<std::vector<MillenniumDosEnglishStartupPrefixWrite>>
    startup_local_writes() const {
        if (!startup_prefix_) return std::nullopt;
        return startup_prefix_->local_writes;
    }
    [[nodiscard]] const std::optional<MillenniumDosNativeStartupPaletteCallerCheckpoint>&
    startup_palette_caller_checkpoint() const { return startup_palette_caller_checkpoint_; }
    [[nodiscard]] const std::optional<MillenniumDosNativeStartupDosMemoryRequest>&
    startup_dos_memory_request() const { return startup_dos_memory_request_; }
    [[nodiscard]] const std::optional<MillenniumDosStartupMemoryEonCheckpoint>&
    startup_memory_eon_checkpoint() const { return startup_memory_eon_checkpoint_; }
    [[nodiscard]] const std::optional<MillenniumDosStartupStaticDataEonCheckpoint>&
    startup_static_data_eon_checkpoint() const { return startup_static_data_eon_checkpoint_; }
    [[nodiscard]] const std::optional<MillenniumDosStartupAllocationsEonCheckpoint>&
    startup_allocations_eon_checkpoint() const { return startup_allocations_eon_checkpoint_; }
    [[nodiscard]] const std::optional<MillenniumDosStartupInt95RequestProfile>&
    startup_int95_request() const { return startup_int95_request_; }
    [[nodiscard]] const std::optional<MillenniumDosSibmStartupEonCheckpoint>&
    sibm_startup_eon_checkpoint() const { return sibm_startup_eon_checkpoint_; }
    [[nodiscard]] const std::optional<MillenniumDosSibmVoiceLoadEonResult>&
    sibm_voices_eon_checkpoint() const { return sibm_voices_eon_checkpoint_; }
    [[nodiscard]] const std::optional<MillenniumDosStartupPostVoiceCheckpoint>&
    post_voice_eon_checkpoint() const { return post_voice_eon_checkpoint_; }
    [[nodiscard]] const std::optional<MillenniumDosStartupVideoSetupCheckpoint>&
    post_voice_video_setup() const { return post_voice_video_setup_; }
    [[nodiscard]] const std::optional<MillenniumDosStartupFileReadCheckpoint>&
    post_voice_static_data() const { return post_voice_static_data_; }
    [[nodiscard]] const std::optional<MillenniumDosStartupFileReadCheckpoint>&
    post_voice_gx() const { return post_voice_gx_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxVideoDispatchEonCheckpoint>&
    post_gx_video_dispatch() const { return post_gx_video_dispatch_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxVideoHelperEonCheckpoint>&
    post_gx_video_helper() const { return post_gx_video_helper_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxDisplayClearEonCheckpoint>&
    post_gx_display_clear() const { return post_gx_display_clear_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxSelectorEonCheckpoint>&
    post_gx_selector() const { return post_gx_selector_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxOverlayEonCheckpoint>&
    post_gx_overlay() const { return post_gx_overlay_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxGameInitEonCheckpoint>&
    post_gx_game_init() const { return post_gx_game_init_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxBufferEonCheckpoint>&
    post_gx_buffer() const { return post_gx_buffer_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxCassetteEonCheckpoint>&
    post_gx_cassette() const { return post_gx_cassette_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxLocalStateEonCheckpoint>&
    post_gx_local_state() const { return post_gx_local_state_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxLocalRecordEonCheckpoint>&
    post_gx_local_record() const { return post_gx_local_record_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxTimerHookEonCheckpoint>&
    post_gx_timer_hook() const { return post_gx_timer_hook_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxKeyboardHookEonCheckpoint>&
    post_gx_keyboard_hook() const { return post_gx_keyboard_hook_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxDirectoryEonCheckpoint>&
    post_gx_directory() const { return post_gx_directory_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxModeCheckpoint>&
    post_gx_mode() const { return post_gx_mode_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxVideoSetupCheckpoint>&
    post_gx_video_setup() const { return post_gx_video_setup_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxPaletteCheckpoint>&
    post_gx_palette() const { return post_gx_palette_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxPaletteReturnCheckpoint>&
    post_gx_palette_return() const { return post_gx_palette_return_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxBufferSetupCheckpoint>&
    post_gx_buffer_setup() const { return post_gx_buffer_setup_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxBufferReturnCheckpoint>&
    post_gx_buffer_return() const { return post_gx_buffer_return_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxIndexSetupCheckpoint>&
    post_gx_index_setup() const { return post_gx_index_setup_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxRecordLoadCheckpoint>&
    post_gx_record_load() const { return post_gx_record_load_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxRecordRenderCheckpoint>&
    post_gx_record_render() const { return post_gx_record_render_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxCallerPreparationCheckpoint>&
    post_gx_caller_preparation() const { return post_gx_caller_preparation_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxEgaBridgeOutcome>&
    post_gx_ega_bridge() const { return post_gx_ega_bridge_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxEgaCopyCheckpoint>&
    post_gx_ega_copy() const { return post_gx_ega_copy_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxEgaReturnCheckpoint>&
    post_gx_ega_return() const { return post_gx_ega_return_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxChangedDispatchCheckpoint>&
    post_gx_changed_dispatch() const { return post_gx_changed_dispatch_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxChangedVideoReturnCheckpoint>&
    post_gx_changed_video_return() const { return post_gx_changed_video_return_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxFinalVideoReturnCheckpoint>&
    post_gx_final_video_return() const { return post_gx_final_video_return_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxLocalReturnCheckpoint>&
    post_gx_local_return() const { return post_gx_local_return_; }
    [[nodiscard]] const std::optional<MillenniumDosPostGxTableCallCheckpoint>&
    post_gx_table_call() const { return post_gx_table_call_; }
    [[nodiscard]] const auto& post_gx_table_prefix() const { return post_gx_table_prefix_; }
    [[nodiscard]] const auto& post_gx_drawing_prefix() const { return post_gx_drawing_prefix_; }
    [[nodiscard]] const auto& post_gx_table_loop() const { return post_gx_table_loop_; }
    [[nodiscard]] const auto& post_gx_sequence() const { return post_gx_sequence_; }
    [[nodiscard]] std::optional<std::uint16_t> startup_first_ax() const noexcept {
        return startup_first_ax_;
    }

private:
    explicit MillenniumDosNativeProcess(std::span<const std::uint8_t> game_executable);
    MillenniumDosNativeProcess(std::span<const std::uint8_t> game_executable,
        std::span<const std::uint8_t> gx_overlay_executable);
    void apply_startup_writes(const MillenniumDosEnglishStartupPrefix& prefix);

    std::span<const std::uint8_t> game_executable_;
    MillenniumDosNativeProcessState state_ =
        MillenniumDosNativeProcessState::startup_first_private_interrupt;
    std::optional<std::uint16_t> startup_first_ax_;
    std::optional<MillenniumDosEnglishStartupPrefix> startup_prefix_;
    std::optional<MillenniumDosNativeBiosInterruptReturnObservation> startup_bios_return_;
    std::optional<std::array<MillenniumDosEgaPaletteRegisterWrite, 16>>
        startup_palette_register_writes_;
    std::optional<MillenniumDosNativeStartupPaletteCallerCheckpoint>
        startup_palette_caller_checkpoint_;
    std::optional<MillenniumDosNativeStartupDosMemoryRequest>
        startup_dos_memory_request_;
    std::optional<MillenniumDosStartupMemoryEonCheckpoint>
        startup_memory_eon_checkpoint_;
    std::optional<MillenniumDosStartupStaticDataEonCheckpoint>
        startup_static_data_eon_checkpoint_;
    std::optional<MillenniumDosStartupAllocationsEonCheckpoint>
        startup_allocations_eon_checkpoint_;
    std::optional<MillenniumDosStartupInt95RequestProfile> startup_int95_request_;
    std::optional<MillenniumDosSibmStartupEonCheckpoint> sibm_startup_eon_checkpoint_;
    std::optional<MillenniumDosSibmVoiceLoadEonResult> sibm_voices_eon_checkpoint_;
    std::optional<MillenniumDosStartupPostVoiceCheckpoint> post_voice_eon_checkpoint_;
    std::optional<MillenniumDosStartupVideoSetupCheckpoint> post_voice_video_setup_;
    std::optional<MillenniumDosStartupFileReadCheckpoint> post_voice_static_data_;
    std::optional<MillenniumDosStartupFileReadCheckpoint> post_voice_gx_;
    std::optional<MillenniumDosPostGxVideoDispatchEonCheckpoint> post_gx_video_dispatch_;
    std::optional<MillenniumDosPostGxVideoHelperEonCheckpoint> post_gx_video_helper_;
    std::optional<MillenniumDosPostGxDisplayClearEonCheckpoint> post_gx_display_clear_;
    std::optional<MillenniumDosPostGxSelectorEonCheckpoint> post_gx_selector_;
    std::optional<MillenniumDosPostGxOverlayEonCheckpoint> post_gx_overlay_;
    std::optional<MillenniumDosPostGxGameInitEonCheckpoint> post_gx_game_init_;
    std::optional<MillenniumDosPostGxBufferEonCheckpoint> post_gx_buffer_;
    std::optional<MillenniumDosPostGxCassetteEonCheckpoint> post_gx_cassette_;
    std::optional<MillenniumDosPostGxLocalStateEonCheckpoint> post_gx_local_state_;
    std::optional<MillenniumDosPostGxLocalRecordEonCheckpoint> post_gx_local_record_;
    std::optional<MillenniumDosPostGxTimerHookEonCheckpoint> post_gx_timer_hook_;
    std::optional<MillenniumDosPostGxKeyboardHookEonCheckpoint> post_gx_keyboard_hook_;
    std::optional<MillenniumDosPostGxDirectoryEonCheckpoint> post_gx_directory_;
    std::optional<MillenniumDosPostGxModeCheckpoint> post_gx_mode_;
    std::optional<MillenniumDosPostGxVideoSetupCheckpoint> post_gx_video_setup_;
    std::optional<MillenniumDosPostGxPaletteCheckpoint> post_gx_palette_;
    std::optional<MillenniumDosPostGxPaletteReturnCheckpoint> post_gx_palette_return_;
    std::optional<MillenniumDosPostGxBufferSetupCheckpoint> post_gx_buffer_setup_;
    std::optional<MillenniumDosPostGxBufferReturnCheckpoint> post_gx_buffer_return_;
    std::optional<MillenniumDosPostGxIndexSetupCheckpoint> post_gx_index_setup_;
    std::optional<MillenniumDosPostGxRecordLoadCheckpoint> post_gx_record_load_;
    std::optional<MillenniumDosPostGxRecordRenderCheckpoint> post_gx_record_render_;
    std::optional<MillenniumDosPostGxCallerPreparationCheckpoint> post_gx_caller_preparation_;
    std::optional<MillenniumDosPostGxMcgaPrefix> post_gx_mcga_prefix_;
    std::optional<MillenniumDosPostGxMcgaCaller> post_gx_mcga_caller_;
    std::optional<MillenniumDosPostGxMcgaCopy> post_gx_mcga_copy_;
    std::optional<MillenniumDosPostGxMcgaVideoWorkspace> post_gx_mcga_workspace_;
    std::optional<MillenniumDosPostGxEgaBridgeOutcome> post_gx_ega_bridge_;
    std::optional<MillenniumDosPostGxEgaCopyCheckpoint> post_gx_ega_copy_;
    std::optional<MillenniumDosPostGxEgaReturnCheckpoint> post_gx_ega_return_;
    std::optional<MillenniumDosPostGxChangedDispatchCheckpoint> post_gx_changed_dispatch_;
    std::optional<MillenniumDosPostGxChangedVideoReturnCheckpoint> post_gx_changed_video_return_;
    std::optional<MillenniumDosPostGxFinalVideoReturnCheckpoint> post_gx_final_video_return_;
    std::optional<MillenniumDosPostGxLocalReturnCheckpoint> post_gx_local_return_;
    std::optional<MillenniumDosPostGxTableCallCheckpoint> post_gx_table_call_;
    std::optional<MillenniumDosPostGxTablePrefixCheckpoint> post_gx_table_prefix_;
    std::optional<MillenniumDosPostGxDrawingPrefixCheckpoint> post_gx_drawing_prefix_;
    std::optional<MillenniumDosPostGxTableLoopCheckpoint> post_gx_table_loop_;
    std::optional<MillenniumDosPostGxSequenceCheckpoint> post_gx_sequence_;
    std::unique_ptr<MillenniumDosGxStartupSession> gx_session_;
    std::map<std::uint16_t, std::uint8_t> runtime_bytes_;
};

} // namespace eon

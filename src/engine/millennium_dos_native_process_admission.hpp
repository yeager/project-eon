#pragma once

#include "engine/millennium_dos_native_process.hpp"
#include "engine/millennium_dos_post_overlay_loop_session.hpp"
#include "engine/millennium_dos_function_dispatch_admission.hpp"
#include "engine/millennium_dos_seventh_function_session.hpp"
#include "engine/millennium_dos_sixth_function_session.hpp"
#include "engine/millennium_dos_eighth_function_session.hpp"
#include "engine/millennium_dos_ninth_function_session.hpp"
#include "engine/millennium_dos_ninth_function_handoff_session.hpp"
#include "engine/millennium_dos_fourth_function_session.hpp"
#include "engine/millennium_dos_fifth_function_session.hpp"
#include "engine/millennium_dos_third_function_session.hpp"
#include "engine/millennium_dos_first_function_session.hpp"
#include "engine/millennium_dos_second_function_session.hpp"
#include "engine/millennium_dos_second_function_callback_session.hpp"
#include "engine/millennium_dos_bdf_service_session.hpp"
#include "engine/millennium_dos_bdf_mode_two_session.hpp"
#include "engine/millennium_dos_bdf_other_mode_session.hpp"
#include "engine/millennium_dos_shared_helper_session.hpp"
#include "engine/millennium_dos_game_session.hpp"
#include "engine/millennium_dos_gx_overlay_adapter_session.hpp"
#include "engine/millennium_dos_tenth_function_session.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace eon {

enum class MillenniumDosNativeRecoveryEntry {
    startup,
    post_gx_loader,
};

// Copy-only diagnostic value for a prepared native continuation. It contains
// no source path, original bytes, mutable process, or claim of reachability.
struct MillenniumDosNativeProcessCheckpoint {
    MillenniumDosNativeRecoveryEntry recovery_entry =
        MillenniumDosNativeRecoveryEntry::startup;
    MillenniumDosNativeProcessState state =
        MillenniumDosNativeProcessState::startup_first_private_interrupt;
    MillenniumDosNativeBoundary boundary;
    std::string release_sha256;
    std::string game_executable_sha256;
    std::optional<std::string> gx_overlay_sha256;
    bool static_recovery_entry = true;
    // These fields remain empty until the title-to-game coordinator accepts
    // a matching DOS child-process transfer observation.
    bool observed_child_process_entry = false;
    std::uint64_t child_entry_sequence = 0;
    std::uint16_t child_code_segment = 0;
    std::uint64_t last_observation_sequence = 0;
    std::optional<MillenniumDosNativeBiosInterruptReturnObservation> startup_bios_return;
    std::optional<std::uint16_t> startup_first_private_return_ax;
    std::optional<std::array<MillenniumDosEgaPaletteRegisterWrite, 16>>
        startup_palette_register_writes;
    bool startup_palette_register_writes_eon_owned = false;
    std::optional<MillenniumDosNativeStartupPaletteCallerCheckpoint>
        startup_palette_caller;
    std::optional<MillenniumDosNativeStartupDosMemoryRequest>
        startup_dos_memory_request;
    std::optional<MillenniumDosStartupMemoryEonCheckpoint>
        startup_memory_eon_checkpoint;
    std::optional<MillenniumDosStartupStaticDataEonCheckpoint>
        startup_static_data_eon_checkpoint;
    std::optional<MillenniumDosStartupAllocationsEonCheckpoint>
        startup_allocations_eon_checkpoint;
    std::optional<MillenniumDosStartupInt95RequestProfile> startup_int95_request;
    std::optional<MillenniumDosSibmStartupEonCheckpoint>
        sibm_startup_eon_checkpoint;
    std::optional<MillenniumDosSibmVoiceLoadEonResult> sibm_voices_eon_checkpoint;
    std::optional<MillenniumDosStartupPostVoiceCheckpoint> post_voice_eon_checkpoint;
    std::optional<MillenniumDosStartupVideoSetupCheckpoint> post_voice_video_setup;
    std::optional<MillenniumDosStartupFileReadCheckpoint> post_voice_static_data;
    std::optional<MillenniumDosStartupFileReadCheckpoint> post_voice_gx;
    std::optional<MillenniumDosPostGxVideoDispatchEonCheckpoint> post_gx_video_dispatch;
    std::optional<MillenniumDosPostGxVideoHelperEonCheckpoint> post_gx_video_helper;
    std::optional<MillenniumDosPostGxDisplayClearEonCheckpoint> post_gx_display_clear;
    std::optional<MillenniumDosPostGxSelectorEonCheckpoint> post_gx_selector;
    std::optional<MillenniumDosPostGxOverlayEonCheckpoint> post_gx_overlay;
    std::optional<MillenniumDosPostGxGameInitEonCheckpoint> post_gx_game_init;
    std::optional<MillenniumDosPostGxBufferEonCheckpoint> post_gx_buffer;
    std::optional<MillenniumDosPostGxCassetteEonCheckpoint> post_gx_cassette;
    std::optional<MillenniumDosPostGxLocalStateEonCheckpoint> post_gx_local_state;
    std::optional<MillenniumDosPostGxLocalRecordEonCheckpoint> post_gx_local_record;
    std::optional<MillenniumDosPostGxTimerHookEonCheckpoint> post_gx_timer_hook;
    std::optional<MillenniumDosPostGxKeyboardHookEonCheckpoint> post_gx_keyboard_hook;
    std::optional<MillenniumDosPostGxDirectoryEonCheckpoint> post_gx_directory;
    std::optional<MillenniumDosPostGxModeCheckpoint> post_gx_mode;
    std::optional<MillenniumDosPostGxVideoSetupCheckpoint> post_gx_video_setup;
    std::optional<MillenniumDosPostGxPaletteCheckpoint> post_gx_palette;
    std::optional<MillenniumDosPostGxPaletteReturnCheckpoint> post_gx_palette_return;
    std::optional<MillenniumDosPostGxBufferSetupCheckpoint> post_gx_buffer_setup;
    std::optional<MillenniumDosPostGxBufferReturnCheckpoint> post_gx_buffer_return;
    std::optional<MillenniumDosPostGxIndexSetupCheckpoint> post_gx_index_setup;
    std::optional<MillenniumDosPostGxRecordLoadCheckpoint> post_gx_record_load;
    std::optional<MillenniumDosPostGxRecordRenderCheckpoint> post_gx_record_render;
    std::optional<MillenniumDosPostGxCallerPreparationCheckpoint> post_gx_caller_preparation;
    std::optional<MillenniumDosPostGxEgaBridgeOutcome> post_gx_ega_bridge;
    std::optional<MillenniumDosPostGxEgaCopyCheckpoint> post_gx_ega_copy;
    std::optional<MillenniumDosPostGxEgaReturnCheckpoint> post_gx_ega_return;
    std::optional<MillenniumDosPostGxChangedDispatchCheckpoint> post_gx_changed_dispatch;
    std::optional<MillenniumDosPostGxChangedVideoReturnCheckpoint> post_gx_changed_video_return;
    std::optional<MillenniumDosPostGxFinalVideoReturnCheckpoint> post_gx_final_video_return;
    std::optional<MillenniumDosPostGxMcgaVideoWorkspace> post_gx_mcga_workspace;
    std::optional<MillenniumDosPostGxLocalReturnCheckpoint> post_gx_local_return;
    std::optional<MillenniumDosPostGxTableCallCheckpoint> post_gx_table_call;
    std::optional<MillenniumDosPostGxTablePrefixCheckpoint> post_gx_table_prefix;
    std::optional<MillenniumDosPostGxDrawingPrefixCheckpoint> post_gx_drawing_prefix;
    std::optional<MillenniumDosPostGxTableLoopCheckpoint> post_gx_table_loop;
    std::optional<MillenniumDosPostGxSequenceCheckpoint> post_gx_sequence;
};

struct MillenniumDosNativePrivateInterruptReturnObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_return_address = 0;
    std::uint16_t ax = 0;
};

// Owns the private backing copies required by MillenniumDosNativeProcess's
// read-only spans. This object is intended to live inside the release runtime;
// its public surface is typed observations plus a value-only checkpoint.
// Construction requires the caller's exact English release identity and
// independently validates both leaf byte streams. Authentication of the
// outer release container remains the future coordinator's responsibility.
// It does not assert that title execution reached either recovery entry.
class MillenniumDosNativeProcessAdmission {
public:
    [[nodiscard]] static MillenniumDosNativeProcessAdmission startup(
        std::string_view release_sha256,
        std::span<const std::uint8_t> game_executable);
    [[nodiscard]] static MillenniumDosNativeProcessAdmission post_gx_loader(
        std::string_view release_sha256,
        std::span<const std::uint8_t> game_executable,
        std::span<const std::uint8_t> gx_overlay_executable);

    MillenniumDosNativeProcessAdmission() = default;
    MillenniumDosNativeProcessAdmission(MillenniumDosNativeProcessAdmission&&) = default;
    MillenniumDosNativeProcessAdmission& operator=(MillenniumDosNativeProcessAdmission&&) = default;
    MillenniumDosNativeProcessAdmission(const MillenniumDosNativeProcessAdmission&) = delete;
    MillenniumDosNativeProcessAdmission& operator=(
        const MillenniumDosNativeProcessAdmission&) = delete;
    ~MillenniumDosNativeProcessAdmission() = default;

    [[nodiscard]] bool admitted() const { return process_ != nullptr && error_.empty(); }
    [[nodiscard]] const std::string& error() const { return error_; }
    [[nodiscard]] std::optional<MillenniumDosNativeProcessCheckpoint> checkpoint() const;
    [[nodiscard]] const std::optional<MillenniumDosPostGxSequenceCheckpoint>& post_gx_sequence() const;
    [[nodiscard]] const std::optional<MillenniumDosPostGxModeCheckpoint>& post_gx_mode() const;
    [[nodiscard]] std::optional<std::array<MillenniumDosEgaPaletteRegisterWrite, 16>>
    eon_startup_palette() const;
    [[nodiscard]] std::optional<std::vector<MillenniumDosEnglishStartupPrefixWrite>>
    startup_local_writes() const;
    // Constructs a span-based continuation whose lifetime must remain nested
    // within this admission. The exact backing bytes never cross the API.
    [[nodiscard]] MillenniumDosPostOverlayLoopSession make_post_overlay_loop_session(
        std::uint8_t selected_mode_byte) const;
    [[nodiscard]] MillenniumDosTenthFunctionSession make_tenth_function_session() const;
    [[nodiscard]] MillenniumDosSeventhFunctionSession make_seventh_function_session() const;
    [[nodiscard]] MillenniumDosSixthFunctionSession make_sixth_function_session() const;
    [[nodiscard]] MillenniumDosFunctionDispatchAdmission admit_function_dispatch(
        const MillenniumDosPostOverlayLoopSession& loop,
        MillenniumDosFunctionDispatchObservation observation) const;
    [[nodiscard]] MillenniumDosEighthFunctionSession make_eighth_function_session() const;
    [[nodiscard]] MillenniumDosNinthFunctionSession make_ninth_function_session() const;
    [[nodiscard]] MillenniumDosNinthFunctionHandoffSession make_ninth_function_handoff_session() const;
    [[nodiscard]] MillenniumDosFourthFunctionSession make_fourth_function_session() const;
    [[nodiscard]] MillenniumDosFifthFunctionSession make_fifth_function_session() const;
    [[nodiscard]] MillenniumDosThirdFunctionSession make_third_function_session() const;
    [[nodiscard]] MillenniumDosFirstFunctionSession make_first_function_session() const;
    [[nodiscard]] MillenniumDosSecondFunctionSession make_second_function_session() const;
    [[nodiscard]] MillenniumDosSecondFunctionCallbackSession make_second_function_callback_session() const;
    [[nodiscard]] MillenniumDosBdfServiceSession make_bdf_service_session() const;
    [[nodiscard]] MillenniumDosBdfModeTwoSession make_bdf_mode_two_session(std::uint16_t entry_di) const;
    [[nodiscard]] MillenniumDosBdfOtherModeSession make_bdf_other_mode_session(std::uint8_t entry_dl,std::uint16_t entry_di) const;
    [[nodiscard]] MillenniumDosSharedHelperSession make_shared_helper_session(std::uint16_t caller_ax) const;
    [[nodiscard]] MillenniumDosGameSession make_game_session() const;
    [[nodiscard]] MillenniumDosGxOverlayAdapterSession make_gx_overlay_adapter_session(
        std::uint16_t caller_ax, std::uint16_t caller_return,
        std::uint16_t code_segment) const;

    void observe_private_interrupt_return(std::uint16_t address, std::uint16_t ax);
    void observe_private_interrupt_return(
        const MillenniumDosNativePrivateInterruptReturnObservation& observation);
    void observe_bios_interrupt_return(
        const MillenniumDosNativeBiosInterruptReturnObservation& observation);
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
    void commit_eon_post_gx_ega_bridge(const MillenniumDosPostGxEgaBridgeOutcome& checkpoint);
    void commit_eon_post_gx_mcga_prefix(const MillenniumDosPostGxMcgaPrefix& checkpoint);
    void commit_eon_post_gx_mcga_sprite_resume(const MillenniumDosPostGxSequenceCheckpoint& checkpoint);
    void commit_eon_post_gx_mcga_caller(const MillenniumDosPostGxMcgaCaller& checkpoint);
    void commit_eon_post_gx_mcga_copy(const MillenniumDosPostGxMcgaCopy& checkpoint);
    void commit_eon_post_gx_mcga_return(const MillenniumDosPostGxEgaReturnCheckpoint& checkpoint);
    [[nodiscard]] std::optional<MillenniumDosPostGxMcgaCopy> post_gx_mcga_copy() const;
    [[nodiscard]] std::optional<MillenniumDosPostGxMcgaPrefix> post_gx_mcga_prefix() const;
    [[nodiscard]] std::optional<MillenniumDosPostGxMcgaCaller> post_gx_mcga_caller() const;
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
    void commit_eon_post_gx_local_return(const MillenniumDosPostGxLocalReturnCheckpoint& checkpoint);
    void commit_eon_post_gx_table_call(const MillenniumDosPostGxTableCallCheckpoint& checkpoint);
    void commit_eon_post_gx_table_prefix(const MillenniumDosPostGxTablePrefixCheckpoint& checkpoint);
    void commit_eon_post_gx_drawing_prefix(const MillenniumDosPostGxDrawingPrefixCheckpoint& checkpoint);
    void commit_eon_post_gx_table_loop(const MillenniumDosPostGxTableLoopCheckpoint& checkpoint);
    void commit_eon_post_gx_sequence(const MillenniumDosPostGxSequenceCheckpoint& checkpoint);
    void observe_child_process_entry(std::uint64_t sequence, std::uint16_t code_segment);
    void observe_runtime_byte(std::uint16_t instruction_address,
        std::uint16_t runtime_address, std::uint8_t value);
    void observe_native_call_return(std::uint16_t call_address,
        std::uint16_t return_address);

    // Revokes the process before releasing its backing source bytes. A stale
    // checkpoint remains a detached value and cannot advance the new state.
    void reset();

private:
    static constexpr std::string_view english_release_sha256 =
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    static constexpr std::string_view game_sha256 =
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57";
    static constexpr std::string_view gx_sha256 =
        "093f8416de6d23837d2faf82360ef79777c2c2bf146619aafad87626c61ab6fb";

    void require_admitted() const;

    // Declaration order is intentional: process_ is destroyed before spans'
    // backing buffers during ordinary destruction.
    std::vector<std::uint8_t> game_executable_;
    std::vector<std::uint8_t> gx_overlay_executable_;
    std::unique_ptr<MillenniumDosNativeProcess> process_;
    MillenniumDosNativeRecoveryEntry recovery_entry_ =
        MillenniumDosNativeRecoveryEntry::startup;
    std::string error_;
    bool observed_child_process_entry_ = false;
    std::uint64_t child_entry_sequence_ = 0;
    std::uint16_t child_code_segment_ = 0;
    std::uint64_t last_observation_sequence_ = 0;
};

} // namespace eon

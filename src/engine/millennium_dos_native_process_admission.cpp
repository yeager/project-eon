#include "engine/millennium_dos_native_process_admission.hpp"

#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {
namespace {
bool has_identity(const std::span<const std::uint8_t> bytes,
    const std::string_view expected_sha256) {
    return to_hex(sha256(bytes)) == expected_sha256;
}
}

MillenniumDosNativeProcessAdmission MillenniumDosNativeProcessAdmission::startup(
    const std::string_view release_sha256,
    const std::span<const std::uint8_t> game_executable) {
    MillenniumDosNativeProcessAdmission result;
    if (release_sha256 != english_release_sha256
        || !has_identity(game_executable, game_sha256)) {
        result.error_ = "Millennium DOS native startup source identity rejected";
        return result;
    }
    try {
        result.game_executable_.assign(game_executable.begin(), game_executable.end());
        result.process_ = std::make_unique<MillenniumDosNativeProcess>(
            MillenniumDosNativeProcess::startup(result.game_executable_));
    } catch (const std::exception& exception) {
        result.reset();
        result.error_ = std::string("Millennium DOS native startup rejected: ") + exception.what();
    }
    return result;
}

MillenniumDosNativeProcessAdmission MillenniumDosNativeProcessAdmission::post_gx_loader(
    const std::string_view release_sha256,
    const std::span<const std::uint8_t> game_executable,
    const std::span<const std::uint8_t> gx_overlay_executable) {
    MillenniumDosNativeProcessAdmission result;
    result.recovery_entry_ = MillenniumDosNativeRecoveryEntry::post_gx_loader;
    if (release_sha256 != english_release_sha256
        || !has_identity(game_executable, game_sha256)
        || !has_identity(gx_overlay_executable, gx_sha256)) {
        result.error_ = "Millennium DOS post-GX native source identity rejected";
        return result;
    }
    try {
        result.game_executable_.assign(game_executable.begin(), game_executable.end());
        result.gx_overlay_executable_.assign(
            gx_overlay_executable.begin(), gx_overlay_executable.end());
        result.process_ = std::make_unique<MillenniumDosNativeProcess>(
            MillenniumDosNativeProcess::post_gx_loader(
                result.game_executable_, result.gx_overlay_executable_));
    } catch (const std::exception& exception) {
        result.reset();
        result.error_ = std::string("Millennium DOS post-GX native source rejected: ")
            + exception.what();
    }
    return result;
}

std::optional<std::array<MillenniumDosEgaPaletteRegisterWrite, 16>>
MillenniumDosNativeProcessAdmission::eon_startup_palette() const {
    if (!admitted()) return std::nullopt;
    if (process_->post_gx_palette()) return process_->post_gx_palette()->writes;
    return process_->startup_palette_register_writes();
}

const std::optional<MillenniumDosPostGxSequenceCheckpoint>&
MillenniumDosNativeProcessAdmission::post_gx_sequence() const {
    static const std::optional<MillenniumDosPostGxSequenceCheckpoint> empty;
    return admitted() ? process_->post_gx_sequence() : empty;
}

const std::optional<MillenniumDosPostGxModeCheckpoint>&
MillenniumDosNativeProcessAdmission::post_gx_mode() const {
    static const std::optional<MillenniumDosPostGxModeCheckpoint> empty;
    return admitted() ? process_->post_gx_mode() : empty;
}

std::optional<std::vector<MillenniumDosEnglishStartupPrefixWrite>>
MillenniumDosNativeProcessAdmission::startup_local_writes() const {
    if (!admitted()) return std::nullopt;
    return process_->startup_local_writes();
}

std::optional<MillenniumDosNativeProcessCheckpoint>
MillenniumDosNativeProcessAdmission::checkpoint() const {
    if (!admitted()) return std::nullopt;
    return MillenniumDosNativeProcessCheckpoint{
        .recovery_entry = recovery_entry_,
        .state = process_->state(),
        .boundary = process_->boundary(),
        .release_sha256 = std::string(english_release_sha256),
        .game_executable_sha256 = std::string(game_sha256),
        .gx_overlay_sha256 = recovery_entry_ == MillenniumDosNativeRecoveryEntry::post_gx_loader
            ? std::optional<std::string>{std::string(gx_sha256)} : std::nullopt,
        .static_recovery_entry = true,
        .observed_child_process_entry = observed_child_process_entry_,
        .child_entry_sequence = child_entry_sequence_,
        .child_code_segment = child_code_segment_,
        .last_observation_sequence = last_observation_sequence_,
        .startup_bios_return = process_->startup_bios_return(),
        .startup_first_private_return_ax = process_->startup_first_ax(),
        .startup_palette_register_writes = process_->startup_palette_register_writes(),
        .startup_palette_register_writes_eon_owned =
            process_->startup_palette_register_writes().has_value(),
        .startup_palette_caller = process_->startup_palette_caller_checkpoint(),
        .startup_dos_memory_request = process_->startup_dos_memory_request(),
        .startup_memory_eon_checkpoint = process_->startup_memory_eon_checkpoint(),
        .startup_static_data_eon_checkpoint = process_->startup_static_data_eon_checkpoint(),
        .startup_allocations_eon_checkpoint = process_->startup_allocations_eon_checkpoint(),
        .startup_int95_request = process_->startup_int95_request(),
        .sibm_startup_eon_checkpoint = process_->sibm_startup_eon_checkpoint(),
        .sibm_voices_eon_checkpoint = process_->sibm_voices_eon_checkpoint(),
        .post_voice_eon_checkpoint = process_->post_voice_eon_checkpoint(),
        .post_voice_video_setup = process_->post_voice_video_setup(),
        .post_voice_static_data = process_->post_voice_static_data(),
        .post_voice_gx = process_->post_voice_gx(),
        .post_gx_video_dispatch = process_->post_gx_video_dispatch(),
        .post_gx_video_helper = process_->post_gx_video_helper(),
        .post_gx_display_clear = process_->post_gx_display_clear(),
        .post_gx_selector = process_->post_gx_selector(),
        .post_gx_overlay = process_->post_gx_overlay(),
        .post_gx_game_init = process_->post_gx_game_init(),
        .post_gx_buffer = process_->post_gx_buffer(),
        .post_gx_cassette = process_->post_gx_cassette(),
        .post_gx_local_state = process_->post_gx_local_state(),
        .post_gx_local_record = process_->post_gx_local_record(),
        .post_gx_timer_hook = process_->post_gx_timer_hook(),
        .post_gx_keyboard_hook = process_->post_gx_keyboard_hook(),
        .post_gx_directory = process_->post_gx_directory(),
        .post_gx_mode = process_->post_gx_mode(),
        .post_gx_video_setup = process_->post_gx_video_setup(),
        .post_gx_palette = process_->post_gx_palette(),
        .post_gx_palette_return = process_->post_gx_palette_return(),
        .post_gx_buffer_setup = process_->post_gx_buffer_setup(),
        .post_gx_buffer_return = process_->post_gx_buffer_return(),
        .post_gx_index_setup = process_->post_gx_index_setup(),
        .post_gx_record_load = process_->post_gx_record_load(),
        .post_gx_record_render = process_->post_gx_record_render(),
        .post_gx_caller_preparation = process_->post_gx_caller_preparation(),
        .post_gx_ega_bridge = process_->post_gx_ega_bridge(),
        .post_gx_ega_copy = process_->post_gx_ega_copy(),
        .post_gx_ega_return = process_->post_gx_ega_return(),
        .post_gx_changed_dispatch = process_->post_gx_changed_dispatch(),
        .post_gx_changed_video_return = process_->post_gx_changed_video_return(),
        .post_gx_final_video_return = process_->post_gx_final_video_return(),
        .post_gx_mcga_workspace = process_->post_gx_mcga_workspace(),
        .post_gx_local_return = process_->post_gx_local_return(),
        .post_gx_table_call = process_->post_gx_table_call(),
        .post_gx_table_prefix = process_->post_gx_table_prefix(),
        .post_gx_drawing_prefix = process_->post_gx_drawing_prefix(),
        .post_gx_table_loop = process_->post_gx_table_loop(),
        .post_gx_sequence = process_->post_gx_sequence(),
    };
}

MillenniumDosPostOverlayLoopSession
MillenniumDosNativeProcessAdmission::make_post_overlay_loop_session(
    const std::uint8_t selected_mode_byte) const {
    require_admitted();
    return MillenniumDosPostOverlayLoopSession(game_executable_, selected_mode_byte);
}

MillenniumDosTenthFunctionSession
MillenniumDosNativeProcessAdmission::make_tenth_function_session() const {
    require_admitted();
    return MillenniumDosTenthFunctionSession(game_executable_);
}

MillenniumDosSeventhFunctionSession
MillenniumDosNativeProcessAdmission::make_seventh_function_session() const {
    require_admitted();
    return MillenniumDosSeventhFunctionSession(game_executable_);
}

MillenniumDosSixthFunctionSession
MillenniumDosNativeProcessAdmission::make_sixth_function_session() const {
    require_admitted();
    return MillenniumDosSixthFunctionSession(game_executable_);
}

MillenniumDosFunctionDispatchAdmission
MillenniumDosNativeProcessAdmission::admit_function_dispatch(
    const MillenniumDosPostOverlayLoopSession& loop,
    const MillenniumDosFunctionDispatchObservation observation) const {
    require_admitted();
    return admit_millennium_dos_function_dispatch(game_executable_, loop, observation);
}

MillenniumDosEighthFunctionSession
MillenniumDosNativeProcessAdmission::make_eighth_function_session() const {
    require_admitted();
    return MillenniumDosEighthFunctionSession(game_executable_);
}
MillenniumDosNinthFunctionSession MillenniumDosNativeProcessAdmission::make_ninth_function_session() const {
    require_admitted(); return MillenniumDosNinthFunctionSession(game_executable_);
}
MillenniumDosNinthFunctionHandoffSession MillenniumDosNativeProcessAdmission::make_ninth_function_handoff_session() const {
    require_admitted(); return MillenniumDosNinthFunctionHandoffSession(game_executable_);
}
MillenniumDosFourthFunctionSession MillenniumDosNativeProcessAdmission::make_fourth_function_session() const { require_admitted(); return MillenniumDosFourthFunctionSession(game_executable_); }
MillenniumDosFifthFunctionSession MillenniumDosNativeProcessAdmission::make_fifth_function_session() const { require_admitted(); return MillenniumDosFifthFunctionSession(game_executable_); }
MillenniumDosThirdFunctionSession MillenniumDosNativeProcessAdmission::make_third_function_session() const { require_admitted(); return MillenniumDosThirdFunctionSession(game_executable_); }
MillenniumDosFirstFunctionSession MillenniumDosNativeProcessAdmission::make_first_function_session() const { require_admitted(); return MillenniumDosFirstFunctionSession(game_executable_); }
MillenniumDosSecondFunctionSession MillenniumDosNativeProcessAdmission::make_second_function_session() const { require_admitted(); return MillenniumDosSecondFunctionSession(game_executable_); }
MillenniumDosSecondFunctionCallbackSession MillenniumDosNativeProcessAdmission::make_second_function_callback_session() const { require_admitted(); return MillenniumDosSecondFunctionCallbackSession(game_executable_); }
MillenniumDosBdfServiceSession MillenniumDosNativeProcessAdmission::make_bdf_service_session() const { require_admitted(); return MillenniumDosBdfServiceSession(game_executable_); }
MillenniumDosBdfModeTwoSession MillenniumDosNativeProcessAdmission::make_bdf_mode_two_session(const std::uint16_t entry_di) const { require_admitted(); return MillenniumDosBdfModeTwoSession(game_executable_,entry_di); }
MillenniumDosBdfOtherModeSession MillenniumDosNativeProcessAdmission::make_bdf_other_mode_session(const std::uint8_t entry_dl,const std::uint16_t entry_di) const { require_admitted(); return MillenniumDosBdfOtherModeSession(game_executable_,entry_dl,entry_di); }
MillenniumDosSharedHelperSession MillenniumDosNativeProcessAdmission::make_shared_helper_session(const std::uint16_t caller_ax) const { require_admitted(); return MillenniumDosSharedHelperSession(game_executable_,caller_ax); }
MillenniumDosGameSession MillenniumDosNativeProcessAdmission::make_game_session() const { require_admitted(); return MillenniumDosGameSession(parse_millennium_dos_game_flow(game_executable_),game_executable_); }
MillenniumDosGxOverlayAdapterSession MillenniumDosNativeProcessAdmission::make_gx_overlay_adapter_session(
    const std::uint16_t caller_ax, const std::uint16_t caller_return,
    const std::uint16_t code_segment) const {
    require_admitted();
    return MillenniumDosGxOverlayAdapterSession(
        game_executable_, caller_ax, caller_return, code_segment);
}

void MillenniumDosNativeProcessAdmission::require_admitted() const {
    if (!admitted()) {
        throw std::runtime_error("Millennium DOS native process is not admitted");
    }
}

void MillenniumDosNativeProcessAdmission::observe_private_interrupt_return(
    const std::uint16_t address, const std::uint16_t ax) {
    require_admitted();
    process_->observe_private_interrupt_return(address, ax);
}

void MillenniumDosNativeProcessAdmission::observe_bios_interrupt_return(
    const MillenniumDosNativeBiosInterruptReturnObservation& observation) {
    require_admitted();
    const auto boundary = process_->boundary();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_
        || observation.sequence <= last_observation_sequence_
        || observation.sequence <= child_entry_sequence_
        || boundary.kind != MillenniumDosNativeBoundaryKind::bios_interrupt
        || observation.interrupt_instruction_address != boundary.address
        || boundary.interrupt != observation.interrupt_number
        || observation.return_code_segment != child_code_segment_
        || observation.return_instruction_pointer
            != static_cast<std::uint16_t>(boundary.address + 2U)) {
        throw std::runtime_error(
            "Millennium DOS BIOS return is detached from the observed startup continuation");
    }
    process_->observe_bios_interrupt_return(observation);
    last_observation_sequence_ = observation.sequence;
}

std::array<MillenniumDosEgaPaletteRegisterWrite, 16>
MillenniumDosNativeProcessAdmission::execute_eon_startup_palette_loop() {
    require_admitted();
    return process_->execute_eon_startup_palette_loop();
}

MillenniumDosNativeStartupPaletteCallerCheckpoint
MillenniumDosNativeProcessAdmission::execute_eon_startup_palette_caller() {
    require_admitted();
    return process_->execute_eon_startup_palette_caller();
}

MillenniumDosNativeStartupDosMemoryRequest
MillenniumDosNativeProcessAdmission::execute_eon_startup_memory_prefix(
    const std::uint16_t child_code_segment) {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || child_code_segment != child_code_segment_) {
        throw std::runtime_error(
            "Millennium DOS memory request requires the observed native child segment");
    }
    return process_->execute_eon_startup_memory_prefix(child_code_segment);
}

MillenniumDosStartupMemoryEonResult
MillenniumDosNativeProcessAdmission::prepare_eon_startup_memory_continuation(
    const std::uint16_t child_code_segment, MillenniumDosCompatibilityRunner& runner) {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || child_code_segment != child_code_segment_) {
        throw std::runtime_error(
            "Eon startup memory continuation requires the admitted child process");
    }
    return process_->prepare_eon_startup_memory_continuation(child_code_segment, runner);
}

void MillenniumDosNativeProcessAdmission::commit_eon_startup_memory_continuation(
    const MillenniumDosStartupMemoryEonCheckpoint& checkpoint) {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || checkpoint.process_segment != child_code_segment_) {
        throw std::runtime_error("Eon startup memory checkpoint is detached from the child");
    }
    process_->commit_eon_startup_memory_continuation(checkpoint);
}

MillenniumDosStartupStaticDataEonResult
MillenniumDosNativeProcessAdmission::prepare_eon_startup_static_data_continuation(
    const std::span<const std::uint8_t> exact_static_data_bytes,
    MillenniumDosCompatibilityRunner& runner) const {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || !process_->startup_memory_eon_checkpoint()
        || process_->startup_memory_eon_checkpoint()->process_segment != child_code_segment_) {
        return {false,
            "Eon static-data continuation requires the admitted 2200AD process", {}};
    }
    return process_->prepare_eon_startup_static_data_continuation(
        exact_static_data_bytes, runner);
}

void MillenniumDosNativeProcessAdmission::commit_eon_startup_static_data_continuation(
    const MillenniumDosStartupStaticDataEonCheckpoint& checkpoint) {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || checkpoint.process_segment != child_code_segment_) {
        throw std::runtime_error("Eon static-data checkpoint is detached from the child");
    }
    process_->commit_eon_startup_static_data_continuation(checkpoint);
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcessAdmission::prepare_eon_startup_allocations_continuation(
    const std::span<const std::uint8_t> exact_gx_bytes,
    MillenniumDosCompatibilityRunner& runner) const {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || !process_->startup_static_data_eon_checkpoint()
        || process_->startup_static_data_eon_checkpoint()->process_segment != child_code_segment_) {
        return {false,
            "Eon startup allocations require the admitted 2200AD process", {}};
    }
    return process_->prepare_eon_startup_allocations_continuation(
        exact_gx_bytes, runner);
}

void MillenniumDosNativeProcessAdmission::commit_eon_startup_allocations_continuation(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || checkpoint.process_segment != child_code_segment_) {
        throw std::runtime_error("Eon startup allocations checkpoint is detached from the child");
    }
    process_->commit_eon_startup_allocations_continuation(checkpoint);
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcessAdmission::prepare_eon_startup_mode_file_read(
    const std::span<const std::uint8_t> exact_mode_file_bytes) const {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || !process_->startup_allocations_eon_checkpoint()
        || process_->startup_allocations_eon_checkpoint()->process_segment != child_code_segment_) {
        return {false, "Eon mode-file read requires the admitted 2200AD process", {}};
    }
    return process_->prepare_eon_startup_mode_file_read(exact_mode_file_bytes);
}

void MillenniumDosNativeProcessAdmission::commit_eon_startup_mode_file_read(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || checkpoint.process_segment != child_code_segment_) {
        throw std::runtime_error("Eon mode-file read checkpoint is detached from the child");
    }
    process_->commit_eon_startup_mode_file_read(checkpoint);
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcessAdmission::prepare_eon_startup_mode_file_close() const {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || !process_->startup_allocations_eon_checkpoint()
        || process_->startup_allocations_eon_checkpoint()->process_segment != child_code_segment_) {
        return {false, "Eon mode-file close requires the admitted 2200AD process", {}};
    }
    return process_->prepare_eon_startup_mode_file_close();
}

void MillenniumDosNativeProcessAdmission::commit_eon_startup_mode_file_close(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || checkpoint.process_segment != child_code_segment_) {
        throw std::runtime_error("Eon mode-file close checkpoint is detached from the child");
    }
    process_->commit_eon_startup_mode_file_close(checkpoint);
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcessAdmission::prepare_eon_mode_file_int93_vector() const {
    require_admitted();
    return process_->prepare_eon_mode_file_int93_vector();
}

void MillenniumDosNativeProcessAdmission::commit_eon_mode_file_int93_vector(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_mode_file_int93_vector(checkpoint);
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcessAdmission::prepare_eon_startup_tail_mode(
    const std::uint8_t observed_psp_byte) const {
    require_admitted();
    return process_->prepare_eon_startup_tail_mode(observed_psp_byte);
}

void MillenniumDosNativeProcessAdmission::commit_eon_startup_tail_mode(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_startup_tail_mode(checkpoint);
}

MillenniumDosStartupInt95RequestProfile
MillenniumDosNativeProcessAdmission::advance_eon_to_startup_int95_boundary(
    const std::uint8_t selector_value) {
    require_admitted();
    const auto& checkpoint = process_->startup_allocations_eon_checkpoint();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || !observed_child_process_entry_ || !checkpoint
        || checkpoint->process_segment != child_code_segment_) {
        throw std::runtime_error(
            "Millennium DOS INT $95 request is detached from the admitted child");
    }
    return process_->advance_eon_to_startup_int95_boundary(selector_value);
}

void MillenniumDosNativeProcessAdmission::commit_eon_sibm_startup(
    const MillenniumDosSibmStartupEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_sibm_startup(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_sibm_voices(
    const MillenniumDosSibmVoiceLoadEonResult& result) {
    require_admitted();
    process_->commit_eon_sibm_voices(result);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_voice(
    const MillenniumDosStartupPostVoiceCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_voice(checkpoint);
}

MillenniumDosStartupVideoSetupCheckpoint
MillenniumDosNativeProcessAdmission::execute_eon_post_voice_video_setup(const std::uint8_t mode) {
    require_admitted();
    return process_->execute_eon_post_voice_video_setup(mode);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_voice_static_data(
    const MillenniumDosStartupFileReadCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_voice_static_data(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_voice_gx(
    const MillenniumDosStartupFileReadCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_voice_gx(checkpoint);
}

void MillenniumDosNativeProcessAdmission::advance_eon_to_post_gx_private_interrupt() {
    require_admitted();
    process_->advance_eon_to_post_gx_private_interrupt();
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_video_dispatch(
    const MillenniumDosPostGxVideoDispatchEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_video_dispatch(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_video_helper(
    const MillenniumDosPostGxVideoHelperEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_video_helper(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_display_clear(
    const MillenniumDosPostGxDisplayClearEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_display_clear(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_selector(
    const MillenniumDosPostGxSelectorEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_selector(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_overlay(
    const MillenniumDosPostGxOverlayEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_overlay(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_game_init(
    const MillenniumDosPostGxGameInitEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_game_init(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_buffer(
    const MillenniumDosPostGxBufferEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_buffer(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_cassette(
    const MillenniumDosPostGxCassetteEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_cassette(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_local_state(
    const MillenniumDosPostGxLocalStateEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_local_state(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_local_record(
    const MillenniumDosPostGxLocalRecordEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_local_record(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_timer_hook(
    const MillenniumDosPostGxTimerHookEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_timer_hook(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_keyboard_hook(
    const MillenniumDosPostGxKeyboardHookEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_keyboard_hook(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_directory(
    const MillenniumDosPostGxDirectoryEonCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_directory(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mode(
    const MillenniumDosPostGxModeCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mode(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_video_setup(
    const MillenniumDosPostGxVideoSetupCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_video_setup(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_palette(
    const MillenniumDosPostGxPaletteCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_palette(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_palette_return(
    const MillenniumDosPostGxPaletteReturnCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_palette_return(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_buffer_setup(
    const MillenniumDosPostGxBufferSetupCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_buffer_setup(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_buffer_return(
    const MillenniumDosPostGxBufferReturnCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_buffer_return(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_index_setup(
    const MillenniumDosPostGxIndexSetupCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_index_setup(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_record_load(
    const MillenniumDosPostGxRecordLoadCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_record_load(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_record_render(
    const MillenniumDosPostGxRecordRenderCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_record_render(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_caller_preparation(
    const MillenniumDosPostGxCallerPreparationCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_caller_preparation(checkpoint);
}

std::optional<MillenniumDosPostGxMcgaPrefix>
MillenniumDosNativeProcessAdmission::post_gx_mcga_prefix() const {
    if (!admitted()) return std::nullopt;
    return process_->post_gx_mcga_prefix();
}

std::optional<MillenniumDosPostGxMcgaCaller>
MillenniumDosNativeProcessAdmission::post_gx_mcga_caller() const {
    if (!admitted()) return std::nullopt;
    return process_->post_gx_mcga_caller();
}

std::optional<MillenniumDosPostGxMcgaCopy>
MillenniumDosNativeProcessAdmission::post_gx_mcga_copy() const {
    if (!admitted()) return std::nullopt;
    return process_->post_gx_mcga_copy();
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_return(
    const MillenniumDosPostGxEgaReturnCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_return(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_caller(
    const MillenniumDosPostGxMcgaCaller& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_caller(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_copy(
    const MillenniumDosPostGxMcgaCopy& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_copy(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_prefix(
    const MillenniumDosPostGxMcgaPrefix& checkpoint) {
    if (!admitted()) throw std::runtime_error("Native process is not admitted");
    process_->commit_eon_post_gx_mcga_prefix(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_sprite_resume(
    const MillenniumDosPostGxSequenceCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_sprite_resume(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_ega_bridge(
    const MillenniumDosPostGxEgaBridgeOutcome& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_ega_bridge(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_ega_copy(
    const MillenniumDosPostGxEgaCopyCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_ega_copy(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_sprite_bridge(
    const MillenniumDosPostGxEgaBridgeOutcome& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_sprite_bridge(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_sprite_copy(
    const MillenniumDosPostGxEgaCopyCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_sprite_copy(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_ega_return(
    const MillenniumDosPostGxEgaReturnCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_ega_return(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_changed_dispatch(
    const MillenniumDosPostGxChangedDispatchCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_changed_dispatch(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_changed_video_return(
    const MillenniumDosPostGxChangedVideoReturnCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_changed_video_return(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_final_video_return(
    const MillenniumDosPostGxFinalVideoReturnCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_final_video_return(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_workspace(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_workspace(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_workspace_clear(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_workspace_clear(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_workspace_accumulation(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_workspace_accumulation(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_dac(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_dac(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_dispatcher(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_dispatcher(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_mcga_interrupt(
    const MillenniumDosPostGxMcgaInterruptReturn& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_mcga_interrupt(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_local_return(
    const MillenniumDosPostGxLocalReturnCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_local_return(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_table_call(
    const MillenniumDosPostGxTableCallCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_table_call(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_table_prefix(
    const MillenniumDosPostGxTablePrefixCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_table_prefix(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_drawing_prefix(
    const MillenniumDosPostGxDrawingPrefixCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_drawing_prefix(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_table_loop(
    const MillenniumDosPostGxTableLoopCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_table_loop(checkpoint);
}

void MillenniumDosNativeProcessAdmission::commit_eon_post_gx_sequence(
    const MillenniumDosPostGxSequenceCheckpoint& checkpoint) {
    require_admitted();
    process_->commit_eon_post_gx_sequence(checkpoint);
}

void MillenniumDosNativeProcessAdmission::observe_private_interrupt_return(
    const MillenniumDosNativePrivateInterruptReturnObservation& observation) {
    require_admitted();
    const auto boundary = process_->boundary();
    if (!observed_child_process_entry_ || observation.sequence <= last_observation_sequence_
        || observation.sequence <= child_entry_sequence_
        || boundary.kind != MillenniumDosNativeBoundaryKind::private_interrupt
        || observation.interrupt_return_address != boundary.address) {
        throw std::runtime_error("Millennium DOS private return is detached from the observed child continuation");
    }
    process_->observe_private_interrupt_return(observation.interrupt_return_address,
        observation.ax);
    last_observation_sequence_ = observation.sequence;
}

void MillenniumDosNativeProcessAdmission::observe_child_process_entry(
    const std::uint64_t sequence, const std::uint16_t code_segment) {
    require_admitted();
    if (recovery_entry_ != MillenniumDosNativeRecoveryEntry::startup
        || observed_child_process_entry_ || sequence == 0 || code_segment == 0
        || process_->state() != MillenniumDosNativeProcessState::startup_first_private_interrupt) {
        throw std::runtime_error("Millennium DOS native startup entry is detached from the first private interrupt");
    }
    observed_child_process_entry_ = true;
    child_entry_sequence_ = sequence;
    child_code_segment_ = code_segment;
    last_observation_sequence_ = sequence;
}

void MillenniumDosNativeProcessAdmission::observe_runtime_byte(
    const std::uint16_t instruction_address, const std::uint16_t runtime_address,
    const std::uint8_t value) {
    require_admitted();
    process_->observe_runtime_byte(instruction_address, runtime_address, value);
}

void MillenniumDosNativeProcessAdmission::observe_native_call_return(
    const std::uint16_t call_address, const std::uint16_t return_address) {
    require_admitted();
    process_->observe_native_call_return(call_address, return_address);
}

void MillenniumDosNativeProcessAdmission::reset() {
    process_.reset();
    gx_overlay_executable_.clear();
    game_executable_.clear();
    observed_child_process_entry_ = false;
    child_entry_sequence_ = 0;
    child_code_segment_ = 0;
    last_observation_sequence_ = 0;
}

} // namespace eon

#include "engine/release_runtime.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include "engine/millennium_dos_title_int15_eon_no_cassette_service.hpp"
#include "data/millennium_dos_sound_driver.hpp"
#include "data/sha256.hpp"
#include "platform/game_data.hpp"

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

// Genuine direct media. Observation-only cases use typed synthetic service
// inputs; the separate Eon compatibility route is not captured DOS/BIOS
// execution.
int test_millennium_dos_title_runtime(const std::filesystem::path& root) {
    const auto releases = eon::find_release_archives(root);
    const auto release = std::ranges::find_if(releases, [](const auto& item) {
        return item.sha256 == "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    });
    assert(release != releases.end());
    const auto media = eon::VerifiedReleaseMedia::open(*release);
    const auto launcher = media.borrow(
        "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e");
    assert(launcher && launcher->size() == 1445);
    const auto parent_stack = eon::parse_millennium_dos_exec_parent_stack_profile(*launcher);
    assert(parent_stack.entry_stack_pointer == 0x0100
        && parent_stack.helper_call_address == 0x0240
        && parent_stack.helper_entry_address == 0x031c
        && parent_stack.stack_store_address == 0x032f
        && parent_stack.stack_store_destination == 0x05f7
        && parent_stack.stack_at_store == 0x00fe
        && parent_stack.helper_return_address == 0x0243);
    std::vector<std::uint8_t> altered_launcher(launcher->begin(), launcher->end());
    altered_launcher[0x0140] ^= 0x01;
    bool altered_stack_path_rejected = false;
    try {
        static_cast<void>(eon::parse_millennium_dos_exec_parent_stack_profile(
            altered_launcher));
    } catch (const std::runtime_error&) {
        altered_stack_path_rejected = true;
    }
    assert(altered_stack_path_rejected);
    const auto library = media.borrow(
        "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678");
    assert(library && library->size() == 18907);
    const auto titles = media.borrow(
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6");
    assert(titles && titles->size() == 7022);
    const auto int15 = eon::MillenniumDosTitleInt15EonNoCassetteService{}.execute(*titles);
    assert(int15.accepted && int15.first_request_ax == 0x011b
        && int15.first_result_ax == 0x8600
        && int15.first_result_ax_known_mask == 0xff00
        && int15.first_request_bx == 0x1146
        && int15.eon_result_bx == 0x1146 && int15.eon_result_bx_known_mask == 0xffff
        && int15.second_request_ax == 0x011c
        && int15.second_result_ax == 0x8600
        && int15.second_result_ax_known_mask == 0xff00
        && int15.second_request_bx == 0x1146
        && int15.first_result_flags_value == 1 && int15.first_result_flags_known_mask == 1
        && int15.second_result_flags_value == 1 && int15.second_result_flags_known_mask == 1
        && int15.first_carry && int15.second_carry
        && int15.bx_preserved_by_eon_policy
        && int15.other_bios_outputs_unknown
        && int15.returned_ip == 0x1bf2
        && int15.stop_before_call == 0x1bf2);
    auto altered_titles = std::vector<std::uint8_t>(titles->begin(), titles->end());
    altered_titles[0x19b3] ^= 1;
    assert(!eon::MillenniumDosTitleInt15EonNoCassetteService{}
        .execute(altered_titles).accepted);
    eon::ResolvedLaunchRequest launch;
    launch.release = *release;
    launch.request.game = eon::Game::millennium;
    launch.request.platform = eon::Platform::dos;
    launch.request.release_language = "en";
    launch.request.release_sha256 = release->sha256;
    eon::ReleaseRuntimeCoordinator runtime;
    assert(runtime.acquire(launch));
    const auto startup = runtime.millennium_dos_startup_input();
    assert(startup && startup->sound_selection_active
        && !startup->selected_original_filename);
    assert(runtime.observe_input(eon::RuntimeInputObservation::ascii('1'))
        == eon::RuntimeInputDisposition::boundary_reached);
    const auto title_request = runtime.tick_millennium_dos_compatibility_runner();
    assert(title_request && title_request->boundary.instruction_address == 0x0336
        && title_request->title_exec_requested
        && title_request->last_sequence == 10
        && title_request->automatic_operation_count == 9);
    assert(!runtime.observe_millennium_dos_sound_driver_load(
        eon::MillenniumDosSoundDriverStackObservation{
            title_request->last_sequence + 1, 0x032f, 0x05f7, 0xabcd}).accepted);
    assert(!runtime.millennium_dos_title_exec_entry_checkpoint());
    assert(runtime.session_snapshot()
        && runtime.session_snapshot()->kind
            == eon::RuntimeSessionKind::millennium_dos_sound_driver_boundary);
    const auto memory = runtime.native_runtime_memory_diagnostics();
    assert(memory && memory->initialized_byte_count > 0);
    assert(runtime.observe_millennium_dos_title_child_process_entry(
        {title_request->last_sequence + 2, 0x0336, 0x4b00, 0x068f, 0x067a,
            0x0100, 0x4567, 0x4567, 0xfffe,
            eon::MillenniumDosTitleExecEntryProvenance::observed_process_entry}).accepted);
    assert(runtime.advance_millennium_dos_title_entry_prefix(
        {title_request->last_sequence + 3, 0x0100, 0x0104, 0x1b80}).accepted);
    assert(runtime.session_snapshot()
        && runtime.session_snapshot()->kind
            == eon::RuntimeSessionKind::millennium_dos_title);
    const auto child = runtime.millennium_dos_title_exec_entry_checkpoint();
    assert(child && child->entry.state
        == eon::MillenniumDosTitleExecEntryState::title_entry_boundary
        && child->entry.child_code_segment == 0x4567
        && child->entry.initial_stack_segment == 0x4567
        && child->entry.initial_stack_pointer == 0xfffe
        && child->title_initialization
        && child->title_initialization->state
            == eon::MillenniumDosTitleInitializationState::private_interrupt_result_boundary
        && child->title_initialization->boundary.interrupt == 0x91
        && !child->title_initialization->boundary.result_observed
        && !child->title_initialization->boundary.stack_storage_modeled);
    const auto child_memory = runtime.native_runtime_memory_checkpoint();
    assert(child_memory);
    assert(std::any_of(child_memory->initialized_bytes.begin(),
        child_memory->initialized_bytes.end(), [](const auto& cell) {
            return cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                && cell.location.segment == 0x4567
                && cell.location.offset == 0x0100;
        }));
    assert(std::any_of(child_memory->initialized_bytes.begin(),
        child_memory->initialized_bytes.end(), [](const auto& cell) {
            return cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                && cell.location.segment == 0x4567
                && cell.location.offset == 0xfffc
                && cell.value == 0x67;
        }));

    eon::ReleaseRuntimeCoordinator compatible_runtime;
    assert(compatible_runtime.acquire(launch));
    assert(compatible_runtime.observe_input(eon::RuntimeInputObservation::ascii('1'))
        == eon::RuntimeInputDisposition::boundary_reached);
    const auto compatible_request =
        compatible_runtime.tick_millennium_dos_compatibility_runner();
    assert(compatible_request && compatible_request->title_exec_requested
        && compatible_request->boundary.instruction_address == 0x0336);
    const auto compatibility_stop = compatible_runtime.drive_millennium_dos_session();
    assert(compatibility_stop.accepted
        && compatibility_stop.stop_reason
            == eon::MillenniumDosSessionStopReason::external_observation
        && compatibility_stop.stop_before_address == 0x0127
        && compatibility_stop.external_observation_requirement
        && compatibility_stop.external_observation_requirement->kind
            == eon::MillenniumDosTitleExternalObservationKind::private_interrupt_result
        && compatibility_stop.external_observation_requirement->instruction_address
            == 0x0127
        && compatibility_stop.eon_setup_int15_no_cassette
        && compatibility_stop.eon_setup_int15_no_cassette->provenance
            == eon::MillenniumDosTitleInt15EonProvenance::eon_absent_cassette_policy
        && compatibility_stop.eon_setup_int15_no_cassette->first_result_ax_known_mask
            == 0xff00
        && compatibility_stop.eon_setup_int15_no_cassette->first_result_flags_known_mask
            == 0x0001
        && compatibility_stop.eon_setup_int15_no_cassette->second_result_ax_known_mask
            == 0xff00
        && compatibility_stop.eon_setup_int15_no_cassette->second_result_flags_known_mask
            == 0x0001
        && compatibility_stop.eon_setup_int15_no_cassette->returned_ip == 0x1bf2);
    const auto progressed_initialization =
        compatible_runtime.millennium_dos_title_compatibility_checkpoint();
    const auto compatible_process =
        compatible_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(progressed_initialization && progressed_initialization->title_initialization
        && progressed_initialization->title_initialization->state
            == eon::MillenniumDosTitleInitializationState::post_video_private_interrupt_result_boundary
        && progressed_initialization->title_initialization->eon_private_int91_ax
            == 0x0101
        && progressed_initialization->title_initialization->eon_private_int91_flags
            == 0x0202
        && progressed_initialization->title_initialization->eon_private_int91_generation
            == compatible_process->eon_video_function_zero->generation
        && progressed_initialization->title_initialization->observed_ax == 0
        && progressed_initialization->title_initialization->observed_flags == 0
        && progressed_initialization->title_initialization->selected_callee_boundary.function
            == 0x0004
        && progressed_initialization->title_initialization->selected_callee_boundary.record_offset
            == 0x1ac5
        && !progressed_initialization->title_initialization->selected_callee_boundary.result_observed
        && progressed_initialization->title_initialization->boundary.function == 0x0019
        && progressed_initialization->title_initialization->boundary.record_offset == 0x0fe9
        && !progressed_initialization->title_initialization->boundary.result_observed
        && progressed_initialization->title_initialization->eon_timer_vector_policy_applied
        && progressed_initialization->title_initialization->eon_keyboard_vector_policy_applied
        && progressed_initialization->title_initialization->far_word_observations.empty()
        && progressed_initialization->title_initialization->last_sequence
            > compatible_request->last_sequence
        && progressed_initialization->title_initialization->eon_setup_bios_policy_results.size()
            == 1
        && progressed_initialization->title_initialization->setup_bios_results.empty());
    assert(compatible_process
        && compatible_process->process.provenance
            == eon::MillenniumDosTitleComCompatibilityProvenance::
                eon_owned_com_process_contract
        && compatible_process->process.state
            == eon::MillenniumDosTitleComCompatibilityState::title_entry_prefix_executed
        && compatible_process->process.cs == 0x3000
        && compatible_process->process.ss == 0x3000
        && compatible_process->process.ip == 0x1b80
        && compatible_process->process.sp == 0xfffc
        && !compatible_process->process.parent_exec_return_modeled
        && !compatible_process->process.inherited_dos_state_modeled
        && !compatible_process->process.historical_dos_equivalence_claimed
        && compatible_process->title_initialization
        && compatible_process->title_initialization->state
            == eon::MillenniumDosTitleInitializationState::post_video_private_interrupt_result_boundary
        && compatible_process->title_initialization->eon_timer_vector_policy_applied
        && compatible_process->title_initialization->eon_keyboard_vector_policy_applied
        && compatible_process->title_initialization->last_sequence > 0
        && compatible_process->title_initialization->eon_setup_bios_policy_results.size() == 1
        && compatible_process->title_initialization->setup_bios_results.empty()
        && compatible_process->title_initialization->boundary.interrupt == 0x91
        && !compatible_process->title_initialization->boundary.result_observed);
    assert(compatible_process->eon_video_driver
        && compatible_process->eon_video_driver->provenance
            == eon::MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga
        && compatible_process->eon_video_driver->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_video_driver->exact_leaf_hash_admitted
        && compatible_process->eon_video_driver->driver_bytes_loaded
        && compatible_process->eon_video_driver->eon_owned_vector_installed
        && !compatible_process->eon_video_driver->mill_com_selector_observed
        && !compatible_process->eon_video_driver->dos_setvect_observed
        && compatible_process->eon_video_driver->admitted_byte_count == 4366
        && compatible_process->eon_video_driver->video_mode_request.eon_provenance
        && compatible_process->eon_video_driver->video_mode_request.mode == 0x13
        && compatible_process->eon_video_driver->video_mode_request.width == 320
        && compatible_process->eon_video_driver->video_mode_request.height == 200
        && !compatible_process->eon_video_driver->video_mode_request.sdl_applied);
    assert(compatible_process->eon_video_function_zero
        && compatible_process->eon_video_function_zero->generation != 0
        && compatible_process->eon_video_function_zero->provenance
            == eon::MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga
        && compatible_process->eon_video_function_zero->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_video_function_zero->requested_mode == 0x13
        && compatible_process->eon_video_function_zero->completed_call_count
            == (compatible_process->eon_video_function_zero->cached_mode_query_required
                ? 3U : 2U)
        && compatible_process->eon_video_function_zero->initial_mode == 0x03
        && compatible_process->eon_video_function_zero->effective_mode == 0x13
        && compatible_process->eon_video_function_zero->cached_mode_write.has_value()
            == compatible_process->eon_video_function_zero->cached_mode_query_required
        && compatible_process->eon_video_function_zero->outcome
            == eon::MillenniumDosVideoFunctionZeroEonOutcome::mode_match
        && compatible_process->eon_video_function_zero->mode_set_applied
        && !compatible_process->eon_video_function_zero->display_backend_applied
        && !compatible_process->eon_video_function_zero->original_bios_observed
        && compatible_process->eon_video_function_zero->calls[0].kind
            == eon::MillenniumDosVideoFunctionZeroEonCallKind::cached_mode_query
        && compatible_process->eon_video_function_zero->calls[0].instruction_address == 0x01f4
        && compatible_process->eon_video_function_zero->calls[0].input_ax_known_mask == 0xff00
        && compatible_process->eon_video_function_zero->calls[0].will_execute
            == compatible_process->eon_video_function_zero->cached_mode_query_required
        && compatible_process->eon_video_function_zero->calls[0].result_al.has_value()
            == compatible_process->eon_video_function_zero->cached_mode_query_required
        && compatible_process->eon_video_function_zero->calls[1].kind
            == eon::MillenniumDosVideoFunctionZeroEonCallKind::set_mode
        && compatible_process->eon_video_function_zero->calls[1].instruction_address == 0x01fc
        && compatible_process->eon_video_function_zero->calls[1].input_ax == 0x0013
        && compatible_process->eon_video_function_zero->calls[1].input_ax_known_mask == 0xffff
        && compatible_process->eon_video_function_zero->calls[2].kind
            == eon::MillenniumDosVideoFunctionZeroEonCallKind::verify_mode_query
        && compatible_process->eon_video_function_zero->calls[2].instruction_address == 0x0200
        && compatible_process->eon_video_function_zero->calls[2].input_ax_known_mask == 0xffff
        && compatible_process->eon_video_function_zero->calls[2].result_al == 0x13);
    assert(compatible_process->eon_virtual_vga
        && compatible_process->eon_virtual_vga->generation
            == compatible_process->eon_video_function_zero->generation
        && compatible_process->eon_virtual_vga->startup_contract
            == eon::MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03
        && compatible_process->eon_virtual_vga->startup_flags_contract
            == eon::MillenniumDosVirtualVgaEonStartupFlagsContract::eon_com_entry_flags_0202
        && compatible_process->eon_virtual_vga->int10_register_contract
            == eon::MillenniumDosVirtualVgaEonInt10RegisterContract::eon_preserve_cx_count_one
        && compatible_process->eon_virtual_vga->initial_mode == 0x03
        && compatible_process->eon_virtual_vga->current_mode == 0x13
        && compatible_process->eon_virtual_vga->active_text_columns == 40
        && compatible_process->eon_virtual_vga->active_display_page == 0
        && compatible_process->eon_virtual_vga->function_zero_complete
        && !compatible_process->eon_virtual_vga->original_bios_observed
        && !compatible_process->eon_virtual_vga->sdl_renderer_attached
        && compatible_process->eon_virtual_vga->private_int91_return_created
        && compatible_process->eon_virtual_vga->private_int91_return
        && compatible_process->eon_virtual_vga->private_int91_return->driver_return_ax == 0x0101
        && compatible_process->eon_virtual_vga->private_int91_return->driver_return_flags == 0x0202
        && compatible_process->eon_virtual_vga->private_int91_return->selected_mode_callee == 0x1ac6
        && !compatible_process->eon_virtual_vga->private_int91_return->observer_api_advanced);
    assert(compatible_process->eon_video_function_four
        && compatible_process->eon_video_function_four->generation
            == compatible_process->eon_virtual_vga->generation
        && compatible_process->eon_video_function_four->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_video_function_four->interrupt_address == 0x0127
        && compatible_process->eon_video_function_four->request_ax == 4
        && compatible_process->eon_video_function_four->request_bx == 0x1ac5
        && compatible_process->eon_video_function_four->wrapper_return_address == 0x1ad1
        && compatible_process->eon_video_function_four->function_address == 0x0815
        && compatible_process->eon_video_function_four->driver_return_ax == 0
        && compatible_process->eon_video_function_four->first_int10
        && compatible_process->eon_video_function_four->first_int10->instruction_address == 0x046d
        && compatible_process->eon_video_function_four->first_int10->ah == 0x10
        && compatible_process->eon_video_function_four->first_int10->al == 0x10
        && !compatible_process->eon_video_function_four->original_bios_observed
        && !compatible_process->eon_video_function_four->observer_api_advanced);
    assert(compatible_process->eon_virtual_vga_palette
        && compatible_process->eon_virtual_vga_palette->generation
            == compatible_process->eon_video_function_four->generation
        && compatible_process->eon_virtual_vga_palette->service_provenance
            == eon::MillenniumDosVirtualVgaEonPaletteProvenance::eon_virtual_vga_palette_service
        && compatible_process->eon_virtual_vga_palette->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_virtual_vga_palette->request_count == 16
        && compatible_process->eon_virtual_vga_palette->remaining_loop_iterations_executed == 15
        && compatible_process->eon_virtual_vga_palette->eon_palette_updated
        && !compatible_process->eon_virtual_vga_palette->sdl_renderer_applied
        && !compatible_process->eon_virtual_vga_palette->original_bios_observed
        && !compatible_process->eon_virtual_vga_palette->observer_api_advanced
        && compatible_process->eon_virtual_vga_palette->next_dos_boundary
        && compatible_process->eon_virtual_vga_palette->next_dos_boundary->instruction_address
            == 0x1b26
        && compatible_process->eon_virtual_vga_palette->next_dos_boundary->ah == 0x4a
        && compatible_process->eon_virtual_vga_palette->next_dos_boundary->bx == 0x1000);
    assert(compatible_process->eon_dos_memory_chain
        && compatible_process->eon_dos_memory_chain->generation
            == compatible_process->eon_virtual_vga_palette->generation
        && compatible_process->eon_dos_memory_chain->title_segment == 0x3000
        && compatible_process->eon_dos_memory_chain->process_paragraphs == 0x1000
        && compatible_process->eon_dos_memory_chain->completed_call_count == 5
        && compatible_process->eon_dos_memory_chain->resize_matched_eon_process_block
        && compatible_process->eon_dos_memory_chain->oversized_allocation_failed_in_eon_arena
        && compatible_process->eon_dos_memory_chain->invalid_free_failure_ignored
        && compatible_process->eon_dos_memory_chain->calls[0].ah == 0x4a
        && compatible_process->eon_dos_memory_chain->calls[1].ah == 0x48
        && compatible_process->eon_dos_memory_chain->calls[1].result_ax == 8
        && compatible_process->eon_dos_memory_chain->calls[1].carry
        && compatible_process->eon_dos_memory_chain->calls[2].ah == 0x49
        && compatible_process->eon_dos_memory_chain->calls[2].caller_ignores_carry
        && compatible_process->eon_dos_memory_chain->first_buffer_segment
        && compatible_process->eon_dos_memory_chain->second_buffer_segment
        && compatible_process->eon_dos_memory_chain->next_open_boundary
        && compatible_process->eon_dos_memory_chain->next_open_boundary->instruction_address
            == 0x1af9
        && compatible_process->eon_dos_memory_chain->next_open_boundary->ax == 0x3d00
        && compatible_process->eon_dos_memory_chain->next_open_boundary->dx == 0x0e4e
        && !compatible_process->eon_dos_memory_chain->original_dos_observed
        && !compatible_process->eon_dos_memory_chain->observer_api_advanced);
    assert(compatible_process->eon_dos_file_chain
        && compatible_process->eon_dos_file_chain->generation
            == compatible_process->eon_dos_memory_chain->generation
        && compatible_process->eon_dos_file_chain->selected_mode == 1
        && compatible_process->eon_dos_file_chain->exact_title_hash_admitted
        && compatible_process->eon_dos_file_chain->exact_title_library_hash_admitted
        && compatible_process->eon_dos_file_chain->exact_caller_hashes_admitted
        && compatible_process->eon_dos_file_chain->exact_title_library_name_admitted
        && compatible_process->eon_dos_file_chain->eon_handles_only
        && compatible_process->eon_dos_file_chain->title_library_read_only
        && compatible_process->eon_dos_file_chain->verified_library_size == 18907
        && compatible_process->eon_dos_file_chain->rounded_library_size == 0x49ea
        && compatible_process->eon_dos_file_chain->requested_library_paragraphs == 0x049e
        && compatible_process->eon_dos_file_chain->first_open_eon_handle == 1
        && compatible_process->eon_dos_file_chain->loader_open_eon_handle == 1
        && compatible_process->eon_dos_file_chain->completed_call_count == 8
        && compatible_process->eon_dos_file_chain->calls[0].ax == 0x3d00
        && compatible_process->eon_dos_file_chain->calls[1].ax == 0x4202
        && compatible_process->eon_dos_file_chain->calls[1].result_ax == 0x49db
        && compatible_process->eon_dos_file_chain->calls[1].result_dx == 0
        && compatible_process->eon_dos_file_chain->calls[2].ax == 0x3e00
        && compatible_process->eon_dos_file_chain->calls[2].caller_ignores_carry
        && compatible_process->eon_dos_file_chain->calls[3].bx == 0x049e
        && compatible_process->eon_dos_file_chain->calls[5].bx == 0xfa00
        && compatible_process->eon_dos_file_chain->calls[5].carry
        && compatible_process->eon_dos_file_chain->calls[6].ax == 0x4908
        && compatible_process->eon_dos_file_chain->calls[6].caller_ignores_carry
        && compatible_process->eon_dos_file_chain->calls[7].ax == 0x3d02
        && compatible_process->eon_dos_file_chain->next_read_boundary
        && compatible_process->eon_dos_file_chain->next_read_boundary->instruction_address
            == 0x057c
        && compatible_process->eon_dos_file_chain->next_read_boundary->ax == 0x3f00
        && compatible_process->eon_dos_file_chain->next_read_boundary->cx == 0x8000
        && compatible_process->eon_dos_file_chain->next_read_boundary->ds
            == compatible_process->eon_dos_file_chain->title_library_segment
        && !compatible_process->eon_dos_file_chain->original_dos_observed
        && !compatible_process->eon_dos_file_chain->observer_api_advanced);
    assert(compatible_process->eon_dos_library_read_chain
        && compatible_process->eon_dos_library_read_chain->generation
            == compatible_process->eon_dos_file_chain->generation
        && compatible_process->eon_dos_library_read_chain->selected_mode == 1
        && compatible_process->eon_dos_library_read_chain->completed_call_count == 10
        && compatible_process->eon_dos_library_read_chain->source_bytes_returned == 18907
        && compatible_process->eon_dos_library_read_chain->eof_zero_return_count == 8
        && compatible_process->eon_dos_library_read_chain->fixed_nine_read_calls_executed
        && compatible_process->eon_dos_library_read_chain->all_read_destinations_bounded
        && compatible_process->eon_dos_library_read_chain->close_return_eon_owned
        && compatible_process->eon_dos_library_read_chain->calls[0].ax == 0x3f00
        && compatible_process->eon_dos_library_read_chain->calls[0].cx == 0x8000
        && compatible_process->eon_dos_library_read_chain->calls[0].result_ax == 18907
        && compatible_process->eon_dos_library_read_chain->calls[8].cx == 0xa000
        && compatible_process->eon_dos_library_read_chain->calls[8].result_ax == 0
        && compatible_process->eon_dos_library_read_chain->calls[9].ax == 0x3e00
        && compatible_process->eon_dos_library_read_chain->calls[9].caller_ignores_carry
        && compatible_process->eon_dos_library_read_chain->next_boundary
        && compatible_process->eon_dos_library_read_chain->next_boundary->instruction_address
            == 0x0fd8
        && compatible_process->eon_dos_library_read_chain->next_boundary->ax == 0x1012
        && compatible_process->eon_dos_library_read_chain->next_boundary->cx == 0x00ff
        && !compatible_process->eon_dos_library_read_chain->original_dos_observed
        && !compatible_process->eon_dos_library_read_chain->original_bios_observed
        && !compatible_process->eon_dos_library_read_chain->observer_api_advanced);
    assert(compatible_process->eon_vga_palette_block
        && compatible_process->eon_vga_palette_block->exact_request_admitted
        && compatible_process->eon_vga_palette_block->exact_loaded_palette_admitted
        && compatible_process->eon_vga_palette_block->exact_local_return_admitted
        && compatible_process->eon_vga_palette_block->writes.size() == 255
        && compatible_process->eon_vga_palette_block->eon_palette_updated
        && compatible_process->eon_vga_palette_block->local_return_executed
        && compatible_process->eon_vga_palette_block->instruction_address == 0x0fd8
        && compatible_process->eon_vga_palette_block->bios_return_address == 0x0fda
        && compatible_process->eon_vga_palette_block->next_boundary == 0x1bef
        && compatible_process->eon_vga_palette_block->ax == 0x1012
        && compatible_process->eon_vga_palette_block->bx == 0
        && compatible_process->eon_vga_palette_block->cx == 0x00ff
        && compatible_process->eon_vga_palette_block->dx == 0x014c
        && compatible_process->eon_vga_palette_block->es
            == compatible_process->eon_dos_library_read_chain->title_segment
        && compatible_process->eon_vga_palette_block->palette[255] == std::nullopt
        && compatible_process->eon_vga_palette_block->local_register_effects[0].first
            == 0x0fdb
        && compatible_process->eon_vga_palette_block->local_register_effects[0].second
            == compatible_process->eon_dos_library_read_chain->title_segment
        && compatible_process->eon_vga_palette_block->local_register_effects[1].first
            == 0x0fdd
        && compatible_process->eon_vga_palette_block->local_register_effects[1].second
            == compatible_process->eon_dos_library_read_chain->title_segment
        && !compatible_process->eon_vga_palette_block->original_bios_observed
        && !compatible_process->eon_vga_palette_block->observer_api_advanced
        && !compatible_process->eon_vga_palette_block->sdl_renderer_applied);
    for (std::size_t index = 0; index < 255; ++index) {
        const auto source = 0x25f9U + index * 3U;
        const auto& write = compatible_process->eon_vga_palette_block->writes[index];
        assert(write.index == index
            && write.source_offset == 0x014cU + index * 3U
            && write.color.red == (*library)[source]
            && write.color.green == (*library)[source + 1U]
            && write.color.blue == (*library)[source + 2U]
            && compatible_process->eon_vga_palette_block->palette[index]
                == write.color);
    }
    assert(compatible_process->eon_dos_vector_zero_prefix
        && compatible_process->eon_dos_vector_zero_prefix->generation
            == compatible_process->eon_dos_library_read_chain->generation
        && compatible_process->eon_dos_vector_zero_prefix->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_dos_vector_zero_prefix->selected_mode == 1
        && compatible_process->eon_dos_vector_zero_prefix->exact_title_leaf_admitted
        && compatible_process->eon_dos_vector_zero_prefix->caller_return_hash_admitted
        && compatible_process->eon_dos_vector_zero_prefix->setup_entry_hash_admitted
        && compatible_process->eon_dos_vector_zero_prefix->get_vector_helper_hash_admitted
        && compatible_process->eon_dos_vector_zero_prefix->ds_es_restored_from_cs
        && compatible_process->eon_dos_vector_zero_prefix->direction_flag_cleared
        && compatible_process->eon_dos_vector_zero_prefix->local_register_effects.size() == 4
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->instruction_address
            == 0x10f4
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->return_address
            == 0x10f6
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->interrupt_number
            == 0x21
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->ax == 0x3500
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->ah == 0x35
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->al == 0
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->ds
            == compatible_process->process.cs
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->es
            == compatible_process->process.cs
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->helper_return_address
            == 0x1ab3
        && !compatible_process->eon_dos_vector_zero_prefix->dos_vector_result_supplied
        && !compatible_process->eon_dos_vector_zero_prefix->vector_table_mutated
        && !compatible_process->eon_dos_vector_zero_prefix->original_dos_observed
        && !compatible_process->eon_dos_vector_zero_prefix->observer_api_advanced);
    assert(compatible_process->eon_virtual_dos_vector_policy
        && compatible_process->eon_virtual_dos_vector_policy->generation
        && compatible_process->eon_virtual_dos_vector_policy
            ->preceding_eon_setup_boundaries_superseded
            == compatible_process->process.generation
        && compatible_process->eon_virtual_dos_vector_policy->explicit_eon_vector_policy
        && compatible_process->eon_virtual_dos_vector_policy->initial_ivt0_was_empty
        && compatible_process->eon_virtual_dos_vector_policy->initial_ivt4_was_empty
        && compatible_process->eon_virtual_dos_vector_policy->exact_handler_loaded_and_hash_bound
        && compatible_process->eon_virtual_dos_vector_policy->exact_handler_sha256
            == "d224a2b11c7f7ab9a156c622b00ec0de019dc5b127ea9ab73b868e6ac341d67e"
        && compatible_process->eon_virtual_dos_vector_policy->completed_call_count == 4
        && compatible_process->eon_virtual_dos_vector_policy->vector0_get_result_eon_owned
        && compatible_process->eon_virtual_dos_vector_policy->vector4_get_result_eon_owned
        && compatible_process->eon_virtual_dos_vector_policy->vector0_set_applied
        && compatible_process->eon_virtual_dos_vector_policy->vector4_set_applied
        && compatible_process->eon_virtual_dos_vector_policy->ah25_preserves_bx_eon_contract
        && compatible_process->eon_virtual_dos_vector_policy->handler_invocations_remain_boundary
        && compatible_process->eon_virtual_dos_vector_policy->final_ivt0_offset == 0x1124
        && compatible_process->eon_virtual_dos_vector_policy->final_ivt0_segment
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->final_ivt4_offset == 0x1124
        && compatible_process->eon_virtual_dos_vector_policy->final_ivt4_segment
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->memory_writes.size() == 12
        && compatible_process->eon_virtual_dos_vector_policy->calls[0].ax == 0x3500
        && compatible_process->eon_virtual_dos_vector_policy->calls[0].vector_number == 0
        && compatible_process->eon_virtual_dos_vector_policy->calls[0].returned_bx == 0x1124
        && compatible_process->eon_virtual_dos_vector_policy->calls[0].returned_es
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->calls[1].ax == 0x2500
        && compatible_process->eon_virtual_dos_vector_policy->calls[2].ax == 0x3504
        && compatible_process->eon_virtual_dos_vector_policy->calls[2].vector_number == 4
        && compatible_process->eon_virtual_dos_vector_policy->calls[3].ax == 0x2504
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->instruction_address
            == 0x1ab9
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->return_address
            == 0x1abb
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->ax == 0x011b
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->bx == 0x1146
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->ah == 0x01
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->al == 0x1b
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->bh == 0x11
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->bl == 0x46
        && !compatible_process->eon_virtual_dos_vector_policy->next_boundary->cx
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->dx == 0x1124
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->ds
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->es
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->known_flags_mask
            == 0x0400
        && !compatible_process->eon_virtual_dos_vector_policy->original_dos_observed
        && !compatible_process->eon_virtual_dos_vector_policy->observer_api_advanced
        && !compatible_process->eon_virtual_dos_vector_policy->bios_result_supplied);
    for (std::size_t index = 0; index < library->size(); ++index) {
        const auto& write = compatible_process->eon_dos_library_read_chain->memory_writes[index];
        assert(write.segment == compatible_process->eon_dos_library_read_chain->title_library_segment
            && write.offset == index && write.width == eon::MillenniumDosTitleFileEonWriteWidth::byte
            && write.value == (*library)[index]);
    }
    assert(!compatible_runtime.millennium_dos_video_driver_load_checkpoint());
    assert(!compatible_runtime.millennium_dos_title_exec_entry_checkpoint());
    assert(compatible_runtime.session_snapshot()
        && compatible_runtime.session_snapshot()->kind
            == eon::RuntimeSessionKind::millennium_dos_title);
    const auto compatible_memory = compatible_runtime.native_runtime_memory_checkpoint();
    assert(compatible_memory);
    const auto mcga_leaf = media.borrow(
        "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228");
    assert(mcga_leaf && mcga_leaf->size() == 4366
        && compatible_process->eon_video_driver->load_segment != 0
        && compatible_process->eon_video_driver->vector_offset == 0
        && compatible_process->eon_video_driver->vector_segment
            == compatible_process->eon_video_driver->load_segment);
    const auto pending_service = eon::MillenniumDosVideoFunctionZeroEonCompatibilityService(
        *mcga_leaf, eon::MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga,
        eon::MillenniumDosVideoDriverKind::mcga, 17,
        compatible_process->eon_video_driver->load_segment);
    assert(!pending_service.checkpoint().backend_result
        && !pending_service.checkpoint().outcome
        && !pending_service.checkpoint().cached_mode_write
        && !pending_service.checkpoint().display_backend_applied
        && !pending_service.checkpoint().original_bios_observed);
    const auto matched_service = eon::MillenniumDosVideoFunctionZeroEonCompatibilityService(
        *mcga_leaf, eon::MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga,
        eon::MillenniumDosVideoDriverKind::mcga, 18,
        compatible_process->eon_video_driver->load_segment,
        eon::MillenniumDosVideoFunctionZeroEonBackendResult{0x03, 0x13, true});
    assert(matched_service.checkpoint().completed_call_count
            == (pending_service.checkpoint().cached_mode_query_required ? 3U : 2U)
        && matched_service.checkpoint().initial_mode == 0x03
        && matched_service.checkpoint().effective_mode == 0x13
        && matched_service.checkpoint().outcome
            == eon::MillenniumDosVideoFunctionZeroEonOutcome::mode_match
        && matched_service.checkpoint().mode_set_applied
        && !matched_service.checkpoint().display_backend_applied
        && !matched_service.checkpoint().original_bios_observed
        && matched_service.checkpoint().cached_mode_write.has_value()
            == pending_service.checkpoint().cached_mode_query_required
        && (!matched_service.checkpoint().cached_mode_write
            || (matched_service.checkpoint().cached_mode_write->value == 0x03
                && matched_service.checkpoint().cached_mode_write->offset == 0x00ae))
        && matched_service.checkpoint().calls[2].result_al == 0x13);
    const auto mismatch_service = eon::MillenniumDosVideoFunctionZeroEonCompatibilityService(
        *mcga_leaf, eon::MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga,
        eon::MillenniumDosVideoDriverKind::mcga, 19,
        compatible_process->eon_video_driver->load_segment,
        eon::MillenniumDosVideoFunctionZeroEonBackendResult{0x03, 0x03, false});
    assert(mismatch_service.checkpoint().completed_call_count
            == (pending_service.checkpoint().cached_mode_query_required ? 3U : 2U)
        && mismatch_service.checkpoint().outcome
            == eon::MillenniumDosVideoFunctionZeroEonOutcome::mode_mismatch
        && !mismatch_service.checkpoint().mode_set_applied
        && mismatch_service.checkpoint().cached_mode_write.has_value()
            == pending_service.checkpoint().cached_mode_query_required
        && (!mismatch_service.checkpoint().cached_mode_write
            || mismatch_service.checkpoint().cached_mode_write->value == 0x03)
        && mismatch_service.checkpoint().calls[2].result_al == 0x03);
    const auto has_byte = [&](const std::uint16_t segment,
        const std::uint16_t offset, const std::uint8_t expected) {
        return std::ranges::any_of(compatible_memory->initialized_bytes,
            [&](const auto& cell) {
                return cell.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == segment
                    && cell.location.offset == offset && cell.value == expected;
            });
    };
    assert(has_byte(0x3000,0x0000,0xcd)&&has_byte(0x3000,0x0001,0x20)
        &&has_byte(0x3000,0x0100,0x0e)&&has_byte(0x4000,0,0)
        &&has_byte(0x4000,1,0)&&has_byte(0x3000,0xfffc,0)
        &&has_byte(0x3000,0xfffd,0x30));
    const auto title_segment = compatible_process->process.cs;
    assert(has_byte(0,0x0000,0x24)&&has_byte(0,0x0001,0x11)
        &&has_byte(0,0x0002,static_cast<std::uint8_t>(title_segment & 0xffU))
        &&has_byte(0,0x0003,static_cast<std::uint8_t>(title_segment >> 8U))
        &&has_byte(0,0x0010,0x24)&&has_byte(0,0x0011,0x11)
        &&has_byte(0,0x0012,static_cast<std::uint8_t>(title_segment & 0xffU))
        &&has_byte(0,0x0013,static_cast<std::uint8_t>(title_segment >> 8U))
        &&has_byte(title_segment,0x10e4,0x24)&&has_byte(title_segment,0x10e5,0x11)
        &&has_byte(title_segment,0x10e6,static_cast<std::uint8_t>(title_segment & 0xffU))
        &&has_byte(title_segment,0x10e7,static_cast<std::uint8_t>(title_segment >> 8U))
        &&has_byte(title_segment,0x10e8,0x24)&&has_byte(title_segment,0x10e9,0x11)
        &&has_byte(title_segment,0x10ea,static_cast<std::uint8_t>(title_segment & 0xffU))
        &&has_byte(title_segment,0x10eb,static_cast<std::uint8_t>(title_segment >> 8U))
        &&has_byte(title_segment,0x1124,0x33)&&has_byte(title_segment,0x1125,0xc0)
        &&has_byte(title_segment,0x1126,0x33)&&has_byte(title_segment,0x1127,0xd2)
        &&has_byte(title_segment,0x1128,0xb9)&&has_byte(title_segment,0x1129,0xff)
        &&has_byte(title_segment,0x112a,0xff)&&has_byte(title_segment,0x112b,0xcf));
    for (std::size_t offset = 0; offset < mcga_leaf->size(); ++offset) {
        auto expected = (*mcga_leaf)[offset];
        if (compatible_process->eon_video_function_zero->cached_mode_write
            && compatible_process->eon_video_function_zero->cached_mode_write->offset
                == offset) {
            expected = compatible_process->eon_video_function_zero
                ->cached_mode_write->value;
        }
        if (compatible_process->eon_virtual_vga->private_int91_return
            && compatible_process->eon_virtual_vga->private_int91_return->driver_store_offset
                == offset) {
            expected = compatible_process->eon_virtual_vga->private_int91_return
                ->driver_store_value;
        }
        assert(has_byte(compatible_process->eon_video_driver->load_segment,
            static_cast<std::uint16_t>(offset), expected));
    }
    const auto one_paragraph_segment =
        compatible_process->eon_dos_file_chain->calls[4].result_ax;
    assert(has_byte(0x3000,0x1a9c,
            static_cast<std::uint8_t>(one_paragraph_segment & 0xffU))
        &&has_byte(0x3000,0x1a9d,
            static_cast<std::uint8_t>(one_paragraph_segment >> 8U))
        &&has_byte(0x3000,0x1aaa,0x01)&&has_byte(0x3000,0x0107,0x01)
        &&has_byte(0x3000,0x1aa0,0x00)&&has_byte(0x3000,0x1aa1,0xda));
    if (compatible_process->eon_video_function_zero->cached_mode_write) {
        const auto& write = *compatible_process->eon_video_function_zero->cached_mode_write;
        assert(has_byte(write.segment, write.offset, 0x03));
    }
    const auto ivt = 0x91U * 4U;
    const auto vector_segment = compatible_process->eon_video_driver->vector_segment;
    const auto vector_offset = compatible_process->eon_video_driver->vector_offset;
    assert(has_byte(0, static_cast<std::uint16_t>(ivt),
            static_cast<std::uint8_t>(vector_offset & 0xffU))
        && has_byte(0, static_cast<std::uint16_t>(ivt + 1U),
            static_cast<std::uint8_t>(vector_offset >> 8U))
        && has_byte(0, static_cast<std::uint16_t>(ivt + 2U),
            static_cast<std::uint8_t>(vector_segment & 0xffU))
        && has_byte(0, static_cast<std::uint16_t>(ivt + 3U),
            static_cast<std::uint8_t>(vector_segment >> 8U)));

    auto ega_launch = launch;
    ega_launch.request.dos_video_profile =
        eon::MillenniumDosVideoProfilePreference::ega640;
    ega_launch.request.dos_video_profile_explicit = true;
    eon::ReleaseRuntimeCoordinator ega_runtime;
    assert(ega_runtime.acquire(ega_launch));
    assert(ega_runtime.observe_input(eon::RuntimeInputObservation::ascii('1'))
        == eon::RuntimeInputDisposition::boundary_reached);
    assert(ega_runtime.tick_millennium_dos_compatibility_runner());
    const auto ega_stop = ega_runtime.drive_millennium_dos_session(256);
    const auto ega_runtime_checkpoint = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(ega_stop.accepted
        && ega_stop.stop_reason
            == eon::MillenniumDosSessionStopReason::eon_compatibility_boundary
        && ega_stop.stop_before_address == 0x0127
        && ega_stop.eon_setup_int15_no_cassette
        && !ega_stop.external_observation_requirement
        && ega_runtime_checkpoint && ega_runtime_checkpoint->title_initialization
        && ega_runtime_checkpoint->title_initialization->descriptor_loop_owned
        && ega_runtime_checkpoint->title_initialization->descriptor_loop_iteration == 37
        && ega_runtime_checkpoint->title_initialization->state
            == eon::MillenniumDosTitleInitializationState::
                descriptor_loop_wait_private_interrupt_boundary);
    const auto generation = ega_runtime_checkpoint->generation;
    const auto early_input = ega_runtime.observe_input(
        eon::RuntimeInputObservation::available_character());
    if (early_input != eon::RuntimeInputDisposition::ignored) {
        const auto snapshot = ega_runtime.session_snapshot();
        throw std::runtime_error("Early EGA title input was not ignored; disposition="
            + std::to_string(static_cast<int>(early_input)) + ", session="
            + (snapshot ? std::to_string(static_cast<int>(snapshot->kind)) : "none")
            + ", contract=" + (snapshot
                ? std::to_string(static_cast<int>(snapshot->input_contract)) : "none"));
    }
    const auto early_input_checkpoint = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(early_input_checkpoint && early_input_checkpoint->title_initialization
        && early_input_checkpoint->title_initialization->continuation_address == 0x0127
        && !ega_runtime.millennium_dos_title_to_game_checkpoint());
    const auto stale_retrace = ega_runtime.tick_millennium_dos_title_ega_retrace(
        generation + 1U, 1);
    assert(!stale_retrace.accepted && stale_retrace.generation == generation + 1U);
    const auto accepted_retrace = ega_runtime.tick_millennium_dos_title_ega_retrace(
        generation, 1);
    if (!accepted_retrace.accepted) {
        throw std::runtime_error(accepted_retrace.error);
    }
    assert(accepted_retrace.accepted && accepted_retrace.generation == generation
        && accepted_retrace.host_tick == 1);
    const auto first_pass_checkpoint = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(first_pass_checkpoint && first_pass_checkpoint->title_initialization
        && first_pass_checkpoint->title_initialization->eon_ega_draw_rows.size() == 15
        && first_pass_checkpoint->title_initialization->eon_draw_outer_cx_initial == 5
        && first_pass_checkpoint->title_initialization->eon_draw_outer_cx_remaining == 4
        && first_pass_checkpoint->title_initialization->eon_draw_outer_pass_count == 1
        && !first_pass_checkpoint->title_initialization->eon_draw_outer_loop_completed
        && first_pass_checkpoint->title_initialization->continuation_address == 0x0127);
    for (std::uint64_t host_tick = 2; host_tick <= 5; ++host_tick) {
        const auto repeated_pass = ega_runtime.tick_millennium_dos_title_ega_retrace(
            generation, host_tick);
        if (!repeated_pass.accepted) throw std::runtime_error(repeated_pass.error);
        assert(repeated_pass.accepted && repeated_pass.host_tick == host_tick);
    }
    const auto retrace_checkpoint = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    const eon::MillenniumDosTitleEgaDrawCallerCheckpoint* unaligned_draw = nullptr;
    if (retrace_checkpoint && retrace_checkpoint->title_initialization) {
        const auto& rows = retrace_checkpoint->title_initialization->eon_ega_draw_rows;
        const auto found = std::ranges::find_if(rows, [](const auto& row) {
            return row.table_word_zero == 0x002e;
        });
        if (found != rows.end()) unaligned_draw = &*found;
    }
    const auto has_completed_first_ega_row = [&] {
        if (!retrace_checkpoint || !retrace_checkpoint->title_initialization
            || retrace_checkpoint->title_initialization->eon_ega_draw_rows.empty())
            return false;
        const auto& row = retrace_checkpoint->title_initialization->eon_ega_draw_rows.front();
        return row.table_word_zero == 0x001c && row.table_word_two == 0x007c
            && row.eon_function_six_next_instruction == 0x09fd
            && row.eon_function_six_aligned_setup_completed
            && row.eon_function_six_setup_next_instruction == 0x099a
            && row.eon_function_six_planar_copy_completed
            && row.eon_function_six_copy_byte_count == 4
            && row.eon_function_six_copy_height == 23
            && row.eon_function_six_plane_write_count == 4U * 4U * 23U
            && row.eon_function_six_unknown_masked_write_count == 0
            && row.eon_function_six_plane_write_sha256.size() == 64
            && row.eon_draw_loop_return_chain_completed
            && row.eon_draw_loop_saved_si == 0x1768
            && row.eon_draw_loop_saved_cx == 0x000f
            && row.eon_draw_loop_next_si == 0x176c
            && row.eon_draw_loop_next_cx == 0x000e
            && row.eon_draw_loop_next_instruction == 0x191f
            && row.eon_draw_loop_iteration == 1;
    }();
    assert(retrace_checkpoint && retrace_checkpoint->title_initialization
        && retrace_checkpoint->title_initialization->eon_ega_retrace_result
        && retrace_checkpoint->title_initialization->eon_ega_retrace_result->generation
            == generation
        && retrace_checkpoint->title_initialization->eon_ega_draw_rows.size() == 75
        && has_completed_first_ega_row
        && unaligned_draw
        && unaligned_draw->table_word_zero == 0x002e
        && unaligned_draw->eon_function_six_alignment_next_instruction == 0x0a5d
        && unaligned_draw->eon_function_six_next_instruction == 0x09fd
        && unaligned_draw->eon_function_six_unaligned_entry
        && unaligned_draw->eon_function_six_unaligned_entry->entry_instruction_address == 0x0a5d
        && unaligned_draw->eon_function_six_unaligned_entry->next_instruction_address == 0x0aae
        && unaligned_draw->eon_function_six_unaligned_entry->stack_pointer_before == 0xd9dc
        && unaligned_draw->eon_function_six_unaligned_entry->stack_pointer_after_pops == 0xd9e4
        && unaligned_draw->eon_function_six_unaligned_entry->height == 23
        && unaligned_draw->eon_function_six_unaligned_entry->interior_full_byte_count == 3
        && unaligned_draw->eon_function_six_unaligned_entry->plane_bitmap == 0x0f
        && unaligned_draw->eon_function_six_unaligned_entry->destination_xchg_count == 5
        && unaligned_draw->eon_function_six_unaligned_entry->selected_plane
        && unaligned_draw->eon_function_six_unaligned_first_xchg
        && unaligned_draw->eon_function_six_unaligned_first_xchg->xchg_instruction_address == 0x0ae4
        && unaligned_draw->eon_function_six_unaligned_first_xchg->xchg.memory_applied
        && unaligned_draw->eon_function_six_unaligned_second_xchg
        && unaligned_draw->eon_function_six_unaligned_second_xchg->xchg_instruction_address == 0x0af8
        && unaligned_draw->eon_function_six_unaligned_full_byte_xchg_count == 3
        && unaligned_draw->eon_function_six_unaligned_trailing_edge_xchg
        && unaligned_draw->eon_function_six_unaligned_trailing_edge_xchg->xchg_instruction_address == 0x0b10
        && unaligned_draw->eon_function_six_unaligned_completed_row_count == 92
        && unaligned_draw->eon_function_six_unaligned_completed_plane_count == 4
        && unaligned_draw->eon_function_six_unaligned_repeated_xchgs.size() == 455
        && unaligned_draw->eon_draw_loop_tail_completed
        && retrace_checkpoint->title_initialization->continuation_address == 0x1c28
        && retrace_checkpoint->title_initialization->eon_draw_outer_cx_initial == 5
        && retrace_checkpoint->title_initialization->eon_draw_outer_cx_remaining == 0
        && retrace_checkpoint->title_initialization->eon_draw_outer_pass_count == 5
        && retrace_checkpoint->title_initialization->eon_draw_outer_loop_completed
        && retrace_checkpoint->eon_virtual_vga
        && retrace_checkpoint->eon_virtual_vga->ega_mode_memory_clear_completed
        && retrace_checkpoint->eon_virtual_vga->ega_mode_memory_clear_byte_count
            == 4U * 16'000U
        && retrace_checkpoint->eon_virtual_vga->ega_sequencer_registers[2] == 0x0f
        && retrace_checkpoint->eon_virtual_vga->ega_graphics_controller_write_is_eon_owned
        && std::ranges::any_of(
            retrace_checkpoint->title_initialization->register_effects, [](const auto& effect) {
                return effect.instruction_address == 0x09ec
                    && effect.register_name == "GC3_RESTORE" && effect.value == 0;
            })
        && std::ranges::any_of(
            retrace_checkpoint->title_initialization->register_effects, [](const auto& effect) {
                return effect.instruction_address == 0x09f3
                    && effect.register_name == "GC8_RESTORE" && effect.value == 0xff;
            })
        && std::ranges::any_of(
            retrace_checkpoint->title_initialization->register_effects, [](const auto& effect) {
                return effect.instruction_address == 0x09f7
                    && effect.register_name == "SEQUENCER_MAP_MASK_RESTORE"
                    && effect.value == 0x0f;
            })
        && retrace_checkpoint->title_initialization->boundary.call_address == 0x1764
        && retrace_checkpoint->title_initialization->boundary.interrupt_address == 0x0127
        && retrace_checkpoint->title_initialization->boundary.function == 0x0006
        && !retrace_checkpoint->title_initialization->boundary.result_observed);

    const auto repeated_retrace = ega_runtime.tick_millennium_dos_title_ega_retrace(
        generation, 5);
    assert(!repeated_retrace.accepted);
    const auto ega_native_memory = ega_runtime.native_runtime_memory_checkpoint();
    assert(ega_native_memory);
    std::array<std::size_t, 4> ega_written_bytes_by_plane{};
    for (const auto& cell : ega_native_memory->initialized_bytes) {
        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::ega_planar
            && cell.location.segment && *cell.location.segment < ega_written_bytes_by_plane.size()) {
            ++ega_written_bytes_by_plane[*cell.location.segment];
        }
    }
    assert((ega_written_bytes_by_plane
        == std::array<std::size_t, 4>{16'000, 16'000, 16'000, 16'000}));
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        for (const auto offset : {0U, 15'999U}) {
            const auto cleared = std::ranges::find_if(ega_native_memory->initialized_bytes,
                [plane, offset](const auto& cell) {
                    return cell.location.address_space
                            == eon::NativeRuntimeAddressSpace::ega_planar
                        && cell.location.segment == plane
                        && cell.location.offset == offset;
                });
            assert(cleared != ega_native_memory->initialized_bytes.end()
                && cleared->value == 0);
        }
    }
    const auto& ega_planar = *ega_runtime_checkpoint->title_initialization;
    assert(ega_planar.eon_planar_output_present
        && ega_planar.eon_planar_output_segment != 0
        && ega_planar.eon_planar_transform_width != 0
        && ega_planar.eon_planar_transform_height != 0
        && ega_planar.eon_planar_plane_stride != 0
        && ega_planar.eon_planar_output_byte_count
            == 4U * ega_planar.eon_planar_plane_stride
        && static_cast<std::uint32_t>(ega_planar.eon_planar_output_offset)
            + ega_planar.eon_planar_output_byte_count <= 0x10000U
        && ega_planar.eon_planar_descriptor_iteration > 0
        && ega_planar.eon_planar_descriptor_iteration <= 37
        && ega_planar.eon_planar_lookup_file_offset
            < ega_planar.title_library_first_read_count
        && ega_planar.eon_planar_output_sha256.size() == 64
        && !ega_planar.eon_planar_outputs.empty()
        && ega_planar.eon_planar_outputs.back().segment
            == ega_planar.eon_planar_output_segment
        && ega_planar.eon_planar_outputs.back().bytes_sha256
            == ega_planar.eon_planar_output_sha256
        && ega_planar.eon_planar_outputs.size() == 38
        && ega_planar.eon_planar_outputs.front().descriptor_iteration == 0
        && ega_planar.eon_planar_outputs.front().transform_width == 200
        && ega_planar.eon_planar_outputs.front().transform_height == 320
        && ega_planar.eon_planar_outputs.front().plane_stride == 16000
        && ega_planar.eon_planar_outputs.front().byte_count == 64000);
    const auto ega_compatibility = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(ega_compatibility && ega_compatibility->eon_video_driver
        && ega_compatibility->eon_video_driver->provenance
            == eon::MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference
        && ega_compatibility->eon_video_driver->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_video_driver->admitted_byte_count == 4632
        && ega_compatibility->eon_video_driver->video_mode_request.eon_provenance
        && ega_compatibility->eon_video_driver->video_mode_request.mode == 0x0e
        && ega_compatibility->eon_video_driver->video_mode_request.width == 640
        && ega_compatibility->eon_video_driver->video_mode_request.height == 200
        && !ega_compatibility->eon_video_driver->video_mode_request.sdl_applied
        && !ega_compatibility->eon_video_driver->mill_com_selector_observed
        && !ega_compatibility->eon_video_driver->dos_setvect_observed);
    assert(ega_compatibility->eon_video_function_four
        && ega_compatibility->eon_video_function_four->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_video_function_four->wrapper_return_address == 0x1ad1
        && ega_compatibility->eon_video_function_four->function_address == 0x0c17
        && ega_compatibility->eon_video_function_four->first_int10
        && ega_compatibility->eon_video_function_four->first_int10->instruction_address == 0x046d
        && !ega_compatibility->eon_video_function_four->original_bios_observed);
    assert(ega_compatibility->eon_virtual_vga_palette
        && ega_compatibility->eon_virtual_vga_palette->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_virtual_vga_palette->request_count == 16
        && ega_compatibility->eon_virtual_vga_palette->remaining_loop_iterations_executed == 15
        && ega_compatibility->eon_virtual_vga_palette->next_dos_boundary
        && ega_compatibility->eon_virtual_vga_palette->next_dos_boundary->instruction_address
            == 0x1b26);
    assert(ega_compatibility->eon_dos_memory_chain
        && ega_compatibility->eon_dos_memory_chain->stop
            == eon::MillenniumDosTitleMemoryEonStop::next_file_open_request
        && ega_compatibility->eon_dos_memory_chain->next_open_boundary
        && ega_compatibility->eon_dos_memory_chain->next_open_boundary->instruction_address
            == 0x1af9);
    assert(ega_compatibility->eon_dos_file_chain
        && ega_compatibility->eon_dos_file_chain->selected_mode == 4
        && ega_compatibility->eon_dos_file_chain->next_read_boundary
        && ega_compatibility->eon_dos_file_chain->next_read_boundary->instruction_address
            == 0x057c);
    assert(ega_compatibility->eon_dos_library_read_chain
        && ega_compatibility->eon_dos_library_read_chain->selected_mode == 4
        && ega_compatibility->eon_dos_library_read_chain->completed_call_count == 10
        && ega_compatibility->eon_dos_library_read_chain->source_bytes_returned == 18907
        && ega_compatibility->eon_dos_library_read_chain->eof_zero_return_count == 8
        && ega_compatibility->eon_dos_library_read_chain->next_boundary
        && ega_compatibility->eon_dos_library_read_chain->next_boundary->instruction_address
            == 0x1bef);
    assert(!ega_compatibility->eon_vga_palette_block
        && ega_compatibility->eon_dos_vector_zero_prefix
        && ega_compatibility->eon_dos_vector_zero_prefix->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_dos_vector_zero_prefix->selected_mode == 4
        && ega_compatibility->eon_dos_vector_zero_prefix->next_boundary
        && ega_compatibility->eon_dos_vector_zero_prefix->next_boundary->instruction_address
            == 0x10f4
        && !ega_compatibility->eon_dos_vector_zero_prefix->dos_vector_result_supplied
        && !ega_compatibility->eon_dos_vector_zero_prefix->vector_table_mutated
        && !ega_compatibility->eon_dos_vector_zero_prefix->original_dos_observed);
    assert(ega_compatibility->eon_virtual_dos_vector_policy
        && ega_compatibility->eon_virtual_dos_vector_policy->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_virtual_dos_vector_policy->selected_mode == 4
        && ega_compatibility->eon_virtual_dos_vector_policy->completed_call_count == 4
        && ega_compatibility->eon_virtual_dos_vector_policy->next_boundary
        && ega_compatibility->eon_virtual_dos_vector_policy->next_boundary->instruction_address
            == 0x1ab9
        && ega_compatibility->eon_virtual_dos_vector_policy->next_boundary->bx == 0x1146
        && !ega_compatibility->eon_virtual_dos_vector_policy->original_dos_observed);
    const auto ega_memory = ega_runtime.native_runtime_memory_checkpoint();
    assert(ega_memory);
    const auto ega_has_byte = [&](const std::uint16_t segment,
        const std::uint16_t offset, const std::uint8_t expected) {
        return std::ranges::any_of(ega_memory->initialized_bytes,
            [&](const auto& cell) {
                return cell.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == segment
                    && cell.location.offset == offset && cell.value == expected;
            });
    };
    const auto ega_title_segment = ega_compatibility->process.cs;
    const auto ega_read_word = [&](const std::uint16_t segment,
        const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto low = std::ranges::find_if(ega_memory->initialized_bytes,
            [&](const auto& cell) {
                return cell.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == segment
                    && cell.location.offset == offset;
            });
        const auto high = std::ranges::find_if(ega_memory->initialized_bytes,
            [&](const auto& cell) {
                return cell.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == segment
                    && cell.location.offset == static_cast<std::uint16_t>(offset + 1U);
            });
        if (low == ega_memory->initialized_bytes.end()
            || high == ega_memory->initialized_bytes.end()) return std::nullopt;
        return static_cast<std::uint16_t>(low->value
            | (static_cast<std::uint16_t>(high->value) << 8U));
    };
    assert(ega_has_byte(0,0x0000,0x24)&&ega_has_byte(0,0x0001,0x11)
        &&ega_has_byte(0,0x0002,static_cast<std::uint8_t>(ega_title_segment & 0xffU))
        &&ega_has_byte(0,0x0003,static_cast<std::uint8_t>(ega_title_segment >> 8U))
        &&ega_has_byte(0,0x0010,0x24)&&ega_has_byte(0,0x0011,0x11)
        &&ega_has_byte(0,0x0012,static_cast<std::uint8_t>(ega_title_segment & 0xffU))
        &&ega_has_byte(0,0x0013,static_cast<std::uint8_t>(ega_title_segment >> 8U)));
    const auto ega_source_offset = ega_read_word(ega_title_segment, 0x1341);
    const auto ega_source_segment = ega_read_word(ega_title_segment, 0x1343);
    assert(ega_source_offset == 0x1420 && ega_source_segment
        && ega_read_word(ega_title_segment, 0x1768) == 0x001c
        && ega_read_word(ega_title_segment, 0x176a) == 0x007c);
    assert(ega_read_word(ega_title_segment, 0x1349) == 0x133d
        && ega_read_word(ega_title_segment, 0x134b) == ega_title_segment);
    assert(ega_read_word(ega_title_segment, 0x135b).has_value());
    const auto& ega_draw_state = *retrace_checkpoint->title_initialization;
    assert(ega_draw_state.eon_ega_draw_caller
        && ega_draw_state.eon_ega_draw_caller->descriptor_height
            == ega_read_word(ega_title_segment, 0x1357)
        && ega_draw_state.eon_ega_draw_caller->descriptor_width
            == ega_read_word(ega_title_segment, 0x1359)
        && ega_draw_state.eon_ega_draw_caller->descriptor_height != 0
        && ega_draw_state.eon_ega_draw_caller->descriptor_width != 0);
    const auto ega_attribute = ega_read_word(ega_title_segment, 0x135b);
    assert(ega_attribute && ega_draw_state.eon_ega_draw_caller->eon_function_six_descriptor_width
            == ega_read_word(ega_title_segment, 0x1359)
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_attribute
            == static_cast<std::uint8_t>(*ega_attribute)
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_port_value
            == static_cast<std::uint16_t>((static_cast<std::uint16_t>(
                static_cast<std::uint8_t>(static_cast<std::uint8_t>(*ega_attribute) << 3U)) << 8U)
                | 0x0003U));
    assert(ega_draw_state.eon_ega_draw_caller->eon_function_six_source_segment != 0
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_source_offset != 0
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_source_width != 0
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_source_height != 0);
    assert(ega_draw_state.eon_ega_draw_caller->eon_function_six_source_segment
        == ega_read_word(ega_title_segment, 0x1343));
    assert(ega_draw_state.eon_ega_draw_caller->eon_function_six_lookup_table_offset != 0
        && ega_read_word(ega_compatibility->eon_video_driver->load_segment,
            static_cast<std::uint16_t>(ega_draw_state.eon_ega_draw_caller
                ->eon_function_six_lookup_table_offset + 2U))
            == ega_draw_state.eon_ega_draw_caller->eon_function_six_lookup_dx);
    assert(ega_has_byte(ega_title_segment,0xd9e2,
        static_cast<std::uint8_t>(ega_draw_state.eon_ega_draw_caller
            ->eon_function_six_flags_push & 0xffU)));
    const auto ega_source_output = std::ranges::find_if(
        ega_draw_state.eon_planar_outputs, [&](const auto& output) {
            return output.segment == *ega_source_segment
                && output.offset == *ega_source_offset
                && output.byte_count == 0x0170;
        });
    assert(ega_source_output != ega_draw_state.eon_planar_outputs.end());
    std::vector<std::uint8_t> ega_source_bytes;
    ega_source_bytes.reserve(ega_source_output->byte_count);
    for (std::uint32_t index = 0; index < ega_source_output->byte_count; ++index) {
        const auto cell = std::ranges::find_if(ega_memory->initialized_bytes,
            [&](const auto& candidate) {
                return candidate.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && candidate.location.segment == *ega_source_segment
                    && candidate.location.offset
                        == static_cast<std::uint16_t>(*ega_source_offset + index);
            });
        assert(cell != ega_memory->initialized_bytes.end());
        ega_source_bytes.push_back(cell->value);
    }
    assert(eon::to_hex(eon::sha256(ega_source_bytes))
        == ega_source_output->bytes_sha256);

    // Keep the MCGA function-$19 INT $91 as an evidence boundary. A detached
    // result sequence must be rejected without mutating runtime state.
    const auto compatibility_title_checkpoint = [&]() {
        const auto value = compatible_runtime.millennium_dos_title_compatibility_checkpoint();
        assert(value && value->title_initialization);
        return *value->title_initialization;
    };
    const auto compatibility_sequence = [&]() {
        return compatibility_title_checkpoint().last_sequence + 1;
    };
    const auto before_private_result = compatibility_title_checkpoint();
    const auto before_private_memory = compatible_runtime.native_runtime_memory_diagnostics();
    assert(before_private_memory);
    const auto rejected_private_result =
        compatible_runtime.observe_millennium_dos_title_private_interrupt_result(
            {compatibility_sequence() + 1U,0x0127,0x0129,0x0101,0x7202});
    assert(!rejected_private_result.accepted
        &&!rejected_private_result.error.empty());
    const auto after_private_result = compatibility_title_checkpoint();
    const auto after_private_memory = compatible_runtime.native_runtime_memory_diagnostics();
    assert(after_private_memory
        &&after_private_result.state==before_private_result.state
        &&after_private_result.last_sequence==before_private_result.last_sequence
        &&after_private_result.boundary.call_address
            ==before_private_result.boundary.call_address
        &&after_private_result.boundary.wrapper_address
            ==before_private_result.boundary.wrapper_address
        &&after_private_result.boundary.interrupt_address
            ==before_private_result.boundary.interrupt_address
        &&after_private_result.boundary.interrupt
            ==before_private_result.boundary.interrupt
        &&after_private_result.boundary.function==before_private_result.boundary.function
        &&after_private_result.boundary.record_segment
            ==before_private_result.boundary.record_segment
        &&after_private_result.boundary.record_offset
            ==before_private_result.boundary.record_offset
        &&after_private_result.boundary.result_observed
            ==before_private_result.boundary.result_observed
        &&after_private_result.boundary.stack_storage_modeled
            ==before_private_result.boundary.stack_storage_modeled
        &&after_private_result.register_effects.size()
            ==before_private_result.register_effects.size()
        &&after_private_result.memory_effects.size()
            ==before_private_result.memory_effects.size()
        &&after_private_memory->initialized_byte_count
            ==before_private_memory->initialized_byte_count
        &&after_private_memory->checksum==before_private_memory->checksum);
    const auto still_stopped = compatible_runtime.drive_millennium_dos_session();
    assert(still_stopped.accepted
        &&still_stopped.stop_reason
            ==eon::MillenniumDosSessionStopReason::external_observation
        &&still_stopped.stop_before_address==0x0127
        &&still_stopped.external_observation_requirement
        &&still_stopped.external_observation_requirement->kind
            ==eon::MillenniumDosTitleExternalObservationKind::private_interrupt_result
        &&still_stopped.eon_setup_int15_no_cassette
        &&still_stopped.steps==0);
    const auto still_checkpoint =
        compatible_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(still_checkpoint && still_checkpoint->title_initialization
        && still_checkpoint->title_initialization->state
            == progressed_initialization->title_initialization->state
        && still_checkpoint->title_initialization->last_sequence
            == progressed_initialization->title_initialization->last_sequence);

    eon::ReleaseRuntimeCoordinator colliding_runtime;
    assert(colliding_runtime.acquire(launch));
    assert(colliding_runtime.observe_input(eon::RuntimeInputObservation::ascii('1'))
        == eon::RuntimeInputDisposition::boundary_reached);
    const auto collision_request =
        colliding_runtime.tick_millennium_dos_compatibility_runner();
    assert(collision_request && collision_request->title_exec_requested);
    assert(colliding_runtime.observe_millennium_dos_title_child_process_entry(
        {collision_request->last_sequence + 1, 0x0336, 0x4b00, 0x068f,
            0x067a, 0x0100, 0x4568, 0x4568, 0x0102,
            eon::MillenniumDosTitleExecEntryProvenance::observed_process_entry}).accepted);
    const auto before_collision = colliding_runtime.native_runtime_memory_diagnostics();
    assert(before_collision);
    const auto collision = colliding_runtime.advance_millennium_dos_title_entry_prefix(
        {collision_request->last_sequence + 2, 0x0100, 0x0104, 0x1b80});
    assert(!collision.accepted && !collision.error.empty());
    const auto after_collision = colliding_runtime.native_runtime_memory_diagnostics();
    assert(after_collision
        && after_collision->initialized_byte_count
            == before_collision->initialized_byte_count
        && after_collision->checksum == before_collision->checksum);
    assert(colliding_runtime.session_snapshot()
        && colliding_runtime.session_snapshot()->kind
            == eon::RuntimeSessionKind::millennium_dos_sound_driver_boundary);
    assert(ega_runtime.observe_input(eon::RuntimeInputObservation::available_character())
        == eon::RuntimeInputDisposition::boundary_reached);
    auto post_input = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(post_input && post_input->title_initialization
        && post_input->title_initialization->continuation_address == 0x0127
        && post_input->title_initialization->eon_draw_outer_cx_initial == 5
        && post_input->title_initialization->eon_draw_outer_pass_count == 0
        && !post_input->title_initialization->eon_draw_outer_loop_completed
        && ega_runtime.session_snapshot()
        && ega_runtime.session_snapshot()->kind == eon::RuntimeSessionKind::millennium_dos_title
        && !ega_runtime.millennium_dos_title_to_game_checkpoint());
    for (std::uint64_t host_tick = 6; host_tick <= 10; ++host_tick) {
        const auto repeated_pass = ega_runtime.tick_millennium_dos_title_ega_retrace(
            generation, host_tick);
        if (!repeated_pass.accepted) throw std::runtime_error(repeated_pass.error);
    }
    post_input = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(post_input && post_input->title_initialization
        && post_input->title_initialization->continuation_address == 0x196e
        && post_input->title_initialization->eon_ega_draw_rows.size() == 150
        && post_input->title_initialization->eon_draw_outer_cx_initial == 5
        && post_input->title_initialization->eon_draw_outer_cx_remaining == 0
        && post_input->title_initialization->eon_draw_outer_pass_count == 5
        && post_input->title_initialization->eon_draw_outer_loop_completed
        && ega_runtime.session_snapshot()
        && ega_runtime.session_snapshot()->kind == eon::RuntimeSessionKind::millennium_dos_title
        && !ega_runtime.millennium_dos_title_to_game_checkpoint());
    assert(ega_runtime.observe_input(eon::RuntimeInputObservation::available_character())
        == eon::RuntimeInputDisposition::ignored);
    return 0;
}

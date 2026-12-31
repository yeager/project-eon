#include "engine/runtime_host.hpp"
#include "deuteros_amiga_selected_research_none_copy_test.hpp"
#include "deuteros_amiga_training_pending_audio_test.hpp"
#include "deuteros_amiga_research_after_none_marker_test.hpp"
#include "deuteros_amiga_research_action_return_test.hpp"
#include "deuteros_amiga_research_hover_loop_test.hpp"
#include "deuteros_amiga_research_pause_return_test.hpp"
#include "deuteros_amiga_research_changed_display_test.hpp"
#include "deuteros_amiga_research_turn_status_test.hpp"
#include "deuteros_amiga_research_project_completion_test.hpp"
#include "deuteros_amiga_research_project_skill_test.hpp"
#include "deuteros_amiga_research_project_special_test.hpp"
#include "deuteros_amiga_research_special_service_prefix_test.hpp"
#include "deuteros_amiga_research_special_panel_test.hpp"
#include "deuteros_amiga_research_special_palette_test.hpp"
#include "deuteros_amiga_research_special_selector_test.hpp"
#include "deuteros_amiga_research_special_descriptor_test.hpp"
#include "deuteros_amiga_research_disk_identity_test.hpp"
#include "deuteros_amiga_post_timer_disk_identity_test.hpp"
#include "deuteros_amiga_post_timer_vblank_register_test.hpp"
#include "deuteros_amiga_post_timer_view_restore_test.hpp"
#include "deuteros_amiga_post_timer_view_restore_copy_test.hpp"
#include "deuteros_amiga_post_timer_restore_identity_test.hpp"
#include "deuteros_amiga_post_timer_restore_tail_copy_test.hpp"
#include "deuteros_amiga_post_timer_view_disk_block_test.hpp"
#include "deuteros_amiga_post_timer_view_input_send_test.hpp"
#include "deuteros_amiga_post_timer_view_exec_cleanup_test.hpp"
#include "deuteros_amiga_post_timer_bootstrap_handoff_test.hpp"
#include "deuteros_amiga_research_descriptor_hit_test.hpp"
#include "deuteros_amiga_research_descriptor_action_test.hpp"
#include "deuteros_amiga_research_department_return_test.hpp"
#include "deuteros_amiga_active_training_queue_test.hpp"
#include "deuteros_amiga_active_training_resume_test.hpp"
#include "deuteros_amiga_second_training_queue_test.hpp"
#include "deuteros_amiga_third_training_queue_test.hpp"
#include "deuteros_amiga_turn_fraction_test.hpp"
#include "deuteros_amiga_turn_records_test.hpp"
#include "deuteros_amiga_turn_ship_scan_test.hpp"
#include "deuteros_amiga_ship_turn_status_test.hpp"
#include "deuteros_amiga_ship_turn_resume_test.hpp"
#include "deuteros_amiga_turn_research_gate_test.hpp"
#include "deuteros_amiga_turn_research_team_entry_test.hpp"
#include "deuteros_amiga_research_team_status_entry_test.hpp"
#include "deuteros_amiga_research_team_progress_test.hpp"
#include "deuteros_amiga_research_team_progress_carry_test.hpp"
#include "deuteros_amiga_research_team_completion_test.hpp"
#include "deuteros_amiga_research_team_completion_packed_test.hpp"
#include "deuteros_amiga_research_completion_return_test.hpp"
#include "deuteros_amiga_research_team_skill_return_test.hpp"
#include "deuteros_amiga_research_team_skill_test.hpp"
#include "deuteros_amiga_research_skill_display_test.hpp"
#include "deuteros_amiga_research_ship_scan_test.hpp"
#include "deuteros_amiga_research_after_ship_scan_test.hpp"
#include "deuteros_amiga_research_ship_status_tick_test.hpp"
#include "deuteros_amiga_research_ship_scan_resume_test.hpp"
#include "deuteros_amiga_research_turn_status_return_test.hpp"
#include "deuteros_amiga_research_turn_maintenance_scan_test.hpp"
#include "deuteros_amiga_research_turn_maintenance_timer_test.hpp"
#include "deuteros_amiga_research_turn_maintenance_resume_test.hpp"
#include "deuteros_amiga_research_turn_maintenance_return_test.hpp"
#include "deuteros_amiga_turn_next_status_scan_test.hpp"
#include "deuteros_amiga_turn_next_status_timer_test.hpp"
#include "deuteros_amiga_turn_next_status_expiry_test.hpp"
#include "deuteros_amiga_turn_next_status_empty_dispatch_test.hpp"
#include "deuteros_amiga_turn_next_status_resume_test.hpp"
#include "deuteros_amiga_turn_next_status_no_maintenance_test.hpp"
#include "deuteros_amiga_idle_first_training_queue_test.hpp"
#include "deuteros_amiga_turn_countdown_expiry_test.hpp"
#include "deuteros_amiga_research_team_allocation_test.hpp"
#include "deuteros_amiga_research_unqualified_test.hpp"
#include <tuple>
#include "engine/deuteros_amiga_department_hover_text_eon.hpp"
#include "engine/deuteros_amiga_earth_zoom_eon.hpp"
#include "deuteros_amiga_earth_zoom_pixels_test.hpp"
#include "deuteros_amiga_earth_zoom_return_test.hpp"
#include "data/amiga_adf.hpp"
#include "data/deuteros_amiga_loader.hpp"
#include "data/sha256.hpp"
#include "engine/deuteros_amiga_bootstrap_dispatch.hpp"
#include "engine/deuteros_amiga_bootstrap_exec_policy.hpp"
#include "engine/deuteros_amiga_bootstrap_lifecycle.hpp"
#include "engine/deuteros_amiga_bootstrap_counter_cell_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_owned_title_selector.hpp"
#include "engine/deuteros_amiga_title_planar_command_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_text_color.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_owned_tail_selection.hpp"
#include "deuteros_amiga_research_dispatch_test.hpp"
#include "deuteros_amiga_research_status_prefix_test.hpp"
#include "deuteros_amiga_research_status_render_test.hpp"
#include "deuteros_amiga_research_status_return_test.hpp"
#include "deuteros_amiga_research_status_blit_test.hpp"
#include "deuteros_amiga_production_entry_test.hpp"
#include "deuteros_amiga_production_palette_test.hpp"
#include "deuteros_amiga_production_first_view_test.hpp"
#include "deuteros_amiga_production_second_view_test.hpp"
#include "deuteros_amiga_production_third_view_test.hpp"
#include "deuteros_amiga_production_status_prefix_test.hpp"
#include "deuteros_amiga_production_status_layout_test.hpp"
#include "deuteros_amiga_production_status_progress_layout_test.hpp"
#include "deuteros_amiga_production_status_progress_graphics_test.hpp"
#include "deuteros_amiga_production_status_indexed_text_entry_test.hpp"
#include "deuteros_amiga_production_status_indexed_first_glyph_render_test.hpp"
#include "deuteros_amiga_production_status_indexed_word_return_test.hpp"
#include "deuteros_amiga_production_status_progress_layout_graphics_test.hpp"
#include "engine/deuteros_amiga_callback_post_text_dispatch_eon.hpp"
#include "game_text_localization.hpp"
#include "platform/game_data.hpp"
#include "deuteros_amiga_action_wait_test.hpp"
#include "deuteros_amiga_training_offscreen_test.hpp"
#include "deuteros_amiga_training_conditional_test.hpp"
#include "deuteros_amiga_training_view_test.hpp"
#include "deuteros_amiga_training_return_test.hpp"
#include "deuteros_amiga_training_control_text_test.hpp"
#include "deuteros_amiga_training_complete_test.hpp"
#include "deuteros_amiga_training_mode_return_test.hpp"
#include "deuteros_amiga_changed_mode_stream_test.hpp"
#include "deuteros_amiga_training_packed_text_test.hpp"
#include "deuteros_amiga_training_packed_label_test.hpp"
#include "deuteros_amiga_training_input_wait_test.hpp"
#include "deuteros_amiga_training_no_change_return_test.hpp"
#include "deuteros_amiga_training_no_change_mode_test.hpp"
#include "deuteros_amiga_training_no_change_input_test.hpp"
#include "deuteros_amiga_training_adjustment_release_test.hpp"
#include "deuteros_amiga_training_adjustment_continuation_test.hpp"
#include "deuteros_amiga_training_highlight_reuse_test.hpp"
#include "deuteros_amiga_training_slot_six_dispatch_test.hpp"
#include "deuteros_amiga_training_slot_six_return_test.hpp"
#include "deuteros_amiga_title_clock_prefix_test.hpp"
#include "deuteros_amiga_clock_active_sequence_draw_test.hpp"
#include "deuteros_amiga_research_ship_status_scan_test.hpp"
#include "deuteros_amiga_research_ship_status_dispatch_test.hpp"
#include "deuteros_amiga_time_button_initial_call_test.hpp"
#include "deuteros_amiga_time_idle_initial_test.hpp"
#include "deuteros_amiga_turn_secondary_status_scan_test.hpp"
#include "deuteros_amiga_turn_post_status_test.hpp"
#include "deuteros_amiga_turn_post_final_status_test.hpp"
#include "deuteros_amiga_turn_post_queue_scan_test.hpp"
#include "deuteros_amiga_turn_post_queue_return_test.hpp"
#include "deuteros_amiga_turn_post_queue_status_test.hpp"
#include "deuteros_amiga_turn_post_queue_cleanup_test.hpp"
#include "deuteros_amiga_turn_post_queue_record_status_test.hpp"
#include "deuteros_amiga_turn_post_queue_record_dispatch_test.hpp"
#include "deuteros_amiga_turn_post_queue_record_clear_test.hpp"
#include "deuteros_amiga_turn_post_queue_record_command_test.hpp"
#include "deuteros_amiga_turn_post_queue_record_display_test.hpp"
#include "deuteros_amiga_turn_post_queue_resume_test.hpp"
#include "deuteros_amiga_turn_post_queue_complete_test.hpp"
#include "deuteros_amiga_turn_post_queue_flags_test.hpp"
#include "deuteros_amiga_research_turn_color_test.hpp"
#include "deuteros_amiga_research_turn_first_glyph_test.hpp"
#include "deuteros_amiga_research_turn_glyph_continue_test.hpp"
#include "deuteros_amiga_research_turn_text_projection_test.hpp"
#include "deuteros_amiga_research_turn_status_after_label_test.hpp"
#include "deuteros_amiga_research_turn_status_redraw_test.hpp"
#include "deuteros_amiga_automatic_research_return_test.hpp"
#include "deuteros_amiga_automatic_research_shared_return_test.hpp"
#include "deuteros_amiga_automatic_research_pending_shared_return_test.hpp"
#include "deuteros_amiga_released_training_call_test.hpp"
#include "deuteros_amiga_callback_action_no_change_test.hpp"
#include "deuteros_amiga_continuous_session_test.hpp"
#include "deuteros_amiga_second_queue_host_test.hpp"
#include "deuteros_amiga_research_completion_host_test.hpp"
#include "deuteros_amiga_production_order_host_test.hpp"
#include "deuteros_amiga_title_clock_status_test.hpp"
#include "deuteros_amiga_action_label_test.hpp"
#include "deuteros_amiga_earth_city_entry_test.hpp"
#include "deuteros_amiga_earth_city_command_test.hpp"
#include "deuteros_amiga_earth_city_planar_test.hpp"
#include "deuteros_amiga_news_english_report_test.hpp"
#include "deuteros_amiga_post_language_dispatch_test.hpp"
#include "deuteros_amiga_english_initializer_text_test.hpp"
#include "deuteros_amiga_english_initializer_dispatch_test.hpp"
#include "deuteros_amiga_english_first_command_test.hpp"
#include "deuteros_amiga_boot_bitmap_bridge_test.hpp"
#include "deuteros_amiga_boot_auxiliary_view_handoff_test.hpp"
#include "deuteros_amiga_boot_frame_policy_test.hpp"
#include "deuteros_amiga_load_view_links_test.hpp"
#include "deuteros_amiga_boot_view_links_test.hpp"
#include "deuteros_amiga_boot_second_view_test.hpp"
#include "deuteros_amiga_scheduler_view_prefix_test.hpp"
#include "deuteros_amiga_selected_view_frame_test.hpp"
#include "deuteros_amiga_partial_selected_view_test.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

static void test_french_time_after_research(eon::RuntimeHost& host, const eon::Translator& translator) {
    using Kind = eon::DeuterosAmigaInputDeviceEonHostEventKind;
    {
        const auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!state || !state->native_research_action_return || !state->native_research_input_wait
            || state->native_research_input_wait->waiting_for_release
            || state->native_research_input_wait->stop_before_address != 0x223f0)
            throw std::runtime_error("French Research second release gate: action="
                + std::to_string(state && state->native_research_action_return.has_value()) + " wait="
                + std::to_string(state && state->native_research_input_wait
                    ? state->native_research_input_wait->stop_before_address : 0));
    }
    const auto motion = host.observe_deuteros_amiga_sdl_input_event({Kind::mouse_motion,
        0, 0, 0, 8, 18, false});
    const auto click = host.observe_deuteros_amiga_sdl_input_event({Kind::mouse_button_down,
        0, 1, 0x4000, 8, 18, false});
    const auto time = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!motion.accepted || motion.title_hit_selection_boundary
        || !click.accepted || click.title_hit_selection_boundary || !time || !time->native_callback_action_wait)
        throw std::runtime_error(std::string("French Time after Research: ")
            + "motion=" + motion.title_hit_selection_boundary.value_or(motion.error)
            + " click=" + click.title_hit_selection_boundary.value_or(click.error));
    const auto release = host.observe_deuteros_amiga_sdl_input_event({Kind::mouse_button_up,
        0, 1, 0, 8, 18, false});
    const auto press = host.observe_deuteros_amiga_sdl_input_event({Kind::mouse_button_down,
        0, 1, 0x4000, 8, 18, false});
    if (!release.accepted || release.title_hit_selection_boundary || !press.accepted || press.title_hit_selection_boundary)
        throw std::runtime_error("French Time repeated action: "
            + press.title_hit_selection_boundary.value_or(press.error));
    const auto final_release = host.observe_deuteros_amiga_sdl_input_event({Kind::mouse_button_up,
        0, 1, 0, 8, 18, false});
    if (!final_release.accepted || final_release.title_hit_selection_boundary)
        throw std::runtime_error("French Time final release: "
            + final_release.title_hit_selection_boundary.value_or(final_release.error));
    const auto timed = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!timed || !timed->native_callback_action_resume || !timed->native_callback_action_input_return
        || !timed->native_callback_action_input_return->selector_resumed
        || (timed->native_callback_action_return && (!timed->native_callback_action_label
            || !timed->native_callback_action_label->text_key.ends_with("-french"))))
        throw std::runtime_error("French Time return after Research is missing");
    const auto surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
    if (!surface || !std::ranges::any_of(surface->text_overlays, [&](const auto& text) {
        return text.utf8 == translator.translate("None");
    })) throw std::runtime_error("French Time Research status overlay is missing");
}

static int test_deuteros_amiga_exec_runtime_impl(const std::filesystem::path& root, const bool english_only,
    const bool training_only = false, const bool research_only = false, const bool production_only = false,
    const bool slot_six_only = false, const bool time_button_only = false, const bool continuous_only = false,
    const bool research_reentry = false, const bool second_queue_only = false,
    const bool production_order_only = false, const bool production_interrupt_only = false,
    const bool french_live = false, const bool french_time = false, const bool french_research = false) {
    const auto releases = eon::find_release_archives(root);
    const auto release = std::ranges::find_if(releases, [](const auto& item) {
        return item.game == eon::Game::deuteros
            && item.platform == eon::Platform::amiga
            && item.language == "en";
    });
    assert(release != releases.end());

    eon::LaunchRequest request;
    request.game = release->game;
    request.platform = release->platform;
    request.release_language = release->language;
    request.release_sha256 = release->sha256;
    eon::RuntimeHost host;
    assert(host.launch_direct(request, releases).accepted());

    const auto started = host.advance(1'000);
    assert(started.opening_started && started.opening_active);
    assert(host.advance(1'019).opening.events.empty());
    assert(host.observe_input(eon::RuntimeInputObservation::opening_input_held(true))
        == eon::RuntimeInputDisposition::observed);
    assert(host.advance(1'020).opening.events.size() == 1);

    bool title_handoff = false;
    for (std::uint64_t tick = 0; tick < 128 && !title_handoff; ++tick) {
        title_handoff = host.advance(1'240 + tick * 20U).opening.title_handoff;
    }
    assert(title_handoff);
    assert(host.state() == eon::NativeSessionState::deuteros_amiga_title_program_entry);

    const auto driven = host.drive_deuteros_amiga_session(256);
    if (!driven.accepted || driven.stop_before_address != 0xfceede) {
        std::cerr << "Deuteros drive: " << driven.error << " stop="
                  << std::hex << driven.stop_before_address << std::dec << '\n';
    }
    assert(driven.accepted && driven.stop_reason
            == eon::DeuterosAmigaSessionStopReason::external_observation
        && driven.stop_before_address == 0xfceede);
    const auto checkpoint = host.deuteros_amiga_title_exec_compatibility_checkpoint();
    assert(checkpoint && checkpoint->runtime_generation != 0
        && checkpoint->context.generation == checkpoint->runtime_generation
        && checkpoint->stop_before_address == 0x4046c
        && checkpoint->context.last_sequence == 2
        && checkpoint->provenance
            == eon::DeuterosAmigaExecCompatibilityProvenance::eon_native_kickstart_13_subset);
    const auto dependency = host.deuteros_amiga_title_dependency_chain_checkpoint();
    const std::array<eon::DeuterosAmigaTitleCustomRegisterShadowIntent, 4> expected_intents{{
        {0x40498, 0xdff000, 0x40, 0x7fff},
        {0x4049e, 0xdff000, 0x42, 0x7fff},
        {0x404a4, 0xdff000, 0x9a, 0xc000},
        {0x404aa, 0xdff000, 0x96, 0x87ff}}};
    assert(dependency && dependency->native_exec_compatibility
        && dependency->native_graphics_compatibility
        && dependency->exec.observed_returns[0]
        && dependency->exec.observed_returns[1]
        && dependency->open_library
        && dependency->native_graphics_compatibility->generation
            == dependency->native_exec_compatibility->runtime_generation
        && dependency->native_graphics_compatibility->provenance
            == eon::DeuterosAmigaGraphicsEonProvenance::eon_native_graphics_library_subset
        && dependency->native_graphics_compatibility->state
            == eon::DeuterosAmigaGraphicsEonState::stopped_before_custom_chip_boundary
        && dependency->native_graphics_compatibility->stop_before_address == 0x40498
        && dependency->native_graphics_compatibility->library_token != 0
        && (dependency->native_graphics_compatibility->display_base == 0xab00
            || dependency->native_graphics_compatibility->display_base == 0x8ab00)
        && dependency->native_graphics_compatibility->display_byte_count == 0x7d00
        && !dependency->native_graphics_compatibility->title_plane_layout_established
        && !dependency->native_graphics_compatibility->observation_api_mutated
        && dependency->native_title_startup_compatibility
        && dependency->native_title_startup_compatibility->generation
            == dependency->native_graphics_compatibility->generation
        && dependency->native_title_startup_compatibility->provenance
            == eon::DeuterosAmigaTitleStartupEonProvenance::
                eon_native_custom_register_shadow_and_title_local_prefix
        && dependency->native_title_startup_compatibility->state
            == eon::DeuterosAmigaTitleStartupEonState::stopped_before_open_device
        && dependency->native_title_startup_compatibility->port_registered
        && dependency->native_title_startup_compatibility->stop_before_address == 0x1efb0
        && dependency->native_title_startup_compatibility->open_device_call_address == 0x1efb0
        && dependency->native_title_startup_compatibility->open_device_name_address == 0x1edfc
        && dependency->native_title_startup_compatibility->open_device_request_address == 0x1eefa
        && dependency->native_title_startup_compatibility->open_device_exec_vector == -0x1bc
        && dependency->native_title_startup_compatibility->open_device_return_address == 0x1efb4
        && dependency->native_title_startup_compatibility->open_device_d0 == 0
        && dependency->native_title_startup_compatibility->open_device_d1 == 0
        && !dependency->native_title_startup_compatibility->open_device_result_observed
        && !dependency->native_title_startup_compatibility->hardware_written
        && !dependency->native_title_startup_compatibility->observation_boundary_mutated
        && dependency->native_title_startup_compatibility->custom_register_intents
            == expected_intents);
    assert(dependency->native_input_device_compatibility
        && dependency->native_input_device_compatibility->generation
            == dependency->native_title_startup_compatibility->generation
        && dependency->native_input_device_compatibility->provenance
            == eon::DeuterosAmigaInputDeviceEonProvenance::
                eon_native_input_device_compatibility
        && dependency->native_input_device_compatibility->state
            == eon::DeuterosAmigaInputDeviceEonState::handler_registered
        && dependency->native_input_device_compatibility->eon_open_device_succeeded
        && dependency->native_input_device_compatibility->eon_handler_registered
        && !dependency->native_input_device_compatibility->original_open_device_result_observed
        && !dependency->native_input_device_compatibility->original_send_io_result_observed
        && !dependency->native_input_device_compatibility->sdl_event_mapping_installed
        && dependency->native_input_device_compatibility->stop_before_address == 0x1f056);
    assert(dependency->native_response_queue_compatibility
        && dependency->native_response_queue_compatibility->generation
            == dependency->native_title_startup_compatibility->generation
        && dependency->native_response_queue_compatibility->consumed_count == 0
        && dependency->native_response_queue_compatibility->empty_count == 0);
    assert(dependency->native_find_task_compatibility
        && dependency->native_find_task_compatibility->generation
            == dependency->native_title_startup_compatibility->generation
        && dependency->native_find_task_compatibility->task_address >= 0x00800000
        && dependency->native_find_task_compatibility->task_address < 0x01000000
        && dependency->native_find_task_compatibility->task_object_size == 0x20
        && dependency->native_find_task_compatibility->eon_stack_size == 0x100
        && dependency->native_find_task_compatibility->find_task_result
            == dependency->native_find_task_compatibility->task_address
        && dependency->native_find_task_compatibility->stop_before_address == 0x20708
        && !dependency->native_find_task_compatibility->amiga_os_task_layout_claimed
        && !dependency->native_find_task_compatibility->observation_boundary_mutated);
    assert(dependency->native_add_port_compatibility
        && dependency->native_add_port_compatibility->generation
            == dependency->native_find_task_compatibility->generation
        && dependency->native_add_port_compatibility->port_address == 0x2061c
        && dependency->native_add_port_compatibility->task_address
            == dependency->native_find_task_compatibility->task_address
        && dependency->native_add_port_compatibility->eon_private_registry_contains_port
        && dependency->native_add_port_compatibility->eon_message_list_initialized
        && !dependency->native_add_port_compatibility->amiga_exec_public_list_mutated
        && !dependency->native_add_port_compatibility->original_add_port_return_observed
        && !dependency->native_add_port_compatibility->observation_boundary_mutated
        && dependency->native_add_port_compatibility->continuation_address == 0x2072e
        && dependency->native_add_port_compatibility->caller_d0_value == 0
        && dependency->native_add_port_compatibility->caller_d1_value == 0);
    assert(dependency->native_trackdisk_compatibility
        && dependency->native_trackdisk_compatibility->generation
            == dependency->native_add_port_compatibility->generation
        && dependency->native_trackdisk_compatibility->disk_sha256
            == eon::DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256
        && dependency->native_trackdisk_compatibility->data_disk_sha256
            == eon::DeuterosAmigaTrackdiskEonCompatibilityService::data_disk_sha256
        && dependency->native_trackdisk_compatibility->open_device_call_address == 0x20732
        && dependency->native_trackdisk_compatibility->open_device_request_address == 0x205e4
        && dependency->native_trackdisk_compatibility->eon_open_device_result == 0
        && dependency->native_trackdisk_compatibility->completed_read_count == 4
        && dependency->native_trackdisk_compatibility->opened
        && dependency->native_trackdisk_compatibility->title_load_media_prefetched_by_eon
        && dependency->native_trackdisk_compatibility->title_load_prefetch_sha256
            == "9e8a1946d3c5e9ebb42c66f409669d55fd15cbb2f2c2ed17fd2cff59b89c47d0"
        && dependency->native_trackdisk_compatibility->title_load_media_staged_by_eon
        && dependency->native_trackdisk_compatibility->title_load_eon_doio_completed
        && dependency->native_trackdisk_compatibility->title_load_selector_eon_read
        && dependency->native_trackdisk_compatibility->title_load_selector_value == 0
        && !dependency->native_trackdisk_compatibility->title_load_copy_staged_by_eon
        && !dependency->native_trackdisk_compatibility->title_load_original_doio_payload_observed
        && !dependency->native_trackdisk_compatibility->disk_source_mutated
        && !dependency->native_trackdisk_compatibility->original_open_device_result_observed
        && !dependency->native_trackdisk_compatibility->original_exec_boundary_mutated
        && dependency->native_trackdisk_compatibility->stop_before_address == 0x404ce
        && dependency->native_trackdisk_compatibility->second_open_device_call_address == 0x2079c
        && dependency->native_trackdisk_compatibility->second_open_device_request_address == 0x2063e
        && dependency->native_trackdisk_compatibility->second_open_device_unit == 1
        && dependency->native_trackdisk_compatibility->second_open_device_call_verified
        && dependency->native_trackdisk_compatibility->data_disk_opened
        && dependency->native_trackdisk_compatibility->eon_data_open_device_result == 0
        && dependency->native_trackdisk_compatibility->data_disk_open_result_is_eon_policy
        && !dependency->native_trackdisk_compatibility->original_data_open_device_result_observed
        && dependency->native_add_port_compatibility->eon_private_registry_contains_second_port
        && dependency->native_add_port_compatibility->second_message_list_initialized
        && dependency->native_add_port_compatibility->second_continuation_address == 0x2079c);
    assert(dependency->native_post_exec_graphics_compatibility
        && dependency->native_post_exec_graphics_compatibility->generation
            == dependency->native_trackdisk_compatibility->generation
        && dependency->native_post_exec_graphics_compatibility->call_address == 0x403e0
        && dependency->native_post_exec_graphics_compatibility->palette_target_token == 0x12e12
        && dependency->native_post_exec_graphics_compatibility->palette_source_address == 0x1ed24
        && dependency->native_post_exec_graphics_compatibility->color_count == 20
        && dependency->native_post_exec_graphics_compatibility->palette_source_sha256
            == eon::DeuterosAmigaPostExecGraphicsEonCompatibilityService::palette_sha256
        && dependency->native_post_exec_graphics_compatibility->state_init_entry == 0x20510
        && dependency->native_post_exec_graphics_compatibility->copied_word_source_value == 0
        && dependency->native_post_exec_graphics_compatibility->copied_word_source_file_offset == 0x7b276
        && dependency->native_post_exec_graphics_compatibility->loaded_stage_sha256
            == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
        && dependency->native_post_exec_graphics_compatibility->copied_word_from_hash_bound_title_image
        && dependency->native_post_exec_graphics_compatibility->state_init_return_completed
        && dependency->native_post_exec_graphics_compatibility->return_address == 0x40400
        && dependency->native_post_exec_graphics_compatibility->stop_before_address == 0x40400
        && dependency->native_post_exec_graphics_compatibility->load_rgb4_return_is_void
        && !dependency->native_post_exec_graphics_compatibility->viewport_layout_claimed
        && !dependency->native_post_exec_graphics_compatibility->display_copy_claimed
        && !dependency->native_post_exec_graphics_compatibility->observation_api_mutated);
    const auto memory = host.native_runtime_memory_checkpoint();
    assert(memory);
    std::unordered_map<std::uint32_t, std::uint8_t> linear_memory;
    linear_memory.reserve(memory->initialized_bytes.size());
    for (const auto& cell : memory->initialized_bytes) {
        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::linear
            && !cell.location.segment) {
            linear_memory.emplace(static_cast<std::uint32_t>(cell.location.offset),
                cell.value);
        }
    }
    const auto find_byte = [&](const std::uint32_t address) -> std::optional<std::uint8_t> {
        const auto found = linear_memory.find(address);
        return found == linear_memory.end() ? std::nullopt : std::optional{found->second};
    };
    const auto find_u32 = [&](const std::uint32_t address) -> std::optional<std::uint32_t> {
        const auto first = find_byte(address);
        const auto second = find_byte(address + 1U);
        const auto third = find_byte(address + 2U);
        const auto fourth = find_byte(address + 3U);
        if (!first || !second || !third || !fourth) return std::nullopt;
        return (static_cast<std::uint32_t>(*first) << 24U)
            | (static_cast<std::uint32_t>(*second) << 16U)
            | (static_cast<std::uint32_t>(*third) << 8U)
            | *fourth;
    };
    assert(dependency->native_graphics_compatibility->title_sprite_allocated
        && dependency->native_graphics_compatibility->title_sprite_number == 0
        && dependency->native_graphics_compatibility->title_sprite_image_bound
        && dependency->native_graphics_compatibility->title_sprite_move_prefix_applied
        && dependency->native_graphics_compatibility->eon_sprite_slots[0] == 0x1ffda
        && dependency->native_graphics_compatibility->eon_sprite_slots[1] == 0
        && dependency->native_graphics_compatibility->title_sprite_stop_before == 0xfceede
        && dependency->native_graphics_compatibility->title_sprite_viewport == 0x12e12
        && find_u32(0x1ffda) == 0x1ffe6
        && find_byte(0x1ffe4) == 0 && find_byte(0x1ffe5) == 0
        && find_byte(0x1ffde) == 0 && find_byte(0x1ffdf) == 12
        && find_byte(0x20092) == 0);
    for (const auto& [source, destination] : std::array<std::pair<std::uint32_t,std::uint32_t>,4>{{
            {0x1f372,0x1ffca},{0x1f374,0x1ffcc},{0x1f376,0x1ffd0},{0x1f378,0x1ffd2}}}) {
        assert(find_byte(source) && find_byte(source + 1)
            && find_byte(source) == find_byte(destination)
            && find_byte(source + 1) == find_byte(destination + 1));
    }
    // The first selection pass has already replaced the copy's $ffff
    // initial adjustments with the caller's literal $0001.
    assert(find_byte(0x1ee12) == 0 && find_byte(0x1ee13) == 1
        && find_byte(0x1ee10) == 0 && find_byte(0x1ee11) == 1);
    assert(find_u32(0x12fec)
            == dependency->native_graphics_compatibility->library_token
        && find_u32(0x12ff4)
            == dependency->native_graphics_compatibility->display_base
        && find_u32(0x12ff8) == 0
        && find_u32(0x37ef2) == dependency->native_graphics_compatibility->display_base
        && find_u32(0x37ef6) == 0
        && find_byte(0x12fd8) == 0 && find_byte(0x12fd9) == 0);
    assert(find_u32(0x12e42) == find_u32(0x12ff4)
        && find_u32(0x1f168) == find_u32(0x12ff4)
        && find_u32(0x12f42) == 0x14000);
    assert(find_byte(0x202c4) == 0 && find_byte(0x202c5) == 0
        && find_byte(0x2027e) == 0xf6 && find_byte(0x2027f) == 0x90
        && find_byte(0x2027c) == 0 && find_byte(0x2027d) == 0
        && find_u32(0x20280) == 1);
    assert(find_u32(0x20630) == 0x20634
        && find_u32(0x20634) == 0
        && find_u32(0x20638) == 0x20630
        && find_u32(0x20698) == 0x205e4
        && find_u32(0x206a0) == 0x205e4
        && find_u32(0x2069c) == 0x2063e
        && find_u32(0x2066e) == 0xffffffffU
        && find_byte(0x2065c) == 0
        && find_u32(0x1f97c) == 0x1c482
        && find_u32(0x205f2) == 0x2061c);
    assert(find_u32(0x20614) == 0xffffffffU
        && find_byte(0x20602) == 0
        && find_byte(0x2067e) == 4 && find_byte(0x2067f) == 0x7f
        && find_u32(0x20680) == 0x206ac
        && find_byte(0x20685) == 1
        && find_u32(0x20686)
            == dependency->native_find_task_compatibility->task_address);
    constexpr std::string_view trackdisk_name = "trackdisk.device";
    for (std::size_t index = 0; index < trackdisk_name.size(); ++index) {
        assert(find_byte(0x206ac + static_cast<std::uint32_t>(index))
            == static_cast<std::uint8_t>(trackdisk_name[index]));
    }
    assert(find_byte(0x206ac + static_cast<std::uint32_t>(trackdisk_name.size())) == 0
        && find_u32(0x205f2) == 0x2061c
        && find_u32(0x205f8) == 0 && find_u32(0x205fc) == 0
        && find_byte(0x20600) == 0 && find_byte(0x20601) == 0
        && find_byte(0x20602) == 0 && find_byte(0x20603) == 0
        && find_byte(0x2072e) == 0x2c && find_byte(0x2072f) == 0x78
        && find_byte(0x20730) == 0 && find_byte(0x20731) == 4
        && find_byte(0x20732) == 0x4e && find_byte(0x20733) == 0xae
        && find_byte(0x20734) == 0xfe && find_byte(0x20735) == 0x44);
    assert(find_u32(0x1ef5e) == 0
        && find_byte(0x1ef62) == 0
        && find_u32(0x1eeec) == 0x1eef0
        && find_u32(0x1eef0) == 0
        && find_u32(0x1eef4) == 0x1eeec
        && find_u32(0x1ef08) == 0x1eed8);
    assert(find_byte(0x20624) == 4 && find_byte(0x20625) == 0x7f
        && find_u32(0x20626) == 0x206ac && find_byte(0x2062b) == 1
        && find_u32(0x2062c)
            == dependency->native_find_task_compatibility->task_address
        && find_u32(dependency->native_find_task_compatibility->saved_d0_address)
            == dependency->native_find_task_compatibility->task_address);
    const auto empty_before = host.native_runtime_memory_checkpoint();
    assert(empty_before);
    const auto empty_call = host.observe_deuteros_amiga_response_queue_call({
        dependency->native_response_queue_compatibility->generation, 1, 0x40638, 0x1f238, 0x4063e,
        std::string(eon::DeuterosAmigaResponseQueueEonCompatibilityService::caller_sha256)});
    const auto empty_after = host.native_runtime_memory_checkpoint();
    assert(empty_call.accepted
        && empty_call.disposition == eon::DeuterosAmigaResponseQueueEonDisposition::returned_empty
        && empty_call.response_low_byte == 0
        && empty_call.pending_count_before == 0 && empty_call.pending_count_after == 0
        && empty_after && empty_after->initialized_bytes == empty_before->initialized_bytes
        && empty_after->applied_batch_count == empty_before->applied_batch_count
        && empty_call.checkpoint.empty_count == 1);
    const auto title_buffer = [&] {
        std::vector<std::uint8_t> bytes;
        bytes.reserve(dependency->native_graphics_compatibility->display_byte_count);
        for (std::uint32_t offset = 0;
             offset < dependency->native_graphics_compatibility->display_byte_count; ++offset) {
            const auto value = find_byte(
                dependency->native_graphics_compatibility->display_base + offset);
            assert(value);
            bytes.push_back(*value);
        }
        return bytes;
    }();
    const auto& prompt = dependency->native_language_prompt;
    assert(prompt && prompt->generation == dependency->native_graphics_compatibility->generation
        && prompt->eon_render_completed && !prompt->original_key_observed
        && !prompt->language_selected && prompt->stream_address == 0x1e4a1
        && prompt->stop_before_address == 0x389b0 && prompt->next_call_target == 0x1f238
        && prompt->next_call_return == 0x389b6
        && prompt->label_destinations[1] == prompt->label_destinations[0] + 0x140
        && prompt->label_destinations[2] == prompt->label_destinations[1] + 0x140);
    {
        const auto english=host.deuteros_amiga_localized_language_prompt_surface("en",eon::Translator{});
        assert(english && english->text_overlays.empty());
        const auto spanish=eon::Translator::from_language("es");
        const auto localized=host.deuteros_amiga_localized_language_prompt_surface("es",spanish);
        assert(localized && localized->text_overlays.size()==3);
        for (const auto& overlay:localized->text_overlays) {
            assert(!overlay.utf8.empty() && overlay.height==8 && overlay.width>0
                && overlay.x+overlay.width<=localized->width
                && overlay.y+overlay.height<=localized->height && (overlay.rgba&0xffU)==0xffU);
        }
    }
    assert(std::ranges::any_of(title_buffer, [](const auto value) { return value != 0; }));
    assert(find_u32(0x1f96c) == 0x1f964 && find_u32(0x1f970) == 0x1f8ec);
    for (std::uint32_t row = 0; row < 8; ++row) {
        const auto font = find_byte(0x1f46e + ('1' - 0x20) * 8 + row);
        assert(font);
        for (std::uint32_t plane = 0; plane < 4; ++plane)
            assert(find_byte(prompt->destination + row * 0x28 + plane * 0x1f40) == font);
    }
    const auto mouse_motion = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
        0, 0, 0, 32, 24, false});
    assert(mouse_motion.accepted && !mouse_motion.title_hit_selection
        && !mouse_motion.title_initializer_eon_candidate);
    const auto mouse_click = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
        0, 1, 0x2000, 32, 64, false});
    assert(mouse_click.accepted && !mouse_click.title_hit_selection
        && !mouse_click.title_pre_dispatch && !mouse_click.title_initializer_eon_candidate);
    const eon::Translator english_title;
    assert(!host.deuteros_amiga_localized_initializer_title_surface("en", english_title));

    // Continue only the detached Eon click candidate when the exact original
    // Disk 1 extents and selector-selected copy establish the first command.
    constexpr std::string_view disk_sha =
        "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38";
    const auto verified_media = eon::VerifiedReleaseMedia::open(*release);
    const auto disk_asset = verified_media.borrow(disk_sha);
    assert(disk_asset && disk_asset->size() == eon::AmigaAdf::standard_size);
    test_deuteros_amiga_action_labels(*disk_asset);
    {
        const auto original_hash = eon::to_hex(eon::sha256(*disk_asset));
        eon::NativeRuntimeMemory selected, destination;
        const auto seed = [&](eon::NativeRuntimeMemory& memory, std::size_t offset,
                              std::uint32_t address, std::size_t count, const char* id) {
            eon::NativeRuntimeEffectBatch batch{id, true, {}};
            for (std::size_t i = 0; i < count; ++i)
                batch.effects.push_back({i + 1U,
                    {eon::NativeRuntimeAddressSpace::linear, std::nullopt, address + i},
                    eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
                    (*disk_asset)[offset + i]});
            assert(memory.apply(batch).accepted);
        };
        seed(selected, 0x15dd7, 0x1c5d9, 4, "test-selected-outer-word");
        seed(destination, 0x775d9, 0x1c5d9, 4, "test-initial-outer-word");
        seed(selected, 0x169a1, 0x2a261, 16, "test-selected-outer-stream");
        seed(destination, 0x781a3, 0x1d1a3, 16, "test-initial-outer-stream");
        const auto source_checksum = selected.checksum();
        const auto before_left = destination.read_linear_range(0x1c5d9, 1);
        const auto before_right = destination.read_linear_range(0x1c5dc, 1);
        const auto stream_left = destination.read_linear_range(0x1d1a3, 1);
        const auto stream_right = destination.read_linear_range(0x1d1b2, 1);
        eon::DeuterosAmigaTitleInitializerEonCheckpoint candidate;
        candidate.generation = 1;
        candidate.eon_command_candidate = true;
        candidate.command_stream_address = 0x1d807;
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::transfer_outer_dispatch_word(
            2, candidate, selected, destination));
        assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::transfer_outer_dispatch_word(
            1, candidate, selected, destination));
        auto corrupt_source = selected;
        auto corrupt_destination = destination;
        const auto corrupt = [](eon::NativeRuntimeMemory& memory, std::uint32_t address, const char* id) {
            assert(memory.apply({id, true, {{1,
                {eon::NativeRuntimeAddressSpace::linear, std::nullopt, address},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, 0xff}}}).accepted);
        };
        corrupt(corrupt_source, 0x2a262, "test-corrupt-selected-stream");
        const auto destination_before = destination.checksum();
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::transfer_outer_dispatch_word(
            1, candidate, corrupt_source, destination));
        assert(destination.checksum() == destination_before);
        corrupt(corrupt_destination, 0x1d1a4, "test-corrupt-destination-stream");
        const auto corrupt_before = corrupt_destination.checksum();
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::transfer_outer_dispatch_word(
            1, candidate, selected, corrupt_destination));
        assert(corrupt_destination.checksum() == corrupt_before);
        assert(destination.read_linear_range(0x1c5da, 2) == selected.read_linear_range(0x1c5da, 2));
        assert(destination.read_linear_range(0x1c5d9, 1) == before_left);
        assert(destination.read_linear_range(0x1c5dc, 1) == before_right);
        assert(destination.read_linear_range(0x1d1a4, 14) == selected.read_linear_range(0x2a262, 14));
        assert(destination.read_linear_range(0x1d1a3, 1) == stream_left);
        assert(destination.read_linear_range(0x1d1b2, 1) == stream_right);
        {
            eon::NativeRuntimeMemory english_source, english_destination;
            seed(english_source, 0x775d9, 0x1c5d9, 4, "test-english-outer-word");
            seed(english_source, 0x780b4, 0x1d0b4, 16, "test-english-outer-stream");
            seed(english_destination, 0x775d9, 0x1c5d9, 4, "test-english-destination-word");
            seed(english_destination, 0x780b4, 0x1d0b4, 16, "test-english-destination-stream");
            auto english_candidate = candidate;
            english_candidate.command_stream_address = 0x1d6b7;
            const auto before = english_destination.checksum();
            assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::transfer_outer_dispatch_word(
                1, english_candidate, english_source, english_destination));
            assert(english_destination.checksum() == before);
        }
        assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::transfer_outer_dispatch_word(
            1, candidate, selected, destination));
        assert(selected.checksum() == source_checksum);
        assert(eon::to_hex(eon::sha256(*disk_asset)) == original_hash);
    }
    const eon::AmigaAdf original_disk{std::span<const std::uint8_t>(*disk_asset)};
    // View 0 retains the boot plane links. The title has cleared and
    // modified the linked buffer by this checkpoint.
    const auto boot_auxiliary = eon::decode_deuteros_amiga_bootstrap_auxiliary(
        original_disk.bytes(0xb000, 0x1800));
    std::size_t changed_display_bytes = 0;
    for (std::uint32_t plane = 0; plane < 4; ++plane) {
        assert(find_u32(0x12e42U + plane * 4U) == 0x8ab00U + plane * 8000U);
        for (std::uint32_t word = 0; word < 4000; ++word)
            for (std::uint32_t byte = 0; byte < 2; ++byte)
            {
                const auto actual = find_byte(0x8ab00U + plane * 8000U + word * 2U + byte);
                assert(actual);
                changed_display_bytes += *actual != boot_auxiliary.bytes[0x20U + (word * 4U + plane) * 2U + byte];
            }
    }
    assert(changed_display_bytes > 0);
    test_deuteros_amiga_load_view_links(original_disk);
    std::size_t training_text_count = 0;
    std::size_t shuttle_view_text_count = 0;
    for (const auto& definition : eon::game_text_definitions()) {
        if (definition.id.starts_with("deuteros.amiga.shuttle-view.")) {
            assert(eon::verify_game_text_source(definition, *disk_asset));
            ++shuttle_view_text_count;
        }
        if (definition.id.starts_with("deuteros.amiga.training.")) {
            assert(eon::verify_game_text_source(definition, *disk_asset));
            ++training_text_count;
        }
        if (definition.id == "deuteros.amiga.action.orbital-english"
            || definition.id == "deuteros.amiga.action.city-english"
            || definition.id == "deuteros.amiga.action.colony-english")
            assert(eon::verify_game_text_source(definition, *disk_asset));
    }
    assert(training_text_count == 6);
    assert(shuttle_view_text_count == 27);
    test_deuteros_amiga_news_english_report(original_disk);
    test_deuteros_amiga_english_post_language_dispatch(original_disk);
    test_deuteros_amiga_english_initializer_text(original_disk);
    test_deuteros_amiga_english_initializer_dispatch(original_disk);
    test_deuteros_amiga_english_first_command(original_disk);
    const auto boot_image = original_disk.bytes(0x2c00, 0x1600);
    test_deuteros_amiga_boot_view_links(boot_image);
    eon::NativeRuntimeMemory bridge_live;
    test_deuteros_amiga_boot_bitmap_bridge(boot_image,
        *dependency->native_graphics_compatibility, bridge_live);
    test_deuteros_amiga_boot_auxiliary_view_handoff(boot_image,
        original_disk.bytes(0xb000, 0x1800), *dependency->native_graphics_compatibility, bridge_live);
    test_deuteros_amiga_boot_frame_policy(boot_image,
        original_disk.bytes(0xb000, 0x1800), *dependency->native_graphics_compatibility, bridge_live);
    {
        const eon::AmigaLoadStage boot_stage{0x2c00, 0x1600, 0x12800, 0x12800};
        eon::NativeRuntimeMemory counter_memory;
        const auto location = [](const std::uint32_t address) {
            return eon::NativeRuntimeLocation{eon::NativeRuntimeAddressSpace::linear,
                std::nullopt, address};
        };
        assert(counter_memory.apply({"test-earlier-counter-write", true, {
            {1, location(0x12fe5), eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::big_endian, 0x7a},
            {2, location(0x12fe8), eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::big_endian, 0x91}}}).accepted);
        const auto preserved = eon::preserve_deuteros_amiga_bootstrap_counter_cell(
            boot_stage, boot_image, 1, counter_memory);
        assert(preserved.accepted && preserved.seeded_byte_mask == 0x0d
            && counter_memory.read_byte(location(0x12fe5)) == 0x7a
            && counter_memory.read_byte(location(0x12fe8)) == 0x91
            && counter_memory.read_byte(location(0x12fe4)) == boot_image[0x7e4]);
        const auto revision = counter_memory.revision();
        const auto repeated = eon::preserve_deuteros_amiga_bootstrap_counter_cell(
            boot_stage, boot_image, 1, counter_memory);
        assert(repeated.accepted && repeated.seeded_byte_mask == 0
            && counter_memory.revision() == revision);
        auto damaged = std::vector<std::uint8_t>(boot_image.begin(), boot_image.end());
        damaged[0] ^= 1U;
        assert(!eon::preserve_deuteros_amiga_bootstrap_counter_cell(
            boot_stage, damaged, 1, counter_memory).accepted
            && counter_memory.revision() == revision);
        auto wrong_stage = boot_stage;
        ++wrong_stage.destination;
        assert(!eon::preserve_deuteros_amiga_bootstrap_counter_cell(
            wrong_stage, boot_image, 1, counter_memory).accepted
            && !eon::preserve_deuteros_amiga_bootstrap_counter_cell(
            boot_stage, boot_image, 0, counter_memory).accepted);
    }
    auto boot_lifecycle = eon::DeuterosAmigaBootstrapLifecycle::begin(
        boot_image, {1, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300, 0x1400,
            0x10000, 0x80000});
    assert(boot_lifecycle && boot_lifecycle->memory().read_linear_range(0x12ff4, 4)
        == std::optional<std::vector<std::uint8_t>>({{0, 0, 0, 0}}));
    const auto boot_dispatch = boot_lifecycle->advance();
    assert(boot_dispatch && *boot_dispatch == 0x12910
        && boot_lifecycle->exec()->state().phase == 4
        && boot_lifecycle->memory().read_linear_range(0x12822, 4)
            == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x28, 0x26}})
        && boot_lifecycle->memory().read_linear_range(0x12834, 4)
            == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x28, 0x5e}})
        && boot_lifecycle->memory().read_linear_range(0x1286e, 4)
            == std::optional<std::vector<std::uint8_t>>({{0, 0, 0x11, 0}}));
    assert(!boot_lifecycle->advance());
    assert(boot_lifecycle->open_boot_trackdisk() == 0x1291c
        && boot_lifecycle->exec()->state().phase == 5
        && boot_lifecycle->exec()->state().d0 == 0
        && boot_lifecycle->memory().read_linear_range(0x1283a, 4)
            == std::optional<std::vector<std::uint8_t>>({{0, 0, 0x12, 0}})
        && boot_lifecycle->memory().read_linear_range(0x1283e, 4)
            == std::optional<std::vector<std::uint8_t>>({{0, 0, 0x13, 0}}));
    assert(!boot_lifecycle->open_boot_trackdisk());
    assert(boot_lifecycle->finish_boot_open() == 0x12a6a
        && boot_lifecycle->exec()->state().phase == 6
        && boot_lifecycle->memory().read_linear_range(0x12856, 4)
            == std::optional<std::vector<std::uint8_t>>({{0xff, 0xff, 0xff, 0xff}})
        && boot_lifecycle->memory().read_linear_range(0x12844, 1)
            == std::optional<std::vector<std::uint8_t>>({{0}}));
    assert(!boot_lifecycle->finish_boot_open());
    assert(boot_lifecycle->begin_display_dispatch() == 0x1300c
        && boot_lifecycle->exec()->state().phase == 7
        && !boot_lifecycle->begin_display_dispatch());
    assert(boot_lifecycle->open_boot_graphics() == 0x13028
        && boot_lifecycle->exec()->state().phase == 8
        && boot_lifecycle->memory().read_linear_range(0x12fec, 4)
            == std::optional<std::vector<std::uint8_t>>({{0, 0, 0x14, 0}})
        && boot_lifecycle->memory().read_linear_range(0x12ff4, 4)
            == std::optional<std::vector<std::uint8_t>>({{0, 0, 0xab, 0}}));
    assert(!boot_lifecycle->open_boot_graphics());
    assert(boot_lifecycle->query_boot_memory() == 0x13058
        && boot_lifecycle->exec()->state().phase == 11
        && boot_lifecycle->memory().read_linear_range(0x12ff4, 4)
            == std::optional<std::vector<std::uint8_t>>({{0, 8, 0xab, 0}}));
    assert(!boot_lifecycle->query_boot_memory());
    const auto boot_bitmap = boot_lifecycle->initialize_boot_bitmap();
    assert(boot_bitmap && boot_bitmap->accepted && boot_bitmap->eon_initialized
        && !boot_bitmap->original_execution_observed && boot_bitmap->plane_base == 0x8ab00
        && boot_bitmap->stop_before_address == 0x13148
        && boot_lifecycle->exec()->state().phase == 12);
    assert(boot_lifecycle->memory().read_linear_range(0x12e3a, 8)
        == std::optional<std::vector<std::uint8_t>>({{0, 40, 0, 200, 0, 4, 0, 0}}));
    for (std::uint32_t plane = 0; plane < 4; ++plane) {
        const auto address = 0x8ab00U + plane * 0x1f40U;
        assert(boot_lifecycle->memory().read_linear_range(0x12e42U + plane * 4U, 4)
            == std::optional<std::vector<std::uint8_t>>({{
                static_cast<std::uint8_t>(address >> 24U),
                static_cast<std::uint8_t>(address >> 16U),
                static_cast<std::uint8_t>(address >> 8U), static_cast<std::uint8_t>(address)}}));
    }
    assert(!boot_lifecycle->initialize_boot_bitmap());
    auto damaged_boot = std::vector<std::uint8_t>(boot_image.begin(), boot_image.end());
    damaged_boot[0] ^= 1U;
    assert(!eon::DeuterosAmigaBootstrapLifecycle::begin(
        damaged_boot, {1, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300, 0x1400,
            0x10000, 0x80000}));
    const auto reset_code = original_disk.bytes(0x2c00, 34);
    eon::NativeRuntimeMemory bootstrap_exec_memory;
    const eon::DeuterosAmigaBootstrapExecResources bootstrap_resources{
        1, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300, 0x1400,
        0x10000, 0x80000};
    assert(!eon::DeuterosAmigaBootstrapExecPolicy::begin(
        bootstrap_resources, reset_code, bootstrap_exec_memory));
    assert(bootstrap_exec_memory.apply({"test-bootstrap-exec-base", true, {{1,
        {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 4},
        eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian,
        bootstrap_resources.exec_base}}}).accepted);
    auto bootstrap_exec = eon::DeuterosAmigaBootstrapExecPolicy::begin(
        bootstrap_resources, reset_code, bootstrap_exec_memory);
    assert(bootstrap_exec);
    assert(!bootstrap_exec->user_state(0x12818, -0x9c, 0x1000, 0x7fff0));
    assert(bootstrap_exec->super_state(0x1280a, -0x96, 0x1000));
    assert(bootstrap_exec->state().supervisor && bootstrap_exec->state().d0 == 0x7fff0);
    assert(!bootstrap_exec->user_state(0x12818, -0x9c, 0x1000, 0x7fff0));
    assert(bootstrap_exec->user_state(0x12818, -0x9c, 0x1000, 0x7ff00));
    assert(!bootstrap_exec->state().supervisor && bootstrap_exec->state().phase == 2);
    const auto reset = eon::evaluate_deuteros_amiga_bootstrap_reset(reset_code, 0x12800, 0x1000);
    assert(reset && reset->stack_top == 0x12dca && reset->next_call == 0x1280a);
    assert(!eon::evaluate_deuteros_amiga_bootstrap_reset(reset_code, 0x13000, 0x1000));
    assert(!eon::evaluate_deuteros_amiga_bootstrap_reset(reset_code, 0x12800, std::nullopt));
    const eon::DeuterosAmigaBootstrapResetReturn first_reset{0x1280a, 0x1280e, 0x1000, -0x96};
    const eon::DeuterosAmigaBootstrapResetReturn second_reset{0x12818, 0x1281c, 0x1000, -0x9c};
    assert(eon::deuteros_amiga_bootstrap_reset_returns_match(*reset, 0x1000, first_reset, second_reset));
    assert(!eon::deuteros_amiga_bootstrap_reset_returns_match(*reset, 0x1000, second_reset, first_reset));
    const auto bootstrap_dispatch = original_disk.bytes(0x2e6a, 20);
    const auto needs_graphics = eon::evaluate_deuteros_amiga_bootstrap_dispatch(
        bootstrap_dispatch, 0);
    const auto already_configured = eon::evaluate_deuteros_amiga_bootstrap_dispatch(
        bootstrap_dispatch, 0x8ab00);
    assert(needs_graphics && needs_graphics->call_address == 0x12a76
        && needs_graphics->target == 0x13000 && needs_graphics->return_address == 0x12a7a);
    assert(already_configured && already_configured->call_address == 0x12a7e
        && already_configured->target == 0x12932 && already_configured->d0 == 0x8ab00);
    assert(!eon::evaluate_deuteros_amiga_bootstrap_dispatch(bootstrap_dispatch, std::nullopt));
    auto wrong_dispatch = std::vector<std::uint8_t>(bootstrap_dispatch.begin(), bootstrap_dispatch.end());
    wrong_dispatch[0] ^= 1U;
    assert(!eon::evaluate_deuteros_amiga_bootstrap_dispatch(wrong_dispatch, 0));
    const auto load_plan = eon::parse_deuteros_amiga_load_plan(original_disk);
    {
        // Recreate only the source spans needed by the repeated-pass reader
        // from the actual host's admitted memory, after its first pass.
        eon::NativeRuntimeMemory repeated;
        eon::NativeRuntimeEffectBatch snapshot{"test-deuteros-live-tail-selection",true,{}};
        const auto append = [&](const std::uint32_t address, const std::uint8_t value) {
            snapshot.effects.push_back({snapshot.effects.size()+1U,
                {eon::NativeRuntimeAddressSpace::linear,std::nullopt,address},
                eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
        };
        for (std::uint32_t i=0;i<168;++i) {
            const auto value=find_byte(0x20118+i);
            assert(value);
            append(0x20118+i,*value);
        }
        for (std::uint32_t i=0;i<16;++i) {
            const auto value=find_byte(0x20202+i);
            assert(value);
            append(0x20202+i,*value);
        }
        for (const auto address : std::array<std::uint32_t,8>{
                 {0x1ffc8,0x1ee10,0x1ffca,0x1ffcc,0x1ffce,0x1ee12,0x1ffd0,0x1ffd2}}) {
            for (std::uint32_t i=0;i<2;++i) {
                const auto value=find_byte(address+i);
                assert(value);
                append(address+i,*value);
            }
        }
        assert(repeated.apply(snapshot).accepted);
        const auto before=repeated.checksum();
        const auto selection=eon::read_deuteros_amiga_owned_repeated_tail_selection(repeated);
        assert(selection && selection->words[1]==1 && selection->words[5]==1
            && repeated.checksum()==before);
        auto wrong_reset=repeated;
        assert(wrong_reset.apply({"test-wrong-tail-reset",true,{{1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1ee11},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,0}}}).accepted);
        assert(!eon::read_deuteros_amiga_owned_repeated_tail_selection(wrong_reset));
        auto wrong_code=repeated;
        assert(wrong_code.apply({"test-wrong-tail-code",true,{{1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x20118},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,0}}}).accepted);
        assert(!eon::read_deuteros_amiga_owned_repeated_tail_selection(wrong_code));
    }
    {
        const auto initial_word = [&](const std::uint32_t address) {
            const auto bytes = original_disk.bytes(load_plan.title_stage.disk_offset
                + address - load_plan.title_stage.destination, 2);
            assert(bytes.size() == 2);
            return static_cast<std::uint16_t>((std::uint16_t{bytes[0]} << 8U) | bytes[1]);
        };
        const auto live_word = [&](const std::uint32_t address) {
            const auto hi = find_byte(address), lo = find_byte(address + 1U);
            assert(hi && lo);
            return static_cast<std::uint16_t>((std::uint16_t{*hi} << 8U) | *lo);
        };
        const auto select = [](const std::uint16_t current, const std::uint16_t adjustment,
                               const std::uint16_t lower, const std::uint16_t upper) {
            const auto sum = static_cast<std::uint16_t>(current + adjustment);
            if (static_cast<std::int16_t>(adjustment) < 0)
                return static_cast<std::int16_t>(sum) < 0 || sum < lower ? lower : sum;
            return sum < upper ? sum : upper;
        };
        const auto first=select(initial_word(0x1ffc8),0xffff,live_word(0x1ffca),live_word(0x1ffcc));
        const auto second=select(initial_word(0x1ffce),0xffff,live_word(0x1ffd0),live_word(0x1ffd2));
        assert(live_word(0x1ffc8) == select(first,1,live_word(0x1ffca),live_word(0x1ffcc))
            && live_word(0x1ffce) == select(second,1,live_word(0x1ffd0),live_word(0x1ffd2))
            && live_word(0x1ee10) == 1 && live_word(0x1ee12) == 1);
        assert(live_word(0x1ffe0) == static_cast<std::uint16_t>(
                static_cast<std::uint16_t>(live_word(0x1ffc8)-0x10U)>>1U)
            && live_word(0x1ffe2) == static_cast<std::uint16_t>(live_word(0x1ffce)-6U));
    }
    {
        const auto profile = eon::parse_deuteros_amiga_title_post_exec_load_service_profile(
            original_disk, load_plan);
        eon::DeuterosAmigaTitleLoadDoIoGate gate(profile);
        gate.begin(0x1000, 1);
        const auto payload = original_disk.bytes(0x13400, 0x5800);
        auto corrupted = std::vector<std::uint8_t>(payload.begin(), payload.end());
        corrupted[0] ^= 1;
        assert(!gate.accept_eon_media(corrupted, 0x205e4) && !gate.complete());
        assert(!gate.accept_eon_media(payload, 0x205e6) && !gate.complete());
        assert(gate.accept_eon_media(payload, 0x205e4) && gate.complete());
        assert(!gate.accept_eon_media(payload, 0x205e4));
        eon::DeuterosAmigaTitleLoadDoIoGate native_gate(profile);
        assert(native_gate.begin_eon(1));
        assert(!native_gate.observe_return({}));
        assert(native_gate.accept_eon_media(payload, 0x205e4) && native_gate.complete());
    }
    std::optional<eon::NativeRuntimeMemory> earth_planar_fixture;
    std::optional<eon::DeuterosAmigaTitleInitializerEonCheckpoint> earth_candidate_fixture;
    const auto original_stage = original_disk.bytes(
        load_plan.title_stage.disk_offset, load_plan.title_stage.length);
    const auto action_profile = eon::parse_deuteros_amiga_title_action_dispatch_profile(
        original_disk, load_plan);
    eon::NativeRuntimeMemory click_branch;
    eon::NativeRuntimeEffectBatch stage_image{"deuteros-test-original-title-stage", true, {}};
    stage_image.effects.reserve(original_stage.size());
    for (std::size_t index = 0; index < original_stage.size(); ++index) {
        stage_image.effects.push_back({index + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt,
                load_plan.title_stage.destination + index},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            original_stage[index]});
    }
    assert(click_branch.apply(stage_image).accepted);
    eon::test::check_deuteros_amiga_research_turn_status(click_branch);
    eon::test::check_deuteros_research_project_completion(click_branch);
    eon::test::check_deuteros_active_training_queue(click_branch);
    eon::test::check_deuteros_active_training_resume(click_branch);
    eon::test::check_deuteros_second_training_queue(click_branch);
    eon::test::check_deuteros_third_training_queue(click_branch);
    eon::test::check_deuteros_turn_fraction(click_branch);
    eon::test::check_deuteros_turn_records(click_branch);
    eon::test::check_deuteros_turn_ship_scan(click_branch);
    eon::test::check_deuteros_ship_turn_status(click_branch);
    eon::test::check_deuteros_ship_turn_resume(click_branch);
    eon::test::check_deuteros_turn_research_gate(click_branch);
    eon::test::check_deuteros_turn_research_team_entry(click_branch);
    eon::test::check_deuteros_research_team_status_entry(click_branch);
    eon::test::check_deuteros_research_team_progress(click_branch);
    eon::test::check_deuteros_research_team_progress_carry(click_branch);
    eon::test::check_deuteros_research_team_completion(click_branch);
    eon::test::check_deuteros_research_team_completion_packed(click_branch);
    eon::test::check_deuteros_research_completion_return(click_branch);
    eon::test::check_deuteros_research_team_skill_return(click_branch);
    eon::test::check_deuteros_research_team_skill(click_branch);
    eon::test::check_deuteros_research_skill_display(click_branch);
    eon::test::check_deuteros_research_ship_scan(click_branch);
    eon::test::check_deuteros_research_after_ship_scan(click_branch);
    eon::test::check_deuteros_research_ship_status_tick(click_branch);
    eon::test::check_deuteros_research_ship_scan_resume(click_branch);
    eon::test::check_deuteros_research_turn_status_return(click_branch);
    eon::test::check_deuteros_research_turn_maintenance_scan(click_branch);
    eon::test::check_deuteros_research_turn_maintenance_timer(click_branch);
    eon::test::check_deuteros_research_turn_maintenance_resume(click_branch);
    eon::test::check_deuteros_research_turn_maintenance_return(click_branch);
    eon::test::check_deuteros_turn_next_status_scan(click_branch);
    eon::test::check_deuteros_turn_next_status_timer(click_branch);
    eon::test::check_deuteros_turn_next_status_expiry(click_branch);
    eon::test::check_deuteros_turn_next_status_empty_dispatch(click_branch);
    eon::test::check_deuteros_amiga_production_status_progress_layout(click_branch);
    eon::test::check_deuteros_amiga_production_status_progress_graphics(click_branch);
    eon::test::check_deuteros_amiga_production_status_indexed_text_entry(click_branch);
    eon::test::check_deuteros_amiga_production_status_indexed_first_glyph_render(click_branch);
    eon::test::check_deuteros_amiga_production_status_indexed_word_return(click_branch);
    eon::test::check_deuteros_amiga_production_status_progress_layout_graphics(click_branch);
    eon::test::check_deuteros_turn_next_status_resume(click_branch);
    eon::test::check_deuteros_turn_next_status_no_maintenance(click_branch);
    eon::test::check_deuteros_idle_first_training_queue(click_branch);
    eon::test::check_deuteros_amiga_turn_countdown_expiry(click_branch);
    eon::test::check_deuteros_research_team_allocation(click_branch);
    eon::test::check_deuteros_research_unqualified(
        click_branch, *dependency->native_graphics_compatibility, 5);
    eon::test::check_deuteros_research_unqualified(
        click_branch, *dependency->native_graphics_compatibility, 6);
    eon::test::check_deuteros_amiga_research_descriptor_hit(click_branch);
    eon::test::check_deuteros_research_department_return(
        click_branch, action_profile, original_stage, load_plan.title_stage.destination);
    eon::test::check_deuteros_amiga_research_descriptor_action(
        click_branch, *dependency->native_graphics_compatibility);
    eon::test::check_deuteros_amiga_research_descriptor_action(
        click_branch, *dependency->native_graphics_compatibility, 5);
    // Real title code and initial data, with explicitly synthetic clock
    // values and a modeled counter receipt in private test copies.
    eon::test::check_deuteros_amiga_title_clock_prefix(click_branch);
    eon::test::check_deuteros_amiga_title_clock_delivery(click_branch);
    eon::test::check_deuteros_amiga_vbl_sequence_draw(click_branch, *dependency->native_graphics_compatibility);
    eon::test::check_deuteros_amiga_vbl_palette(click_branch, *dependency->native_graphics_compatibility);
    eon::test::check_deuteros_clock_active_sequence_draw(click_branch);
    eon::test::check_deuteros_research_ship_status_scan(click_branch);
    eon::test::check_deuteros_research_ship_status_dispatch(click_branch);
    eon::test::check_deuteros_amiga_time_button_initial_call(click_branch);
    eon::test::check_deuteros_amiga_time_idle_initial(click_branch);
    eon::test::check_deuteros_turn_secondary_status_scan(click_branch);
    eon::test::check_deuteros_turn_post_status(click_branch);
    eon::test::check_deuteros_turn_post_final_status(click_branch, *dependency->native_graphics_compatibility);
    eon::test::check_deuteros_turn_post_queue_scan(click_branch);
    eon::test::check_deuteros_turn_post_queue_return(click_branch);
    eon::test::check_deuteros_turn_post_queue_status(click_branch);
    eon::test::check_deuteros_turn_post_queue_cleanup(click_branch);
    eon::test::check_deuteros_turn_post_queue_record_status(click_branch);
    eon::test::check_deuteros_turn_post_queue_record_dispatch(click_branch);
    eon::test::check_deuteros_turn_post_queue_record_clear(click_branch);
    eon::test::check_deuteros_turn_post_queue_record_command(click_branch);
    eon::test::check_deuteros_turn_post_queue_record_display(click_branch);
    eon::test::check_deuteros_turn_post_queue_resume(click_branch);
    eon::test::check_deuteros_turn_post_queue_complete(click_branch);
    eon::test::check_deuteros_turn_post_queue_flags(click_branch);
    eon::test::check_deuteros_research_turn_color(click_branch);
    eon::test::check_deuteros_research_turn_first_glyph(click_branch);
    eon::test::check_deuteros_research_turn_glyph_continue(click_branch,
        original_disk.bytes(0x15d14, 2), original_disk.bytes(0x162f1, 6));
    eon::test::check_deuteros_research_turn_text_projection(click_branch,
        original_disk.bytes(0x15d14, 2), original_disk.bytes(0x162f1, 6));
    eon::test::check_deuteros_research_turn_status_after_label(click_branch);
    eon::test::check_deuteros_research_turn_status_redraw(click_branch);
    eon::test::check_deuteros_amiga_automatic_research_return(click_branch);
    eon::test::check_deuteros_amiga_automatic_research_shared_return(click_branch);
    eon::test::check_deuteros_amiga_automatic_research_pending_shared_return(click_branch);
    eon::test::check_deuteros_amiga_released_training_call(click_branch);
    eon::test::check_deuteros_amiga_action_no_change_fixture(click_branch);
    eon::test::check_deuteros_amiga_title_clock_status(click_branch);
    const auto boot_bridge = eon::prepare_deuteros_amiga_boot_bitmap_bridge_eon(
        boot_image, *dependency->native_graphics_compatibility, click_branch);
    assert(boot_bridge.accepted && click_branch.apply(boot_bridge.effects).accepted);
    test_deuteros_amiga_boot_view_bridge(boot_image,
        *dependency->native_graphics_compatibility, click_branch);
    const auto view_bridge = eon::prepare_deuteros_amiga_boot_view_bridge_eon(
        boot_image, *dependency->native_graphics_compatibility, click_branch);
    assert(view_bridge.accepted && click_branch.apply(view_bridge.effects).accepted);
    test_deuteros_amiga_boot_second_view(boot_image,
        *dependency->native_graphics_compatibility, click_branch);
    test_deuteros_amiga_scheduler_view_prefix(original_disk);
    test_deuteros_amiga_selected_view_frame(original_disk);
    test_deuteros_amiga_partial_selected_view(original_disk);
    // The title image has a zero base. Transfer the actual Eon graphics
    // service's owned pointer from the host, alongside its checkpoint.
    const auto owned_display_base = find_u32(0x1f168);
    assert(owned_display_base && *owned_display_base
        == dependency->native_graphics_compatibility->display_base);
    assert(click_branch.apply({"test-owned-title-display-base", true, {{1,
        {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f168},
        eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian,
        *owned_display_base}}}).accepted);
    assert(!eon::evaluate_deuteros_amiga_title_selector_digit(click_branch, '0'));
    assert(!eon::evaluate_deuteros_amiga_title_selector_digit(click_branch, '4'));
    assert(eon::evaluate_deuteros_amiga_title_selector_digit(click_branch, '1') == 1);
    assert(eon::evaluate_deuteros_amiga_title_selector_digit(click_branch, '2') == 2);
    assert(eon::evaluate_deuteros_amiga_title_selector_digit(click_branch, '3') == 3);
    {
        auto corrupted_selector = click_branch;
        assert(corrupted_selector.apply({"test-corrupted-title-selector", true, {{1,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x389ba},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            0}}}).accepted);
        assert(!eon::evaluate_deuteros_amiga_title_selector_digit(corrupted_selector, '1'));
    }
    assert(click_branch.apply({"deuteros-test-eon-dispatch-table-base", true, {
        {1, {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f97c},
            eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian,
            0x1c482}}}).accepted);
    {
        const auto prompt = eon::evaluate_deuteros_amiga_title_prompt_dispatch(click_branch);
        assert(prompt && prompt->stream_address == 0x1e4a1
            && prompt->opcode == 0x16 && prompt->stop_before == 0x1fb00);
    }
    assert(click_branch.apply({"deuteros-test-eon-pointer", true, {
        {1, {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8},
            eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::big_endian, 32},
        {2, {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce},
            eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::big_endian, 64}}}).accepted);
    test_deuteros_amiga_research_dispatch(original_stage, action_profile, click_branch);
    eon::test::check_deuteros_amiga_production_source(original_stage);
    eon::DeuterosAmigaTitleHitSelectionEonCompatibilityService branch_hit(1);
    const auto branch_selection = branch_hit.advance(1, 0x223f0, action_profile,
        original_stage, load_plan.title_stage.destination, click_branch);
    assert(branch_selection.accepted && branch_selection.outcome
        && branch_selection.outcome->selector_index == 7
        && branch_selection.outcome->selector_identity == 0x04
        && branch_selection.outcome->dispatch_target == 0x20cfe);
    const auto branch_pre_dispatch = branch_hit.advance_pre_dispatch(1,
        *branch_selection.outcome, action_profile, original_stage,
        load_plan.title_stage.destination, click_branch);
    assert(branch_pre_dispatch.accepted && branch_pre_dispatch.outcome);
    eon::DeuterosAmigaTitleInitializerEonCompatibilityService initializer(
        dependency->native_graphics_compatibility->generation,
        *branch_selection.outcome, *branch_pre_dispatch.outcome,
        action_profile, original_stage, click_branch);
    assert(click_branch.apply(initializer.effects()).accepted);
    auto action_candidate = initializer.checkpoint();

    eon::DeuterosAmigaTrackdiskEonCompatibilityService disk_policy(original_disk);
    assert(disk_policy.open_device({0x20732, -0x1bc, 0x206ac,
        "trackdisk.device", 0x205e4, 0, 0, 0x20736}).accepted);
    const auto media = disk_policy.read_title_load_media(0x205e4);
    assert(media.accepted && media.bytes.size() == 0x5800
        && media.source_disk_sha256 == disk_sha && !media.original_doio_payload_observed);
    eon::NativeRuntimeMemory active_memory = click_branch;
    eon::NativeRuntimeEffectBatch media_load{"deuteros-test-eon-disk1-read", true, {}};
    media_load.effects.reserve(media.bytes.size());
    for (std::size_t index = 0; index < media.bytes.size(); ++index) {
        media_load.effects.push_back({index + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt,
                media.destination_address + index},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            media.bytes[index]});
    }
    assert(active_memory.apply(media_load).accepted);
    const auto selected_source = active_memory.read_linear_range(0x29540, 0x2880);
    assert(selected_source);
    test_deuteros_amiga_selected_hover_text(original_stage, *selected_source);
    test_deuteros_amiga_earth_city_entry(original_stage, *selected_source, action_profile);
    eon::NativeRuntimeEffectBatch selected_copy{"deuteros-test-eon-selected-copy", true, {}};
    selected_copy.effects.reserve(selected_source->size());
    for (std::size_t index = 0; index < selected_source->size(); ++index) {
        selected_copy.effects.push_back({index + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c482U + index},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            (*selected_source)[index]});
    }
    assert(active_memory.apply(selected_copy).accepted);
    // Keep the verified language-copy state before subsequent game workspaces
    // reuse its source and destination ranges.
    const auto news_report_copy_memory = active_memory;
    const auto outer_word = active_memory.read_linear_range(0x1c5da, 2);
    assert(outer_word && eon::to_hex(eon::sha256(*outer_word))
        == "a0e97c769a9280a892bf809b69765cfa76a5d8f1527f450861a0337987df0ceb");
    const auto active_table_word_bytes = active_memory.read_linear_range(0x1c674, 2);
    assert(active_table_word_bytes && (*active_table_word_bytes)[0] == 0x13
        && (*active_table_word_bytes)[1] == 0x85);
    const auto active_target = static_cast<std::uint32_t>(0x1c482
        + static_cast<std::int16_t>(0x1385));
    const auto command_bytes = active_memory.read_linear_range(active_target, 14);
    assert(active_target == 0x1d807 && command_bytes && (*command_bytes)[0] == 0x11
        && eon::to_hex(eon::sha256(*command_bytes))
            == "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869");
    eon::DeuterosAmigaTrackdiskEonCheckpoint load_checkpoint;
    load_checkpoint.generation = dependency->native_graphics_compatibility->generation;
    load_checkpoint.disk_sha256 = std::string(disk_sha);
    load_checkpoint.title_load_media_staged_by_eon = true;
    load_checkpoint.title_load_media_bytes = 0x5800;
    load_checkpoint.title_load_media_sha256 = eon::to_hex(eon::sha256(media.bytes));
    load_checkpoint.title_load_selector_eon_read = true;
    load_checkpoint.title_load_selector_value = 3;
    load_checkpoint.title_load_copy_staged_by_eon = true;
    load_checkpoint.title_load_copy_source_address = 0x29540;
    load_checkpoint.title_load_copy_destination_address = 0x1c482;
    load_checkpoint.title_load_copy_bytes = 0x2880;
    load_checkpoint.title_load_copy_sha256 = eon::to_hex(eon::sha256(*selected_source));
    load_checkpoint.active_dispatch_table_base = 0x1c482;
    load_checkpoint.active_dispatch_table_word = 0x1385;
    load_checkpoint.active_dispatch_table_word_sha256 =
        eon::to_hex(eon::sha256(*active_table_word_bytes));
    load_checkpoint.active_dispatch_table_target = active_target;
    load_checkpoint.eon_command_stream_loaded = true;
    load_checkpoint.eon_command_stream_address = active_target;
    load_checkpoint.eon_command_stream_bytes = 14;
    load_checkpoint.eon_command_stream_sha256 = eon::to_hex(eon::sha256(*command_bytes));
    {
        auto earth_branch = click_branch;
        assert(earth_branch.apply(selected_copy).accepted);
        const auto first_position = (*owned_display_base & 0xffff0000U)
            | ((*owned_display_base + 0xbfU) & 0xffffU);
        eon::NativeRuntimeEffectBatch display{"test-earth-city-owned-display", true, {}};
        for (std::uint32_t column = 0; column < 8; ++column)
            for (std::uint32_t row = 0; row < 8; ++row)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = first_position + column + row * 0x28U + plane * 0x1f40U;
                    const auto value = find_byte(address);
                    assert(value);
                    display.effects.push_back({display.effects.size() + 1U,
                        {eon::NativeRuntimeAddressSpace::linear, std::nullopt, address},
                        eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, *value});
                }
        assert(earth_branch.apply(display).accepted);
        // The source hover sets the foreground mask pointer before the click.
        assert(earth_branch.apply({"test-earth-city-hover-foreground", true, {{1,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c},
            eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian,
            0x1f964}}}).accepted);
        test_deuteros_amiga_earth_city_command(action_candidate, load_checkpoint,
            *dependency->native_graphics_compatibility, active_memory, earth_branch);
    }
    eon::test::check_deuteros_research_none_german_copy(active_memory, click_branch);
    eon::test::check_deuteros_research_zero_control_copy(false, active_memory, click_branch);
    eon::test::check_deuteros_research_zero_control_copy(true, click_branch, active_memory);
    eon::test::check_deuteros_research_after_none_marker_source(false, active_memory, click_branch);
    eon::test::check_deuteros_research_after_none_marker_source(true, click_branch, active_memory);
    eon::test::check_deuteros_research_marker_suffix_source(false, active_memory, click_branch);
    eon::test::check_deuteros_research_marker_suffix_source(true, click_branch, active_memory);
    {
        const auto disk_image = original_disk.bytes(0, eon::AmigaAdf::standard_size);
        eon::test::check_deuteros_research_marker_text_sources(disk_image);
        eon::test::check_deuteros_research_marker_suffix_sources(disk_image);
    }
    const auto active_checksum = active_memory.diagnostics().checksum;
    const auto branch_checksum_before_command = click_branch.diagnostics().checksum;
    auto rejected_load = load_checkpoint;
    rejected_load.title_load_media_sha256[0] ^= 1;
    auto invalid_candidate = initializer.checkpoint();
    auto invalid_branch = click_branch;
    bool invalid_load_rejected = false;
    try {
        eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_first_command_candidate(invalid_candidate, rejected_load,
                active_memory, invalid_branch);
    } catch (const std::runtime_error&) {
        invalid_load_rejected = true;
    }
    assert(invalid_load_rejected && !invalid_candidate.eon_command_candidate
        && invalid_branch.diagnostics().checksum == branch_checksum_before_command);
    eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
        advance_first_command_candidate(action_candidate, load_checkpoint,
            active_memory, click_branch);
    // The German selected workspace supplies the shuttle table and streams
    // before the title read buffer is reused.
    assert(click_branch.read_linear_range(0x1e9da, 4) == active_memory.read_linear_range(0x2ba98, 4));
    assert(active_memory.read_linear_range(0x296d2, 2)
        && active_memory.read_linear_range(0x2a577, 22)
        && active_memory.read_linear_range(0x296e0, 2)
        && active_memory.read_linear_range(0x2a671, 15));
    assert(click_branch.read_linear_range(0x1c614, 2) == active_memory.read_linear_range(0x296d2, 2));
    assert(click_branch.read_linear_range(0x1d4b9, 22) == active_memory.read_linear_range(0x2a577, 22));
    assert(click_branch.read_linear_range(0x1c622, 2) == active_memory.read_linear_range(0x296e0, 2));
    assert(click_branch.read_linear_range(0x1d5b3, 15) == active_memory.read_linear_range(0x2a671, 15));
    assert(action_candidate.eon_command_candidate
        && action_candidate.command_stream_address == 0x1d807
        && action_candidate.command_opcode == 0x11
        && action_candidate.command_opcode_address == 0x1d807
        && action_candidate.command_call_address == 0x1fa3c
        && action_candidate.command_call_target == 0x1f9d2
        && action_candidate.stop_before_address == 0x1fa3c
        && action_candidate.unresolved_call_target == 0x1f9d2
        && !action_candidate.original_command_bytes_observed
        && !action_candidate.title_action_call_executed
        && !action_candidate.gameplay_action_selection
        && click_branch.diagnostics().checksum != branch_checksum_before_command
        && active_memory.diagnostics().checksum == active_checksum);
    {
        auto corrupted_branch = click_branch;
        auto corrupted_candidate = action_candidate;
        const auto helper_byte = corrupted_branch.read_byte(
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f9d2});
        assert(helper_byte);
        assert(corrupted_branch.apply({"test-corrupted-mask-helper", true, {{1,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f9d2},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            static_cast<std::uint8_t>(*helper_byte ^ 1U)}}}).accepted);
        const auto before = corrupted_branch.checksum();
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_first_mask_selection(corrupted_candidate, corrupted_branch));
        assert(corrupted_branch.checksum() == before
            && !corrupted_candidate.eon_first_mask_selection_applied);
    }
    assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
        advance_first_mask_selection(action_candidate, click_branch));
    assert(action_candidate.eon_first_mask_selection_applied
        && action_candidate.first_mask_pointer_cell == 0x1f970
        && action_candidate.first_mask_pointer == 0x1f8ec
        && action_candidate.next_command_address == 0x1d809
        && action_candidate.next_command_opcode == 0x16
        && action_candidate.stop_before_address == 0x1fa1c
        && action_candidate.unresolved_call_target == 0x1fb00);
    const auto mask_pointer = click_branch.read_linear_range(0x1f970, 4);
    assert(mask_pointer && (*mask_pointer == std::vector<std::uint8_t>{0, 1, 0xf8, 0xec}));
    const auto mask_checksum = click_branch.checksum();
    assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
        advance_first_mask_selection(action_candidate, click_branch));
    assert(click_branch.checksum() == mask_checksum
        && active_memory.diagnostics().checksum == active_checksum);
    {
        auto wrong_graphics = *dependency->native_graphics_compatibility;
        ++wrong_graphics.generation;
        auto unchanged = action_candidate;
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_first_position(unchanged, wrong_graphics, click_branch));
        assert(click_branch.checksum() == mask_checksum);
    }
    assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
        advance_first_position(action_candidate, *dependency->native_graphics_compatibility,
            click_branch));
    const auto position_bytes = click_branch.read_linear_range(0x1f974, 4);
    assert((action_candidate.eon_first_position_applied
        && action_candidate.first_position == ((*owned_display_base & 0xffff0000U)
            | ((*owned_display_base + 0xbfU) & 0xffffU))
        && action_candidate.next_command_address == 0x1d80c
        && action_candidate.next_command_opcode == 0x12
        && action_candidate.stop_before_address == 0x1fa52
        && action_candidate.unresolved_call_target == 0x1fe3c
        && position_bytes && *position_bytes == std::vector<std::uint8_t>{
            static_cast<std::uint8_t>(action_candidate.first_position >> 24U),
            static_cast<std::uint8_t>(action_candidate.first_position >> 16U),
            static_cast<std::uint8_t>(action_candidate.first_position >> 8U),
            static_cast<std::uint8_t>(action_candidate.first_position)}));
    {
        eon::NativeRuntimeEffectBatch display{"test-owned-repeat-display", true, {}};
        for (std::uint32_t column = 0; column < 8; ++column)
            for (std::uint32_t row = 0; row < 8; ++row)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = action_candidate.first_position + column
                        + row * 0x28U + plane * 0x1f40U;
                    const auto value = find_byte(address);
                    assert(value);
                    display.effects.push_back({display.effects.size() + 1U,
                        {eon::NativeRuntimeAddressSpace::linear, std::nullopt, address},
                        eon::MemoryTransferElementWidth::byte,
                        eon::NativeRuntimeByteOrder::big_endian, *value});
                }
        assert(click_branch.apply(display).accepted);
        auto incomplete = click_branch;
        auto invalid = action_candidate;
        ++invalid.first_position;
        const auto before = incomplete.checksum();
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_first_repeat(invalid, *dependency->native_graphics_compatibility, incomplete));
        assert(incomplete.checksum() == before);
        assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_first_repeat(action_candidate, *dependency->native_graphics_compatibility,
                click_branch));
        assert(action_candidate.eon_first_repeat_applied
            && action_candidate.first_repeat_pointer_after == action_candidate.first_position + 8U
            && action_candidate.next_command_address == 0x1d80f
            && action_candidate.next_command_opcode == 0x16);
        for (const auto& effect : display.effects) {
            const auto value = click_branch.read_byte(effect.location);
            assert(value && *value == 0);
        }
        auto invalid_second = action_candidate;
        ++invalid_second.first_repeat_pointer_after;
        const auto before_second = click_branch.checksum();
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_second_position(invalid_second, *dependency->native_graphics_compatibility, click_branch));
        assert(click_branch.checksum() == before_second);
        assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_second_position(action_candidate, *dependency->native_graphics_compatibility,
                click_branch));
        assert(action_candidate.eon_second_position_applied
            && action_candidate.second_position == action_candidate.first_position
            && action_candidate.next_command_address == 0x1d812
            && action_candidate.next_command_opcode == 0x10
            && action_candidate.stop_before_address == 0x1fa30
            && action_candidate.unresolved_call_target == 0x1f9b8);
        auto invalid_mask = action_candidate;
        ++invalid_mask.second_position;
        const auto before_mask = click_branch.checksum();
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_second_mask_selection(invalid_mask, click_branch));
        // A changed checkpoint must agree with the live cursor.
        auto invalid_cursor = click_branch;
        assert(invalid_cursor.apply({"test-invalid-second-cursor", true, {{1,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
            eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian,
            0}}}).accepted);
        auto unmodified = action_candidate;
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_second_mask_selection(unmodified, invalid_cursor));
        assert(click_branch.checksum() == before_mask);
        assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_second_mask_selection(action_candidate, click_branch));
        assert(action_candidate.eon_second_mask_selection_applied
            && action_candidate.second_mask_pointer == 0x1f94c
            && action_candidate.next_command_address == 0x1d814
            && action_candidate.next_command_opcode == 0
            && action_candidate.stop_before_address == 0x1fa26);
        const auto second_mask = click_branch.read_linear_range(0x1f96c, 4);
        assert((second_mask && *second_mask == std::vector<std::uint8_t>{0, 1, 0xf9, 0x4c}));
        const auto after_mask = click_branch.checksum();
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_second_mask_selection(action_candidate, click_branch));
        assert(click_branch.checksum() == after_mask);
        auto wrong_return = action_candidate;
        wrong_return.next_command_address++;
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_interpreter_return(wrong_return, click_branch));
        assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_interpreter_return(action_candidate, click_branch));
        assert(action_candidate.eon_interpreter_return_completed
            && action_candidate.restored_dispatch_index == 0xf9
            && action_candidate.next_initializer_index == 0xa0
            && action_candidate.stop_before_address == 0x20e7a
            && action_candidate.unresolved_call_target == 0x1ff08);
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_interpreter_return(action_candidate, click_branch));
        assert(click_branch.checksum() == after_mask);
        auto wrong_dispatch = action_candidate;
        ++wrong_dispatch.next_initializer_index;
        assert(!eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_initializer_dispatch(wrong_dispatch, active_memory, click_branch));
        assert(click_branch.checksum() == after_mask);
        assert(eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_initializer_dispatch(action_candidate, active_memory, click_branch));
        assert(action_candidate.eon_initializer_dispatch_completed
            && action_candidate.initializer_dispatch_target == 0x1ecb6
            && action_candidate.pending_glyph_source == 0x1ecb6
            && action_candidate.pending_glyph_code == 0x54
            && action_candidate.pending_glyph_destination == action_candidate.second_position
            && action_candidate.stop_before_address == 0x1ff50
            && action_candidate.unresolved_call_target == 0x1fbe6);
        assert(click_branch.read_linear_range(0x1e9c2, 2)
            == active_memory.read_linear_range(0x1e9c2, 2));
        assert(click_branch.read_linear_range(0x1ecb6, 16)
            == active_memory.read_linear_range(0x1ecb6, 16));
        assert(active_memory.diagnostics().checksum == active_checksum);
        {
            auto earth_planar = click_branch;
            eon::NativeRuntimeEffectBatch display{"test-earth-city-planar-display", true, {}};
            const auto base = dependency->native_graphics_compatibility->display_base;
            for (std::uint32_t i = 0; i < 0x7d00; ++i) {
                const auto value = find_byte(base + i);
                assert(value);
                display.effects.push_back({display.effects.size() + 1U,
                    {eon::NativeRuntimeAddressSpace::linear, std::nullopt, base + i},
                    eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, *value});
            }
            display.effects.push_back({display.effects.size() + 1U,
                {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x410d8},
                eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian, base});
            assert(earth_planar.apply(display).accepted);
            earth_planar_fixture = std::move(earth_planar);
            earth_candidate_fixture = action_candidate;
        }
        const auto admitted = eon::admit_all_game_text_from_source(
            eon::Game::deuteros, eon::Platform::amiga,
            "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf",
            original_disk.bytes(0, eon::AmigaAdf::standard_size));
        const auto title_text = std::ranges::find(admitted, "deuteros.amiga.title.the-sun",
            &eon::AdmittedGameText::id);
        assert(title_text != admitted.end() && title_text->original_text == "THE SUN");
        for (const auto id : {
            "deuteros.amiga.research.shuttle-chassis",
            "deuteros.amiga.research.shuttle-drive-unit",
            "deuteros.amiga.research.shuttle-chassis-german",
            "deuteros.amiga.research.shuttle-drive-unit-german",
            "deuteros.amiga.research.completed-shuttle-chassis",
            "deuteros.amiga.research.completed-shuttle-drive-unit",
            "deuteros.amiga.research.completed-shuttle-chassis-german",
            "deuteros.amiga.research.completed-shuttle-drive-unit-german"}) {
            assert(std::ranges::find(admitted, id, &eon::AdmittedGameText::id) != admitted.end());
        }
        auto localized_branch = click_branch;
        const auto before_localized = localized_branch.checksum();
        auto forged_title = *title_text;
        ++forged_title.source_offset;
        const eon::Translator english;
        assert(!eon::DeuterosAmigaTitlePlanarCommandEonCompatibilityService::
            advance_localized_initializer_title(action_candidate, forged_title, "en", english,
                *dependency->native_graphics_compatibility, localized_branch).accepted);
        assert(localized_branch.checksum() == before_localized);
        const auto rendered_title = eon::DeuterosAmigaTitlePlanarCommandEonCompatibilityService::
            advance_localized_initializer_title(action_candidate, *title_text, "en", english,
                *dependency->native_graphics_compatibility, localized_branch);
        assert(rendered_title.accepted && rendered_title.displayed_text == "THE SUN"
            && rendered_title.pointer_after == action_candidate.pending_glyph_destination + 7);
        const auto bg=click_branch.read_linear_range(0x1f8ec,8);
        const auto fg=click_branch.read_linear_range(0x1f94c,8);
        assert(bg && fg);
        std::array<eon::RgbColor,16> palette{};
        for (unsigned i=0;i<16;++i) palette[i]={static_cast<std::uint8_t>(i*17),0,0};
        const auto color=eon::deuteros_title_text_color(*bg,*fg,palette);
        assert(color && (*color&0xffU)==0xffU);
    }
    // The $20 planar route belongs to a different stream and is inadmissible here.
    const auto rejected_planar =
        eon::DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance(
            action_candidate, *dependency->native_graphics_compatibility,
            active_memory, click_branch);
    assert(!rejected_planar.accepted && !rejected_planar.error.empty());
    const auto special_hit = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
        0, 0, 0, 128, 186, false});
    assert(special_hit.accepted && !special_hit.title_hit_selection);
    const auto unmapped_button = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
        0, 2, 0, 32, 64, false});
    assert(unmapped_button.accepted && !unmapped_button.title_hit_selection
        && unmapped_button.disposition
            == eon::DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping);
    const auto key_down = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::physical_key_down,
        4, 0, 0, 0, 0, false}); // SDL physical A -> Eon Amiga rawkey $20.
    if (!key_down.accepted) throw std::runtime_error("Deuteros key down: " + key_down.error);
    assert(key_down.disposition
        == eon::DeuterosAmigaInputDeviceEonHostEventDisposition::queued_rawkey
        && key_down.checkpoint.last_event_code == 0x20 && key_down.queued_byte
        && !key_down.title_response_loop_step && !key_down.title_hit_selection);
    const auto queue_generation = key_down.checkpoint.generation;
    const auto after_queue_dependency = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(after_queue_dependency && after_queue_dependency->native_language_prompt
        && !after_queue_dependency->native_language_prompt->language_selected
        && after_queue_dependency->native_input_device_compatibility
        && after_queue_dependency->native_input_device_compatibility->pending_rawkey_count == 0
        && after_queue_dependency->native_language_input
        && after_queue_dependency->native_language_input->consumed_bytes == 1
        && !after_queue_dependency->native_language_input->selected_word
        && after_queue_dependency->native_response_queue_compatibility
        && after_queue_dependency->native_response_queue_compatibility->consumed_count == 0);
    // This rejection must preserve state. Diagnostics retain the checksum and
    // batch count without materializing every initialized memory cell twice.
    const auto rejected_call_before = host.native_runtime_memory_diagnostics();
    const auto rejected_call = host.observe_deuteros_amiga_response_queue_call({
        queue_generation, 2, 0x40663, 0x1f238, 0x40669,
        std::string(eon::DeuterosAmigaResponseQueueEonCompatibilityService::caller_sha256)});
    const auto rejected_call_after = host.native_runtime_memory_diagnostics();
    assert(!rejected_call.accepted && rejected_call_before && rejected_call_after
        && rejected_call_after->checksum == rejected_call_before->checksum
        && rejected_call_after->initialized_byte_count == rejected_call_before->initialized_byte_count
        && rejected_call_after->applied_batch_count == rejected_call_before->applied_batch_count);
    if (english_only) {
        const auto input = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::physical_key_down,
            30, 0, 0, 0, 0, false});
        const auto selected = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!input.accepted || !selected || !selected->native_language_input
            || selected->native_language_input->selected_word != 1
            || !selected->native_trackdisk_compatibility
            || selected->native_trackdisk_compatibility->title_load_selector_value != 1
            || selected->native_trackdisk_compatibility->title_load_copy_staged_by_eon
            || !selected->native_post_language_dispatch
            || !selected->native_post_language_dispatch->eon_completed) {
            throw std::runtime_error("Deuteros live English selector: " + input.error);
        }
        return 0;
    }
    // Digit 1 exits the live prompt, so exercise selection separately.
    constexpr std::array<std::pair<std::uint16_t, std::uint16_t>, 18> physical_rows{{
        {5, 0x35}, {6, 0x33}, {20, 0x10}, {39, 0x0a}, {44, 0x40},
        {53, 0x00}, {45, 0x0b}, {46, 0x0c}, {47, 0x1a}, {48, 0x1b},
        {51, 0x29}, {52, 0x2a}, {42, 0x41}, {43, 0x42},
        {82, 0x4c}, {81, 0x4d}, {80, 0x4f}, {79, 0x4e}}};
    for (const auto& [scancode, rawkey] : physical_rows) {
        const auto row = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::physical_key_down,
            scancode, 0, 0, 0, 0, false});
        assert(row.accepted && row.disposition
            == eon::DeuterosAmigaInputDeviceEonHostEventDisposition::queued_rawkey
            && row.checkpoint.last_event_code == rawkey
            && row.queued_byte.has_value());
    }
    const auto key_up = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::physical_key_up,
        4, 0, 0, 0, 0, false});
    assert(key_up.accepted && key_up.disposition
        == eon::DeuterosAmigaInputDeviceEonHostEventDisposition::callback_returned_without_queue
        && key_up.checkpoint.last_event_code == 0xa0
        && key_up.checkpoint.rawkey_queue_write_count == 19);
    const auto select_german = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::physical_key_down,
        static_cast<std::uint16_t>(french_live ? 31 : 32), 0, 0, 0, 0, false});
    if (!select_german.accepted) throw std::runtime_error(
        "Deuteros language selection: " + select_german.error);
    const auto selected = host.deuteros_amiga_title_dependency_chain_checkpoint();
    // The live compressed title is now rendered. The presentation checks
    // below verify English's native surface and localized overlays.
    assert(selected && selected->native_language_input
        && selected->native_language_input->selected_word == (french_live ? 2 : 3)
        && selected->native_language_input->stop_before_address == 0x389da
        && !selected->native_language_input->original_input_observed
        && selected->native_trackdisk_compatibility
        && selected->native_trackdisk_compatibility->title_load_copy_staged_by_eon
        && selected->native_trackdisk_compatibility->title_load_copy_source_address
            == (french_live ? 0x26cc0U : 0x29540U)
        && selected->native_trackdisk_compatibility->title_load_copy_destination_address == 0x1c482);
    eon::DeuterosAmigaNewsReportCopyEonEvidence news_report_copy;
    if (!french_live) {
        news_report_copy = eon::capture_deuteros_amiga_news_report_copy(
            *selected->native_trackdisk_compatibility, news_report_copy_memory);
        if (!news_report_copy.accepted) throw std::runtime_error(news_report_copy.error);
        auto damaged_copy = news_report_copy_memory;
        const auto byte = damaged_copy.read_linear_range(0x29860, 1);
        assert(byte);
        assert(damaged_copy.apply({"test-news-copy-capture-damaged", true, {{1,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x29860},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            static_cast<std::uint32_t>((*byte)[0] ^ 0xffU)}}}).accepted);
        assert(!eon::capture_deuteros_amiga_news_report_copy(
            *selected->native_trackdisk_compatibility, damaged_copy).accepted);
    }
    assert(selected->native_post_language_dispatch
        && selected->native_post_language_dispatch->eon_completed
        && !selected->native_post_language_dispatch->original_execution_observed
        && selected->native_post_language_dispatch->caller == 0x404f6
        && selected->native_post_language_dispatch->dispatch_target == 0x1c7c3
        && selected->native_post_language_dispatch->stop_before_address == 0x404fe
        && selected->native_post_language_dispatch->glyph_count == 30
        && selected->native_post_language_dispatch->display_position
            == dependency->native_graphics_compatibility->display_base + 0xa0);
    assert(selected->native_title_workspace
        && selected->native_title_workspace->generation
            == selected->native_post_language_dispatch->generation
        && selected->native_title_workspace->eon_reserved
        && !selected->native_title_workspace->original_allocation_observed
        && !selected->native_title_workspace->availability_query_called
        && selected->native_title_workspace->allocation_bytes == 0x2ec00
        && selected->native_title_workspace->stop_before_address == 0x38964);
    assert(selected->native_title_disk_identity
        && selected->native_title_disk_identity->generation
            == selected->native_title_workspace->generation
        && selected->native_title_disk_identity->initial_signature == 0x4452f018
        && selected->native_title_disk_identity->mounted_signature == 0x8b632804
        && selected->native_title_disk_identity->mismatch_detected
        && selected->native_title_disk_identity->eon_unit_zero_remounted
        && selected->native_title_disk_identity->unit_one_preserved
        && !selected->native_title_disk_identity->original_prompt_observed
        && !selected->native_title_disk_identity->original_key_observed
        && selected->native_title_disk_identity->stop_before_address == 0x38818);
    assert(selected->native_title_workspace_load
        && selected->native_title_workspace_load->eon_loaded
        && !selected->native_title_workspace_load->original_doio_observed
        && selected->native_title_workspace_load->generation == selected->native_title_workspace->generation
        && selected->native_title_workspace_load->destination == selected->native_title_workspace->allocation_address
        && selected->native_title_workspace_load->bytes == 0x30200
        && selected->native_title_workspace_load->guard_bytes_written == 0x1600
        && selected->native_title_workspace_load->track_count == 35
        && selected->native_title_workspace_load->stop_before_address == 0x389a4);
    assert(selected->native_post_workspace && selected->native_post_workspace->eon_completed
        && selected->native_post_workspace->eon_sprite_updated
        && !selected->native_post_workspace->original_graphics_return_observed
        && selected->native_post_workspace->generation == selected->native_title_workspace_load->generation
        && selected->native_post_workspace->graphics_call == 0x200f4
        && selected->native_post_workspace->stop_before_address == 0x4050a);
    assert(selected->native_first_descriptor && selected->native_first_descriptor->eon_resolved
        && !selected->native_first_descriptor->original_execution_observed
        && selected->native_first_descriptor->generation == selected->native_post_workspace->generation
        && selected->native_first_descriptor->caller == 0x4050e
        && selected->native_first_descriptor->return_address == 0x40514
        && selected->native_first_descriptor->command == 0x4d
        && selected->native_first_descriptor->source_index == 0xc1
        && selected->native_first_descriptor->source == 0x78aa8
        && selected->native_first_descriptor->destination
            == dependency->native_graphics_compatibility->display_base + 0x1cc6
        && selected->native_first_descriptor->wrap_address
            == dependency->native_graphics_compatibility->display_base + 0x7d00
        && selected->native_first_descriptor->wrap_subtract == 0x7cfe
        && selected->native_first_descriptor->stride == 0x28
        && selected->native_first_descriptor->stop_before_address == 0x41c72);
    assert(selected->native_first_descriptor_decode
        && selected->native_first_descriptor_decode->eon_decoded
        && !selected->native_first_descriptor_decode->original_execution_observed
        && selected->native_first_descriptor_decode->generation == selected->native_first_descriptor->generation
        && selected->native_first_descriptor_decode->source_end == 0x78c71
        && selected->native_first_descriptor_decode->output_bytes == 2176
        && selected->native_first_descriptor_decode->packet_count == 130
        && (selected->native_first_descriptor_decode->packet_families
            == std::array<std::uint32_t, 4>{65, 64, 1, 0})
        && selected->native_first_descriptor_decode->stop_before_address == 0x41e40);
    assert(selected->native_second_descriptor && selected->native_second_descriptor->eon_resolved
        && selected->native_second_descriptor->generation == selected->native_first_descriptor->generation
        && selected->native_second_descriptor->caller == 0x40518
        && selected->native_second_descriptor->return_address == 0x4051e
        && selected->native_second_descriptor->command == 0x4e
        && selected->native_second_descriptor->source_index == 0xc2
        && selected->native_second_descriptor->source == 0x78c72
        && selected->native_second_descriptor->destination
            == dependency->native_graphics_compatibility->display_base + 0x1e
        && selected->native_second_descriptor->wrap_subtract == 0x7cfe
        && selected->native_second_descriptor->stride == 0x28);
    assert(selected->native_second_descriptor_decode && selected->native_second_descriptor_decode->eon_decoded
        && !selected->native_second_descriptor_decode->original_execution_observed
        && selected->native_second_descriptor_decode->source_end == 0x78d5b
        && selected->native_second_descriptor_decode->output_bytes == 640
        && selected->native_second_descriptor_decode->packet_count == 66
        && (selected->native_second_descriptor_decode->packet_families
            == std::array<std::uint32_t, 4>{33, 32, 1, 0}));
    assert(selected->native_post_descriptors && selected->native_post_descriptors->eon_initialized
        && !selected->native_post_descriptors->original_execution_observed
        && selected->native_post_descriptors->generation == selected->native_second_descriptor_decode->generation
        && selected->native_post_descriptors->lookup_word == 0
        && selected->native_post_descriptors->stop_before_address == 0x20e6a);
    assert(selected->native_post_initializer_command && selected->native_post_initializer_command->eon_rendered
        && !selected->native_post_initializer_command->original_execution_observed
        && selected->native_post_initializer_command->generation == selected->native_post_descriptors->generation
        && selected->native_post_initializer_command->stream == (french_live ? 0x1d7bbU : 0x1d807U)
        && selected->native_post_initializer_command->position
            == dependency->native_graphics_compatibility->display_base + 0xbf
        && selected->native_post_initializer_command->next_d0 == 0xa0
        && selected->native_post_initializer_command->stop_before_address == 0x20e7a);
    assert(selected->native_compressed_title_text && selected->native_compressed_title_text->eon_rendered
        && !selected->native_compressed_title_text->original_execution_observed
        && selected->native_compressed_title_text->generation == selected->native_post_initializer_command->generation
        && selected->native_compressed_title_text->source == (french_live ? 0x1ecb5U : 0x1ecb6U)
        && selected->native_compressed_title_text->text_key == "deuteros.amiga.title.the-sun"
        && selected->native_compressed_title_text->original_text == "THE SUN"
        && selected->native_compressed_title_text->cursor_after
            == selected->native_post_initializer_command->position + 7
        && selected->native_compressed_title_text->stop_before_address == 0x20e80);
    assert(selected->native_post_title_text && selected->native_post_title_text->eon_completed
        && !selected->native_post_title_text->original_execution_observed
        && selected->native_post_title_text->generation == selected->native_compressed_title_text->generation
        && selected->native_post_title_text->table_address == 0x13792
        && selected->native_post_title_text->selected_longword == 0x127a3980
        && selected->native_post_title_text->stop_before_address == 0x20be4
        && selected->native_post_title_text->call_target == 0x41a68
        && selected->native_post_title_text->d0_word == 8
        && selected->native_post_title_text->d1_word == 0x10
        && selected->native_post_title_text->d5_word == 0xff
        && selected->native_post_title_text->d6_word == 7
        && selected->native_post_title_text->d7_word == 0x38);
    assert(selected->native_title_planar_helper && selected->native_title_planar_helper->eon_copied
        && !selected->native_title_planar_helper->original_execution_observed
        && selected->native_title_planar_helper->generation == selected->native_post_title_text->generation
        && selected->native_title_planar_helper->source == 0x64aa6
        && selected->native_title_planar_helper->destination
            == dependency->native_graphics_compatibility->display_base + 0x280
        && selected->native_title_planar_helper->copied_bytes == 192
        && selected->native_title_planar_helper->stop_before_address == 0x20bea);
    assert(selected->native_title_planar_loop && selected->native_title_planar_loop->eon_completed
        && !selected->native_title_planar_loop->original_execution_observed
        && selected->native_title_planar_loop->generation == selected->native_title_planar_helper->generation
        && selected->native_title_planar_loop->helper_calls == 7
        && selected->native_title_planar_loop->copied_bytes == 1344
        && selected->native_title_planar_loop->stop_before_address == 0x20bf4
        && selected->native_title_planar_loop->d0_word == 0x0f
        && selected->native_title_planar_loop->d5_word == 0xf8
        && selected->native_title_planar_loop->d6_word == 0xffff
        && selected->native_title_planar_loop->d7_word == 0);
    assert(selected->native_post_planar_selector && selected->native_post_planar_selector->eon_selected
        && !selected->native_post_planar_selector->original_execution_observed
        && selected->native_post_planar_selector->generation == selected->native_title_planar_loop->generation
        && selected->native_post_planar_selector->mask_address == 0x1f964
        && selected->native_post_planar_selector->pointer_address == 0x2151a
        && selected->native_post_planar_selector->word_address == 0x13020
        && selected->native_post_planar_selector->saved_word == 1
        && selected->native_post_planar_selector->descriptor == 0xb0
        && selected->native_post_planar_selector->stop_before_address == 0x20c26);
    assert(selected->native_post_planar_descriptor && selected->native_post_planar_descriptor->eon_decoded
        && !selected->native_post_planar_descriptor->original_execution_observed
        && selected->native_post_planar_descriptor->generation == selected->native_post_planar_selector->generation
        && selected->native_post_planar_descriptor->source == 0x74576
        && selected->native_post_planar_descriptor->source_cursor == 0x746d9
        && selected->native_post_planar_descriptor->destination
            == dependency->native_graphics_compatibility->display_base + 0x1cc0
        && selected->native_post_planar_descriptor->output_bytes == 384
        && (selected->native_post_planar_descriptor->packet_families
            == std::array<std::uint32_t, 4>{22, 9, 0, 13})
        && selected->native_post_planar_descriptor->stop_before_address == 0x20c2c);
    assert(selected->native_post_descriptor_first_copy && selected->native_post_descriptor_first_copy->eon_copied
        && !selected->native_post_descriptor_first_copy->original_execution_observed
        && selected->native_post_descriptor_first_copy->generation == selected->native_post_planar_descriptor->generation
        && selected->native_post_descriptor_first_copy->source == 0x621da
        && selected->native_post_descriptor_first_copy->destination
            == dependency->native_graphics_compatibility->display_base + 0xdc0
        && selected->native_post_descriptor_first_copy->copied_bytes == 192
        && selected->native_post_descriptor_first_copy->saved_word == 1
        && selected->native_post_descriptor_first_copy->stop_before_address == 0x20c54);
    assert(selected->native_post_descriptor_copy_loop && selected->native_post_descriptor_copy_loop->eon_completed
        && !selected->native_post_descriptor_copy_loop->original_execution_observed
        && selected->native_post_descriptor_copy_loop->generation == selected->native_post_descriptor_first_copy->generation
        && selected->native_post_descriptor_copy_loop->helper_calls == 9
        && selected->native_post_descriptor_copy_loop->copied_bytes == 1728
        && selected->native_post_descriptor_copy_loop->saved_word == 1
        && selected->native_post_descriptor_copy_loop->d5_word == 0
        && selected->native_post_descriptor_copy_loop->d6_word == 0xffff
        && selected->native_post_descriptor_copy_loop->stop_before_address == 0x20c58);
    assert(selected->native_post_copy_descriptor && selected->native_post_copy_descriptor->eon_decoded
        && !selected->native_post_copy_descriptor->original_execution_observed
        && selected->native_post_copy_descriptor->generation == selected->native_post_descriptor_copy_loop->generation
        && selected->native_post_copy_descriptor->source == 0x76e24
        && selected->native_post_copy_descriptor->source_cursor == 0x76e2a
        && selected->native_post_copy_descriptor->destination
            == dependency->native_graphics_compatibility->display_base + 0x1540
        && selected->native_post_copy_descriptor->output_bytes == 384
        && selected->native_post_copy_descriptor->descriptor == 0xbd
        && selected->native_post_copy_descriptor->stop_before_address == 0x20c80);
    assert(selected->native_post_copy_return && selected->native_post_copy_return->eon_returned
        && !selected->native_post_copy_return->original_execution_observed
        && selected->native_post_copy_return->generation == selected->native_post_copy_descriptor->generation
        && selected->native_post_copy_return->pointer_address == 0x19d1e
        && selected->native_post_copy_return->pointer_value == 0
        && selected->native_post_copy_return->return_address == 0x40530);
    assert(selected->native_repeated_title_pass && selected->native_repeated_title_pass->eon_completed
        && !selected->native_repeated_title_pass->original_execution_observed
        && selected->native_repeated_title_pass->generation == selected->native_post_copy_return->generation
        && selected->native_repeated_title_pass->helper_calls == 8
        && selected->native_repeated_title_pass->copied_bytes == 1536
        && selected->native_repeated_title_pass->stop_before_address == 0x40536
        && selected->native_repeated_title_pass->d5_word == 0xf8
        && selected->native_repeated_title_pass->d6_word == 0xffff
        && selected->native_repeated_title_pass->d7_word == 0);
    assert(selected->native_repeated_initializer && selected->native_repeated_initializer->eon_initialized
        && !selected->native_repeated_initializer->original_execution_observed
        && selected->native_repeated_initializer->generation == selected->native_repeated_title_pass->generation
        && selected->native_repeated_initializer->return_address == 0x20d04
        && selected->native_repeated_initializer->stop_before_address == 0x20e6a);
    assert(selected->native_nested_initializer_pass && selected->native_nested_initializer_pass->eon_completed
        && !selected->native_nested_initializer_pass->original_execution_observed
        && selected->native_nested_initializer_pass->generation == selected->native_repeated_initializer->generation
        && selected->native_nested_initializer_pass->helper_calls == 18
        && selected->native_nested_initializer_pass->descriptor_bytes == 768
        && selected->native_nested_initializer_pass->return_address == 0x20d04
        && selected->native_nested_initializer_pass->stop_before_address == 0x20d08
        && selected->native_nested_initializer_pass->d0_word == 0);
    assert(selected->native_nested_palette && selected->native_nested_palette->eon_load_rgb4
        && !selected->native_nested_palette->original_execution_observed
        && selected->native_nested_palette->generation == selected->native_nested_initializer_pass->generation
        && selected->native_nested_palette->palette_source == 0x1ed24
        && selected->native_nested_palette->viewport == 0x12e12
        && selected->native_nested_palette->library_token == dependency->native_graphics_compatibility->library_token
        && selected->native_nested_palette->return_address == 0x20d0e
        && selected->native_nested_palette->stop_before_address == 0x20d12
        && selected->native_nested_palette->next_d0_word == 0x1e);
    assert(selected->native_nested_title_descriptor && selected->native_nested_title_descriptor->eon_decoded
        && !selected->native_nested_title_descriptor->original_execution_observed
        && selected->native_nested_title_descriptor->generation == selected->native_nested_palette->generation
        && selected->native_nested_title_descriptor->command == 0x1e
        && selected->native_nested_title_descriptor->record == 0x4143e
        && selected->native_nested_title_descriptor->source_index == 0x18
        && selected->native_nested_title_descriptor->source == 0x572f0
        && selected->native_nested_title_descriptor->destination
            == dependency->native_graphics_compatibility->display_base + 0x286
        && selected->native_nested_title_descriptor->return_address == 0x20d18
        && selected->native_nested_title_descriptor->stream.eon_decoded
        && selected->native_nested_title_descriptor->stream.output_bytes == 22848
        && selected->native_nested_title_descriptor->stream.packet_families
            == (std::array<std::uint32_t, 4>{769, 724, 3, 26}));
    assert(selected->native_nested_title_return && selected->native_nested_title_return->eon_completed
        && !selected->native_nested_title_return->original_execution_observed
        && selected->native_nested_title_return->generation == selected->native_nested_title_descriptor->generation
        && selected->native_nested_title_return->callback == 0x20d62
        && selected->native_nested_title_return->stop_before_address == 0x20d2c
        && selected->native_nested_title_return->call_target == 0x3f7a8);
    assert(selected->native_nested_title_records && selected->native_nested_title_records->eon_completed
        && !selected->native_nested_title_records->original_execution_observed
        && selected->native_nested_title_records->generation == selected->native_nested_title_return->generation
        && selected->native_nested_title_records->update_mask == 0x0f
        && selected->native_nested_title_records->copied_bytes == 56
        && selected->native_nested_title_records->return_address == 0x20d32);
    assert(selected->native_nested_title_update && selected->native_nested_title_update->eon_completed
        && !selected->native_nested_title_update->original_execution_observed
        && selected->native_nested_title_update->generation == selected->native_nested_title_records->generation
        && selected->native_nested_title_update->first_command == 0x36
        && selected->native_nested_title_update->second_command == 0x37
        && selected->native_nested_title_update->stop_before_address == 0x20d4e);
    assert(selected->native_nested_title_state && selected->native_nested_title_state->eon_completed
        && !selected->native_nested_title_state->original_execution_observed
        && selected->native_nested_title_state->generation == selected->native_nested_title_update->generation
        && selected->native_nested_title_state->callback == 0x20d62
        && selected->native_nested_title_state->stop_before_address == 0x20d62
        && selected->native_nested_title_state->local_word == 7);
    assert(selected->native_nested_title_callback && selected->native_nested_title_callback->eon_completed
        && !selected->native_nested_title_callback->original_execution_observed
        && selected->native_nested_title_callback->generation == selected->native_nested_title_state->generation
        && selected->native_nested_title_callback->first_pointer == 0x19d6a
        && selected->native_nested_title_callback->second_pointer == 0x19d84
        && selected->native_nested_title_callback->stop_before_address == 0x20df4);
    assert(selected->native_callback_selector && selected->native_callback_selector->eon_selected
        && !selected->native_callback_selector->original_execution_observed
        && selected->native_callback_selector->generation == selected->native_nested_title_callback->generation
        && selected->native_callback_selector->branch_address == 0x20dfe
        && selected->native_callback_selector->return_address == 0x20e02
        && selected->native_callback_selector->selector.descriptor == 0xb0
        && selected->native_callback_selector->selector.stop_before_address == 0x20c26);
    assert(selected->native_callback_copy_pass && selected->native_callback_copy_pass->eon_completed
        && !selected->native_callback_copy_pass->original_execution_observed
        && selected->native_callback_copy_pass->generation == selected->native_callback_selector->generation
        && selected->native_callback_copy_pass->descriptor.descriptor == 0xbd
        && selected->native_callback_copy_pass->returned.eon_returned
        && selected->native_callback_copy_pass->returned.pointer_value == 0x19dc6
        && selected->native_callback_copy_pass->returned.tested_address == 0x19eb4
        && selected->native_callback_copy_pass->returned.tested_byte < 8
        && selected->native_callback_copy_pass->returned.return_address == 0x20e02);
    assert(selected->native_callback_cursor && selected->native_callback_cursor->eon_positioned
        && !selected->native_callback_cursor->original_execution_observed
        && selected->native_callback_cursor->generation == selected->native_callback_copy_pass->generation
        && selected->native_callback_cursor->position_word == 0x0d2f
        && selected->native_callback_cursor->display_offset == 0x1d6d
        && selected->native_callback_cursor->cursor
            == dependency->native_graphics_compatibility->display_base + 0x1d6d);
    assert(selected->native_callback_numeric && selected->native_callback_numeric->eon_prepared
        && !selected->native_callback_numeric->original_execution_observed
        && selected->native_callback_numeric->generation == selected->native_callback_cursor->generation
        && selected->native_callback_numeric->value == 310000000
        && selected->native_callback_numeric->first_saved_long == 3100
        && selected->native_callback_numeric->second_saved_long == 0
        && selected->native_callback_numeric->d0 == 0 && selected->native_callback_numeric->d1 == 0
        && selected->native_callback_numeric->stop_before_address == 0x22c24);
    assert(selected->native_callback_numeric_render && selected->native_callback_numeric_render->eon_rendered
        && !selected->native_callback_numeric_render->original_execution_observed
        && selected->native_callback_numeric_render->generation == selected->native_callback_numeric->generation
        && selected->native_callback_numeric_render->glyphs == (std::array<std::uint8_t, 3>{'0', '0', '0'})
        && selected->native_callback_numeric_render->cursor_after == selected->native_callback_cursor->cursor + 3U
        && selected->native_callback_numeric_render->return_address == 0x22c2a);
    assert(selected->native_callback_separator && selected->native_callback_separator->eon_rendered
        && !selected->native_callback_separator->original_execution_observed
        && selected->native_callback_separator->generation == selected->native_callback_numeric_render->generation
        && selected->native_callback_separator->source_address == 0x22c30
        && selected->native_callback_separator->source_file_offset == 0x7dc30
        && selected->native_callback_separator->original_glyph == '.'
        && selected->native_callback_separator->text_key == "deuteros.amiga.title.numeric-separator"
        && selected->native_callback_separator->cursor_before == selected->native_callback_numeric_render->cursor_after
        && selected->native_callback_separator->return_address == 0x22c32);
    assert(selected->native_callback_second_field && selected->native_callback_second_field->eon_prepared
        && !selected->native_callback_second_field->original_execution_observed
        && selected->native_callback_second_field->generation == selected->native_callback_separator->generation
        && selected->native_callback_second_field->position_word == 0x112f
        && selected->native_callback_second_field->display_offset == 0x1d71
        && selected->native_callback_second_field->cursor
            == dependency->native_graphics_compatibility->display_base + 0x1d71
        && selected->native_callback_second_field->value == 0
        && selected->native_callback_second_field->stop_before_address == 0x22c46);
    assert(selected->native_callback_second_render && selected->native_callback_second_render->eon_rendered
        && !selected->native_callback_second_render->original_execution_observed
        && selected->native_callback_second_render->generation == selected->native_callback_second_field->generation
        && selected->native_callback_second_render->glyphs == (std::array<std::uint8_t, 2>{'0', '0'})
        && selected->native_callback_second_render->cursor_after == selected->native_callback_second_field->cursor + 2U
        && selected->native_callback_second_render->return_address == 0x22c4c);
    assert(selected->native_callback_third_field && selected->native_callback_third_field->eon_rendered
        && !selected->native_callback_third_field->original_execution_observed
        && selected->native_callback_third_field->generation == selected->native_callback_second_render->generation
        && selected->native_callback_third_field->position_word == 0x082f
        && selected->native_callback_third_field->display_offset == 0x1d68
        && selected->native_callback_third_field->glyphs == (std::array<std::uint8_t, 4>{'3', '1', '0', '0'})
        && selected->native_callback_third_field->return_address == 0x22c5c);
    assert(selected->native_callback_outer_return && selected->native_callback_outer_return->eon_returned
        && !selected->native_callback_outer_return->original_execution_observed
        && selected->native_callback_outer_return->generation == selected->native_callback_third_field->generation
        && selected->native_callback_outer_return->return_address == 0x4053e);
    assert(selected->native_callback_outer_shift && selected->native_callback_outer_shift->eon_applied
        && !selected->native_callback_outer_shift->original_execution_observed
        && selected->native_callback_outer_shift->generation == selected->native_callback_outer_return->generation
        && selected->native_callback_outer_shift->stop_before_address == 0x4054c);
    assert(selected->native_callback_guard && selected->native_callback_guard->eon_applied
        && !selected->native_callback_guard->original_execution_observed
        && selected->native_callback_guard->generation == selected->native_callback_outer_shift->generation
        && selected->native_callback_guard->returned == (selected->native_callback_guard->initial_guard != 0)
        && selected->native_callback_guard->stop_before_address
            == (selected->native_callback_guard->returned ? 0x40552U : 0x37192U));
    assert(selected->native_callback_palette_waiting_for_pulse
        && !selected->native_callback_palette_generate);
    {
        eon::NativeRuntimeMemory guard_memory;
        eon::NativeRuntimeEffectBatch code{"test-original-guard-code", true, {}};
        for (const auto& [address, size] :
            std::array<std::pair<std::uint32_t, std::uint32_t>, 2>{{{0x4054c, 6}, {0x37180, 0x18}}})
            for (std::uint32_t i = 0; i < size; ++i)
                code.effects.push_back({code.effects.size() + 1U,
                    {eon::NativeRuntimeAddressSpace::linear, std::nullopt, address + i},
                    eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
                    original_stage[address + i - load_plan.title_stage.destination]});
        assert(guard_memory.apply(code).accepted);
        const auto write_guard = [](eon::NativeRuntimeMemory& memory, std::uint8_t value) {
            return memory.apply({"test-guard-" + std::to_string(value), true, {{1,
                {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x3717e},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, value}}});
        };
        assert(!eon::advance_deuteros_amiga_callback_guard(
            *selected->native_callback_outer_shift, guard_memory).accepted);
        assert(write_guard(guard_memory, 0).accepted);
        auto zero_memory = guard_memory;
        const auto zero = eon::advance_deuteros_amiga_callback_guard(
            *selected->native_callback_outer_shift, zero_memory);
        assert(zero.accepted && !zero.checkpoint.returned && zero.checkpoint.stop_before_address == 0x37192
            && zero_memory.read_linear_range(0x3717e, 1) == std::optional<std::vector<std::uint8_t>>({{1}}));
        assert(!eon::advance_deuteros_amiga_callback_guard_value(
            zero.checkpoint, *selected->native_callback_outer_shift, zero_memory).accepted);
        const auto seed = selected->native_callback_outer_shift->destination_word;
        const auto table = 0x20aa6U + (seed & 0x3ffeU);
        eon::NativeRuntimeEffectBatch value_source{"test-original-guard-value-source", true, {}};
        for (const auto& [address, size] :
            std::array<std::pair<std::uint32_t, std::uint32_t>, 4>{{
                {0x37198, 0x0c}, {0x1f42c, 0x26}, {0x20284, 4}, {table, 2}}})
            for (std::uint32_t i = 0; i < size; ++i)
                value_source.effects.push_back({value_source.effects.size() + 1U,
                    {eon::NativeRuntimeAddressSpace::linear, std::nullopt, address + i},
                    eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
                    original_stage[address + i - load_plan.title_stage.destination]});
        value_source.effects.push_back({value_source.effects.size() + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f42a},
            eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::big_endian, seed});
        assert(zero_memory.apply(value_source).accepted);
        const auto guard_value = eon::advance_deuteros_amiga_callback_guard_value(
            zero.checkpoint, *selected->native_callback_outer_shift, zero_memory);
        assert(guard_value.accepted && guard_value.checkpoint.eon_applied
            && guard_value.checkpoint.table_address == table
            && guard_value.checkpoint.stop_before_address == 0x371a4);
        assert(zero_memory.read_linear_range(0x1f42a, 2)
            == std::optional<std::vector<std::uint8_t>>({{
                static_cast<std::uint8_t>(guard_value.checkpoint.seed_after >> 8U),
                static_cast<std::uint8_t>(guard_value.checkpoint.seed_after)}}));
        const auto value_revision = zero_memory.revision();
        assert(!eon::advance_deuteros_amiga_callback_guard_value(
            zero.checkpoint, *selected->native_callback_outer_shift, zero_memory).accepted
            && zero_memory.revision() == value_revision);
        assert(!eon::advance_deuteros_amiga_callback_palette_prefix(
            guard_value.checkpoint, zero_memory).accepted);
        eon::NativeRuntimeEffectBatch palette_source{"test-original-palette-source", true, {}};
        for (const auto& [address, size] :
            std::array<std::pair<std::uint32_t, std::uint32_t>, 2>{{
                {0x371a4, 0x1c}, {0x1bf38, 42 * 2}}})
            for (std::uint32_t i = 0; i < size; ++i)
                palette_source.effects.push_back({palette_source.effects.size() + 1U,
                    {eon::NativeRuntimeAddressSpace::linear, std::nullopt, address + i},
                    eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
                    original_stage[address + i - load_plan.title_stage.destination]});
        assert(zero_memory.apply(palette_source).accepted);
        const auto palette_prefix = eon::advance_deuteros_amiga_callback_palette_prefix(
            guard_value.checkpoint, zero_memory);
        assert(palette_prefix.accepted && palette_prefix.checkpoint.count == 42
            && palette_prefix.checkpoint.stop_before_address == 0x371c0);
        for (std::uint32_t i = 0; i < 42; ++i) {
            const auto word = zero_memory.read_linear_range(0x1bf38 + i * 2U, 2);
            const auto component = zero_memory.read_linear_range(0x1c078 + i, 1);
            assert(word && component && (*component)[0] == (((*word)[0] << 3U | (*word)[1] >> 5U) & 0x0fU));
        }
        const auto palette_revision = zero_memory.revision();
        assert(!eon::advance_deuteros_amiga_callback_palette_prefix(
            guard_value.checkpoint, zero_memory).accepted && zero_memory.revision() == palette_revision);
        assert(write_guard(guard_memory, 5).accepted);
        const auto revision = guard_memory.revision();
        const auto nonzero = eon::advance_deuteros_amiga_callback_guard(
            *selected->native_callback_outer_shift, guard_memory);
        assert(nonzero.accepted && nonzero.checkpoint.returned
            && nonzero.checkpoint.stop_before_address == 0x40552 && guard_memory.revision() == revision);
        auto invalid = *selected->native_callback_outer_shift;
        invalid.eon_applied = false;
        assert(!eon::advance_deuteros_amiga_callback_guard(invalid, guard_memory).accepted
            && guard_memory.revision() == revision);
    }
    const auto workspace_base = selected->native_title_workspace->allocation_address;
    const auto graphics_base = dependency->native_graphics_compatibility->allocation_base;
    const auto graphics_size = dependency->native_graphics_compatibility->allocation_byte_count;
    assert(workspace_base >= 0x800000 && workspace_base + 0x30200 <= 0x1000000
        && (workspace_base >= graphics_base + graphics_size || workspace_base + 0x30200 <= graphics_base));
    const auto post_dispatch_memory = host.native_runtime_memory_checkpoint();
    assert(post_dispatch_memory);
    const auto read_owned = [&](std::uint32_t address, unsigned width) {
        std::uint32_t value = 0;
        for (unsigned byte = 0; byte < width; ++byte) {
            const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear,
                std::nullopt, address + byte};
            const auto cell = std::lower_bound(post_dispatch_memory->initialized_bytes.begin(),
                post_dispatch_memory->initialized_bytes.end(), location,
                [](const auto& item, const auto& target) { return item.location < target; });
            assert(cell != post_dispatch_memory->initialized_bytes.end() && cell->location == location);
            value = (value << 8U) | cell->value;
        }
        return value;
    };
    assert(read_owned(0x202b8, 1) == 0);
    assert(read_owned(0x222aa, 4) == 0x20d62 && read_owned(0x1be86, 1) == 1);
    assert(read_owned(0x202bc, 2) == 7 && read_owned(0x22d34, 2) == 0
        && read_owned(0x222b2, 4) == 0);
    assert(read_owned(0x20a0e, 1) == 0 && read_owned(0x417a2, 2) == 0xb0
        && read_owned(0x1f96c, 4) == 0x1f964);
    assert(read_owned(0x1f970, 4) == 0x1f8ec && read_owned(0x1faec, 2) == 0x082f
        && read_owned(0x1f974, 4) == selected->native_callback_third_field->cursor_after
        && read_owned(0x1fe54, 1) == 0);
    assert(selected->native_callback_outer_shift->source_value == read_owned(0x12fe4, 4)
        && selected->native_callback_outer_shift->shifted_value == (read_owned(0x12fe4, 4) >> 3U)
        && selected->native_callback_outer_shift->destination_word
            == (selected->native_callback_outer_shift->shifted_value & 0xffffU));
    if (selected->native_callback_guard->returned)
        assert(read_owned(0x1f42a, 2) == selected->native_callback_outer_shift->destination_word);
    assert(read_owned(0x3717e, 1) == (selected->native_callback_guard->returned
        ? selected->native_callback_guard->initial_guard : 1U));
    if (!selected->native_callback_guard->returned) {
        assert(selected->native_callback_guard_value && selected->native_callback_guard_value->eon_applied
            && selected->native_callback_guard_value->generation == selected->native_callback_guard->generation
            && selected->native_callback_guard_value->counter_value == read_owned(0x20284, 4)
            && selected->native_callback_guard_value->table_address
                == 0x20aa6U + (selected->native_callback_outer_shift->destination_word & 0x3ffeU)
            && selected->native_callback_guard_value->seed_after == read_owned(0x1f42a, 2)
            && (selected->native_callback_guard_value->result_d0 & 0xffffU) == read_owned(0x1380e, 2));
        assert(selected->native_callback_palette_prefix && selected->native_callback_palette_prefix->eon_applied
            && selected->native_callback_palette_prefix->generation == selected->native_callback_guard_value->generation
            && selected->native_callback_palette_prefix->stop_before_address == 0x371c0);
        for (std::uint32_t i = 0; i < 42; ++i)
            assert(read_owned(0x1c078 + i, 1) == ((read_owned(0x1bf38 + i * 2U, 2) >> 5U) & 0x0fU));
    } else {
        assert(!selected->native_callback_guard_value && !selected->native_callback_palette_prefix);
    }
    constexpr std::array<std::uint8_t, 6> numeric_glyphs{{'0', '0', '0', '.', '0', '0'}};
    constexpr std::array<std::uint8_t, 4> third_glyphs{{'3', '1', '0', '0'}};
    for (std::uint32_t column = 0; column < third_glyphs.size(); ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto glyph = read_owned(0x1f46eU + (third_glyphs[column] - 0x20U) * 8U + row, 1);
                const auto bg = read_owned(0x1f8ecU + plane * 2U + 1U, 1);
                const auto fg = read_owned(0x1f964U + plane * 2U + 1U, 1);
                assert(read_owned(selected->native_callback_third_field->cursor + column + row * 0x28U
                    + plane * 0x1f40U, 1) == (((~glyph & 0xffU) & bg) | (glyph & fg)));
            }
    for (std::uint32_t column = 0; column < numeric_glyphs.size(); ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto glyph = read_owned(0x1f46eU + (numeric_glyphs[column] - 0x20U) * 8U + row, 1);
                const auto bg = read_owned(0x1f8ecU + plane * 2U + 1U, 1);
                const auto fg = read_owned(0x1f964U + plane * 2U + 1U, 1);
                const auto pixel = ((~glyph & 0xffU) & bg) | (glyph & fg);
                assert(read_owned(selected->native_callback_cursor->cursor + column + row * 0x28U
                    + plane * 0x1f40U, 1) == pixel);
            }
    assert(read_owned(0x19d12, 4) == 0x19d6a && read_owned(0x19d16, 4) == 0x19d84
        && read_owned(0x19d44, 4) == 0x19d84 && read_owned(0x19d1a, 1) == 0
        && read_owned(0x19d1c, 1) == 0xc8 && read_owned(0x19d1e, 4) == 0x19dc6
        && read_owned(0x19d24, 4) == 0x19dfc && read_owned(0x19d3c, 4) == 0x19e04
        && read_owned(0x19d34, 4) == 0x19e04 && read_owned(0x19d22, 1) == 1
        && read_owned(0x19d2c, 4) == 0x19e0a && read_owned(0x19d48, 1) == 0
        && read_owned(0x20a10, 1) == 0 && read_owned(0x20a12, 2) == 0
        && read_owned(0x137f6, 1) == 1 && read_owned(0x222ae, 4) == 0x2151a);
    {
        assert(earth_planar_fixture && earth_candidate_fixture);
        auto earth_planar = *earth_planar_fixture;
        // The earlier fixture stages media and display data only. Transfer
        // the graphics capability and callback pointer from the host-owned
        // post-dispatch snapshot, as the live runtime already owns both.
        assert(read_owned(0x12fec, 4) == dependency->native_graphics_compatibility->library_token);
        assert(earth_planar.apply({"test-earth-city-live-callback-pointer", true, {{1,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d1e},
            eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian,
            read_owned(0x19d1e, 4)}, {2,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x12fec},
            eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian,
            read_owned(0x12fec, 4)}}}).accepted);
        if (!french_live) test_deuteros_amiga_earth_city_planar(*earth_candidate_fixture,
            *dependency->native_graphics_compatibility, earth_planar,
            original_stage, action_profile,
            eon::parse_deuteros_amiga_title_callback_registration_profile(original_disk, load_plan),
            news_report_copy,
            load_plan.title_stage.destination, branch_hit, original_disk);
    }
    assert(read_owned(0x3f77e, 2) == 3 && read_owned(0x3f752, 1) == 0
        && read_owned(0x3f7be, 2) == 0x0f);
    constexpr std::array<std::uint32_t, 4> title_records{{0x3faee, 0x3fafc, 0x3f7fa, 0x3f7fa}};
    for (std::uint32_t slot = 0; slot < title_records.size(); ++slot)
        for (std::uint32_t byte = 0; byte < 14; ++byte)
            assert(read_owned(0x3f7c2U + slot * 14U + byte, 1) == read_owned(title_records[slot] + byte, 1));
    for (std::size_t color = 0; color < selected->native_nested_palette->rgb4.size(); ++color)
        assert(read_owned(0x1ed24U + static_cast<std::uint32_t>(color) * 2U, 2)
            == selected->native_nested_palette->rgb4[color]);
    std::vector<std::uint8_t> nested_pixels;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 168; ++row)
            for (std::uint32_t column = 0; column < 34; ++column)
                nested_pixels.push_back(static_cast<std::uint8_t>(read_owned(
                    selected->native_nested_title_descriptor->destination
                    + plane * 0x1f40U + row * 0x28U + column, 1)));
    assert(eon::to_hex(eon::sha256(nested_pixels))
        == "894e731f77487071a5b3356be112b827aff3d95c7814ba7568c6e948933bf7d5");
    std::vector<std::uint8_t> nested_source;
    for (std::uint32_t byte = 0; byte < 17301; ++byte)
        nested_source.push_back(static_cast<std::uint8_t>(read_owned(0x572f0U + byte, 1)));
    assert(eon::to_hex(eon::sha256(nested_source))
        == "2f268a19381b35c3f7e9b62659ff9c82a193921c8a74063fff9eff220aefa8a5");
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 6; ++column)
                assert(read_owned(selected->native_post_copy_descriptor->destination
                    + plane * 0x1f40U + row * 0x28U + column, 1) == 0);
    assert(read_owned(0x416b4, 2) == 0xbd && read_owned(0x410c8, 2) == 12
        && read_owned(0x410ca, 2) == 0x8010 && read_owned(0x410cc, 2) == 3
        && read_owned(0x410ce, 2) == 16 && read_owned(0x19d1e, 4) == 0x19dc6);
    constexpr std::array<std::uint32_t, 9> copy_words{{
        0x358, 0x68, 0x368, 0x78, 0x378, 0x98, 0x398, 0xa8, 0x3a8}};
    for (const auto d1 : copy_words)
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane)
                    assert(read_owned(dependency->native_graphics_compatibility->display_base
                        + (d1 >> 8U) + (d1 & 0xffU) * 0x28U + row * 0x28U + column + plane * 0x1f40U, 1)
                        == read_owned(0x62e3aU + row * 0x40U + column * 4U + plane, 1));
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                assert(read_owned(selected->native_post_descriptor_first_copy->destination
                    + row * 0x28U + column + plane * 0x1f40U, 1)
                    == read_owned(0x621daU + row * 0x40U + column * 4U + plane, 1));
    std::vector<std::uint8_t> low_descriptor_bytes;
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto word = read_owned(selected->native_post_planar_descriptor->destination
                    + row * 0x28U + column * 2U + plane * 0x1f40U, 2);
                low_descriptor_bytes.push_back(static_cast<std::uint8_t>(word >> 8U));
                low_descriptor_bytes.push_back(static_cast<std::uint8_t>(word));
            }
    assert(eon::to_hex(eon::sha256(low_descriptor_bytes))
        == "6bd7ce7df9a32e9d711ae89571937d261a446b30eb97c8b25f0c49fa5bd24c17");
    constexpr std::array<std::uint32_t, 7> loop_sources{{
        0x68252, 0x6825e, 0x6826a, 0x666a6, 0x66da6, 0x674a6, 0x6829a}};
    constexpr std::array<std::uint32_t, 7> loop_offsets{{
        0x283, 0x500, 0x503, 0x780, 0x783, 0xa00, 0xa03}};
    for (std::size_t iteration = 0; iteration < loop_sources.size(); ++iteration)
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane)
                    assert(read_owned(dependency->native_graphics_compatibility->display_base
                        + loop_offsets[iteration] + row * 0x28U + column + plane * 0x1f40U, 1)
                        == read_owned(loop_sources[iteration] + row * 0x70U + column * 4U + plane, 1));
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                assert(read_owned(selected->native_title_planar_helper->destination
                        + row * 0x28U + column + plane * 0x1f40U, 1)
                    == read_owned(0x64aa6U + row * 0x70U + column * 4U + plane, 1));
    assert(read_owned(0x1378e, 4) == read_owned(0x13792, 4)
        && read_owned(0x1378e, 4) == 0x127a3980
        && read_owned(0x137f6, 1) == 1
        && read_owned(0x13008, 2) == 0x71
        && read_owned(0x202bc, 2) == 7
        && read_owned(0x222ae, 4) == 0x2151a
        && read_owned(0x13006, 2) == 0
        && read_owned(0x13052, 4) == 0x13050
        && read_owned(0x1301a, 4) == 0x13008
        && read_owned(0x13036, 4) == 0x13024
        && read_owned(0x13126, 2) == 0
        && read_owned(0x1304c, 4) == 0x1303a
        && read_owned(0x1f970, 4) == 0x1f8ec
        && read_owned(0x1f96c, 4) == 0x1f964
        && read_owned(0x417a2, 2) == 0xb0
        && read_owned(0x410c8, 2) == 12 && read_owned(0x410ca, 2) == 0x8010
        && read_owned(0x1f974, 4) == selected->native_callback_third_field->cursor_after);
    std::size_t clear_bytes = 0;
    std::uint32_t workspace_pointer = 0;
    unsigned workspace_pointer_bytes = 0;
    std::vector<std::uint8_t> mounted_track;
    mounted_track.reserve(0x1600);
    std::vector<std::uint8_t> workspace_bytes;
    workspace_bytes.reserve(0x30200);
    std::uint32_t second_pointer = 0;
    unsigned second_pointer_bytes = 0;
    std::vector<std::uint8_t> post_workspace_flags;
    std::vector<std::uint8_t> display_bytes;
    display_bytes.reserve(0x7d00);
    for (const auto& cell : post_dispatch_memory->initialized_bytes) {
        if (cell.location.address_space != eon::NativeRuntimeAddressSpace::linear
            || cell.location.segment) continue;
        if (cell.location.offset >= 0x12fdc && cell.location.offset < 0x12fe0) {
            workspace_pointer = (workspace_pointer << 8U) | cell.value;
            ++workspace_pointer_bytes;
        }
        if (cell.location.offset >= 0x256c0 && cell.location.offset < 0x26cc0)
            mounted_track.push_back(cell.value);
        if (cell.location.offset >= 0x12fe0 && cell.location.offset < 0x12fe4) {
            second_pointer = (second_pointer << 8U) | cell.value;
            ++second_pointer_bytes;
        }
        if (cell.location.offset >= 0x1ffd8 && cell.location.offset < 0x1ffda)
            post_workspace_flags.push_back(cell.value);
        if (cell.location.offset >= workspace_base && cell.location.offset < workspace_base + 0x30200)
            workspace_bytes.push_back(cell.value);
        const auto display_base = dependency->native_graphics_compatibility->display_base;
        if (cell.location.offset >= display_base && cell.location.offset < display_base + 0x7d00)
            display_bytes.push_back(cell.value);
        const auto start = selected->native_post_language_dispatch->display_position;
        if (cell.location.offset < start) continue;
        const auto delta = cell.location.offset - start;
        const auto plane_offset = delta % 0x1f40U;
        if (delta / 0x1f40U < 4U && plane_offset / 0x28U < 8U
            && plane_offset % 0x28U < 30U) {
            assert(cell.value == 0);
            ++clear_bytes;
        }
    }
    assert(clear_bytes == 30U * 8U * 4U);
    assert(workspace_pointer_bytes == 4
        && workspace_pointer == selected->native_title_workspace->allocation_address);
    assert(second_pointer_bytes == 4 && second_pointer == workspace_base + 0x21000);
    assert((post_workspace_flags == std::vector<std::uint8_t>{1, 0}));
    assert(display_bytes.size() == 0x7d00);
    std::vector<std::uint8_t> decoded_bytes;
    decoded_bytes.reserve(2176);
    for (std::size_t plane = 0; plane < 4; ++plane)
        for (std::size_t row = 0; row < 16; ++row)
            for (std::size_t column = 0; column < 34; ++column)
                decoded_bytes.push_back(display_bytes[0x1cc6 + plane * 0x1f40 + row * 0x28 + column]);
    assert(eon::to_hex(eon::sha256(decoded_bytes))
        == "d6171b32e5698b81c803d921cdd9badfcb6f11e4275a371b20744cac6bbd0735");
    std::vector<std::uint8_t> second_bytes;
    second_bytes.reserve(640);
    for (std::size_t plane = 0; plane < 4; ++plane)
        for (std::size_t row = 0; row < 16; ++row)
            for (std::size_t column = 0; column < 10; ++column)
                second_bytes.push_back(display_bytes[0x1e + plane * 0x1f40 + row * 0x28 + column]);
    assert(eon::to_hex(eon::sha256(second_bytes))
        == "7029f10a71452ad9c2aaef57ac59635833addf385ae32c367f4ebd0406c6d4d1");
    const auto visible_surface = host.deuteros_amiga_title_planar_surface();
    assert(visible_surface && visible_surface->width == 320 && visible_surface->height == 200
        && visible_surface->color_indices.size() == 320U * 200U
        && visible_surface->valid_pixels.size() == 320U * 200U);
    {
        const auto english = host.deuteros_amiga_localized_initializer_title_surface(
            "en", eon::Translator{});
        assert(english && english->rgba == visible_surface->rgba && english->text_overlays.empty());
        for (const auto& language : {"sv", "es"}) {
            const auto translator = eon::Translator::from_language(language);
            const auto localized = host.deuteros_amiga_localized_initializer_title_surface(
                language, translator);
            assert(localized && localized->text_overlays.size() == 1);
            const auto& overlay = localized->text_overlays.front();
            const auto offset = selected->native_compressed_title_text->position
                - dependency->native_graphics_compatibility->display_base;
            assert(overlay.x == (offset % 40U) * 8U && overlay.y == offset / 40U
                && overlay.width == 56 && overlay.height == 8
                && overlay.utf8 == translator.translate("THE SUN"));
            const auto repeated = host.deuteros_amiga_localized_initializer_title_surface(
                language, translator);
            assert(repeated && repeated->rgba == localized->rgba
                && repeated->text_overlays.size() == 1);
        }
        const auto unchanged = host.deuteros_amiga_title_planar_surface();
        assert(unchanged && unchanged->rgba == visible_surface->rgba
            && unchanged->text_overlays.empty());
    }
    constexpr std::string_view title_text = "THE SUN";
    for (std::size_t row = 0; row < 8; ++row)
        for (std::size_t column = 0; column < title_text.size(); ++column) {
            const auto glyph = read_owned(0x1f46e + (title_text[column] - 0x20U) * 8U + row, 1);
            std::uint8_t expected_color = 0;
            for (std::size_t plane = 0; plane < 4; ++plane) {
                const auto mask = read_owned(0x1f94c + plane * 2U + 1U, 1);
                const auto expected = static_cast<std::uint8_t>(glyph & mask);
                assert(display_bytes[plane * 0x1f40 + (row + 4U) * 0x28 + column + 31U] == expected);
            }
            for (std::size_t bit = 0; bit < 8; ++bit) {
                expected_color = 0;
                for (std::size_t plane = 0; plane < 4; ++plane) {
                    const auto value = display_bytes[plane * 0x1f40 + (row + 4U) * 0x28 + column + 31U];
                    expected_color |= static_cast<std::uint8_t>(((value >> (7U - bit)) & 1U) << plane);
                }
                const auto pixel = (row + 4U) * 320U + (column + 31U) * 8U + bit;
                assert(visible_surface->valid_pixels[pixel]
                    && visible_surface->color_indices[pixel] == expected_color);
            }
        }
    // Repeated presentation reads must preserve the admitted pixels and metadata.
    const auto repeated_surface = host.deuteros_amiga_title_planar_surface();
    assert(repeated_surface && *repeated_surface == *visible_surface);
    for (std::size_t row = 0; row < 16; ++row)
        for (std::size_t byte = 0; byte < 34; ++byte)
            for (std::size_t bit = 0; bit < 8; ++bit) {
                std::uint8_t expected_color = 0;
                for (std::size_t plane = 0; plane < 4; ++plane) {
                    const auto value = display_bytes[0x1cc6 + plane * 0x1f40 + row * 0x28 + byte];
                    expected_color |= static_cast<std::uint8_t>(((value >> (7U - bit)) & 1U) << plane);
                }
                const auto pixel = (184U + row) * 320U + (6U + byte) * 8U + bit;
                assert(visible_surface->valid_pixels[pixel]
                    && visible_surface->color_indices[pixel] == expected_color
                    && visible_surface->rgba[pixel * 4U + 3U] == 0xff);
            }
    for (std::size_t row = 0; row < 16; ++row)
        for (std::size_t byte = 0; byte < 10; ++byte)
            for (std::size_t bit = 0; bit < 8; ++bit) {
                std::uint8_t expected_color = 0;
                for (std::size_t plane = 0; plane < 4; ++plane) {
                    const auto value = display_bytes[0x1e + plane * 0x1f40 + row * 0x28 + byte];
                    expected_color |= static_cast<std::uint8_t>(((value >> (7U - bit)) & 1U) << plane);
                }
                const auto pixel = row * 320U + (30U + byte) * 8U + bit;
                assert(visible_surface->valid_pixels[pixel]
                    && visible_surface->color_indices[pixel] == expected_color
                    && visible_surface->rgba[pixel * 4U + 3U] == 0xff);
            }
    assert(workspace_bytes.size() == 0x30200);
    const auto workspace_span = std::span<const std::uint8_t>(workspace_bytes);
    assert(eon::to_hex(eon::sha256(workspace_span.first(0x21000)))
            == "359dcca2678b74eff176baa37c38276c9a86fe0c2e6207f238770e4d7df183ab"
        && eon::to_hex(eon::sha256(workspace_span.subspan(0x21000)))
            == "2ea2449fbbb83cb14933e9abc06a0b37f4e9ea75f9d9303899a4fe83e2a4aec4"
        && eon::to_hex(eon::sha256(workspace_span))
            == "90d6384cb645e2d61a05e4a353e614985e871377ab0efcbba492b045b9824770");
    assert(mounted_track.size() == 0x1600
        && eon::to_hex(eon::sha256(mounted_track))
            == "c238e42c7ba5e6b136b5711b5bb0a23f29d05026735977a397e9bf7a0fb3d9a6");
    const auto fabricated_observation = host.observe_deuteros_amiga_title_open_library_return(
        {3, 0x1ed80, 0x1ed02, 4, 0x1ed8c, -0x228, 0x1ed90,
            dependency->native_graphics_compatibility->library_token, 0x2000});
    assert(!fabricated_observation.accepted);
    const auto rejected_chip_observation = host.observe_deuteros_amiga_title_custom_chip_write(
        {4, 0x40498, 0xdff000, 0x40, 0x7fff});
    assert(!rejected_chip_observation.accepted);
    const auto after_rejection = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(after_rejection && after_rejection->open_library
        && after_rejection->native_graphics_compatibility
        && after_rejection->native_graphics_compatibility->generation
            == dependency->native_graphics_compatibility->generation
        && after_rejection->native_graphics_compatibility->allocation_base
            == dependency->native_graphics_compatibility->allocation_base
        && after_rejection->native_graphics_compatibility->display_base
            == dependency->native_graphics_compatibility->display_base
        && after_rejection->native_title_startup_compatibility
        && after_rejection->native_title_startup_compatibility->custom_register_intents
            == dependency->native_title_startup_compatibility->custom_register_intents
        && after_rejection->observed_custom_chip_write_count == 4);

    // Reach this boundary through the real opening, language key and disk
    // loads above. A host right-button hold cannot advance the main-stage
    // POTINP poll until the title's outstanding helper has returned.
    const auto before_right = host.drive_active_native_session(1, false, false);
    assert(before_right.accepted() && before_right.deuteros_amiga
        && before_right.deuteros_amiga->stop_reason
            == eon::DeuterosAmigaSessionStopReason::external_observation);
    const auto right_down = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
        0, 3, 0x2000, 128, 100, false});
    assert(right_down.accepted && !right_down.title_hit_selection
        && !right_down.queued_byte && right_down.checkpoint.last_event_code == 0x69);
    const auto held_right = host.drive_active_native_session(1, false, true);
    const auto after_right = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(held_right.accepted() && held_right.deuteros_amiga
        && held_right.deuteros_amiga->stop_reason
            == eon::DeuterosAmigaSessionStopReason::external_observation
        && held_right.deuteros_amiga->stop_before_address
            == before_right.deuteros_amiga->stop_before_address
        && after_right && !after_right->main_stage_loop_graphics
        && after_right->native_post_title_text
        && after_right->native_title_planar_helper
        && after_right->native_title_planar_helper->stop_before_address == 0x20bea
        && after_right->main_stage_state == eon::DeuterosAmigaMainStageState::awaiting_profile_two_bootstrap);
    const auto right_up = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
        0, 3, 0, 128, 100, false});
    assert(right_up.accepted && right_up.checkpoint.last_event_code == 0xe9);

    // The title server is distinct from the main-stage VBL server. A host
    // pulse may reach the local clock tail if its earlier services are idle.
    const auto title_vbl_generation = host.deuteros_amiga_vblank_registration_generation();
    assert(title_vbl_generation && *title_vbl_generation == selected->native_callback_guard->generation);
    const auto before_title_vbl = host.native_runtime_memory_checkpoint();
    assert(before_title_vbl);
    assert(host.tick_deuteros_amiga_vblank(*title_vbl_generation + 1U).status
        == eon::DeuterosAmigaVblankTickStatus::stale_generation);
    const auto first_title_vbl = host.tick_deuteros_amiga_vblank(*title_vbl_generation);
    const auto after_first_title_vbl = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!first_title_vbl.error.empty()) std::cerr << "Deuteros title VBL: " << first_title_vbl.error << '\n';
    assert(after_first_title_vbl && !after_first_title_vbl->native_callback_palette_waiting_for_pulse
        && after_first_title_vbl->native_callback_palette_generate
        && after_first_title_vbl->native_callback_palette_generate->eon_applied
        && !after_first_title_vbl->native_callback_palette_generate->original_execution_observed
        && after_first_title_vbl->native_callback_palette_generate->words == 118
        && after_first_title_vbl->native_callback_palette_generate->random_calls > 0);
    assert(after_first_title_vbl->native_callback_record_init
        && after_first_title_vbl->native_callback_record_init->eon_applied
        && !after_first_title_vbl->native_callback_record_init->original_execution_observed
        && after_first_title_vbl->native_callback_record_init->records == 6
        && after_first_title_vbl->native_callback_record_init->stop_before_address == 0x37344);
    assert(after_first_title_vbl->native_callback_groups
        && after_first_title_vbl->native_callback_groups->eon_applied
        && !after_first_title_vbl->native_callback_groups->original_execution_observed
        && after_first_title_vbl->native_callback_groups->groups == 8
        && after_first_title_vbl->native_callback_groups->selections == 75
        && after_first_title_vbl->native_callback_groups->stop_before_address == 0x37386);
    assert(after_first_title_vbl->native_callback_mode_branch
        && after_first_title_vbl->native_callback_mode_branch->eon_applied
        && !after_first_title_vbl->native_callback_mode_branch->original_execution_observed);
    assert(after_first_title_vbl->native_callback_mode_dispatch
        && after_first_title_vbl->native_callback_mode_dispatch->eon_applied
        && !after_first_title_vbl->native_callback_mode_dispatch->original_execution_observed);
    const auto second_title_vbl = host.tick_deuteros_amiga_vblank(*title_vbl_generation);
    const auto valid_clock_stop = [](std::uint32_t address) {
        switch (address) {
        case 0x20462: case 0x2046c: case 0x20472: case 0x40372:
        case 0x3fd22: case 0x3fd3c: case 0x3fdb6: case 0x3fdd0:
            return true;
        default: return false;
        }
    };
    assert(first_title_vbl.status == eon::DeuterosAmigaVblankTickStatus::tick_applied
        && first_title_vbl.title_clock_prefix_applied
        && first_title_vbl.title_clock_status_applied && valid_clock_stop(first_title_vbl.stop_before_address)
        && first_title_vbl.counter_after == first_title_vbl.counter_before + 4U
        && second_title_vbl.status == eon::DeuterosAmigaVblankTickStatus::tick_applied
        && second_title_vbl.title_clock_prefix_applied && second_title_vbl.title_clock_status_applied
        && valid_clock_stop(second_title_vbl.stop_before_address)
        && second_title_vbl.counter_before == first_title_vbl.counter_after
        && second_title_vbl.counter_after == second_title_vbl.counter_before + 4U);
    const auto after_title_vbl = host.native_runtime_memory_checkpoint();
    assert(after_title_vbl && after_title_vbl->initialized_bytes.size()
        == before_title_vbl->initialized_bytes.size());
    const auto clock_word = [](const auto& snapshot, std::uint32_t address, unsigned width) {
        std::uint32_t value = 0;
        for (unsigned byte = 0; byte < width; ++byte) {
            const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear,
                std::nullopt, address + byte};
            const auto cell = std::lower_bound(snapshot.initialized_bytes.begin(),
                snapshot.initialized_bytes.end(), location,
                [](const auto& item, const auto& target) { return item.location < target; });
            assert(cell != snapshot.initialized_bytes.end() && cell->location == location);
            value = (value << 8U) | cell->value;
        }
        return value;
    };
    assert((clock_word(*before_title_vbl, 0x20294, 2) & 0xffU) != 1
        && clock_word(*before_title_vbl, 0x202ba, 1) == 0
        && clock_word(*before_title_vbl, 0x202c8, 2) == 0
        && clock_word(*before_title_vbl, 0x202c6, 1) == 0
        && clock_word(*before_title_vbl, 0x13788, 2) < 192);
    assert(clock_word(*after_title_vbl, 0x202ba, 1) == 2
        && clock_word(*after_title_vbl, 0x13788, 2) == clock_word(*before_title_vbl, 0x13788, 2) + 8U
        && clock_word(*after_title_vbl, 0x40410, 4) == clock_word(*before_title_vbl, 0x40410, 4) + 8U
        && clock_word(*before_title_vbl, 0x20291, 1) == 0
        && clock_word(*before_title_vbl, 0x2027c, 2) + 8U < clock_word(*before_title_vbl, 0x2027e, 2)
        && clock_word(*after_title_vbl, 0x20278, 4) == clock_word(*before_title_vbl, 0x20278, 4) + 8U
        && clock_word(*after_title_vbl, 0x2027c, 2) == clock_word(*before_title_vbl, 0x2027c, 2) + 8U);
    const auto after_palette = [&](const std::uint32_t address, const unsigned width) {
        std::uint32_t value = 0;
        for (unsigned byte = 0; byte < width; ++byte) {
            const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear,
                std::nullopt, address + byte};
            const auto cell = std::lower_bound(after_title_vbl->initialized_bytes.begin(),
                after_title_vbl->initialized_bytes.end(), location,
                [](const auto& item, const auto& target) { return item.location < target; });
            assert(cell != after_title_vbl->initialized_bytes.end() && cell->location == location);
            value = (value << 8U) | cell->value;
        }
        return value;
    };
    assert(after_palette(0x1f42a, 2)
        == after_first_title_vbl->native_callback_palette_generate->seed_after);
    for (std::uint32_t i = 0; i < 118; ++i)
        assert(after_palette(0x1c0a2 + i, 1) == ((after_palette(0x1bf8c + 2 * i, 2) >> 5U) & 0x0fU));
    constexpr std::array<std::uint32_t, 6> record_ids{{28, 32, 34, 35, 39, 8}};
    for (std::uint32_t i = 0; i < record_ids.size(); ++i) {
        const auto id = record_ids[i], slot = 10U + i, base = 0x13810U + slot * 0xf6U;
        std::array<std::uint8_t, 0xf6> expected{};
        expected[0] = expected[1] = 0xff;
        expected[0x7b] = expected[0x81] = 1;
        expected[0x7d] = expected[0x83] = expected[0xab] = static_cast<std::uint8_t>(slot);
        expected[0x8c] = expected[0x8d] = 0xff;
        const auto colour = after_palette(0x1bf38U + 2U * id, 2);
        expected[0x90] = static_cast<std::uint8_t>(colour >> 8U);
        expected[0x91] = static_cast<std::uint8_t>(colour);
        expected[0xee] = 9; expected[0xef] = static_cast<std::uint8_t>(id); expected[0xf0] = 5;
        for (std::uint32_t j = 0; j < expected.size(); ++j)
            assert(after_palette(base + j, 1) == expected[j]);
        assert(after_palette(0x19722U + id, 1) == 5
            && after_palette(0x1965aU + id, 1) == slot + 1U
            && after_palette(0x1305eU + 2U * slot, 2) == 0x20
            && (after_palette(0x1970cU + id / 8U, 1) & (1U << (id % 8U))));
    }
    std::uint32_t group_records = 0;
    for (std::uint32_t slot = 18; slot <= 97; ++slot) {
        if (slot >= 20 && slot <= 23) continue;
        if (slot == 48) continue;
        const auto base = 0x13810U + slot * 0xf6U;
        const auto id = after_palette(base + 0xefU, 1);
        assert(id >= 42 && id <= 160 && after_palette(base + 0xeeU, 1) == 9
            && after_palette(base + 0xf0U, 1) == 5
            && after_palette(base, 2) == 0xffff
            && after_palette(base + 0x90U, 2) == after_palette(0x1bf38U + 2U * id, 2)
            && after_palette(0x1305eU + 2U * slot, 2) == 0x20);
        ++group_records;
    }
    assert(group_records == 75);
    const auto& mode_branch = *after_first_title_vbl->native_callback_mode_branch;
    assert(mode_branch.copied_value == after_palette(0x1378e, 4)
        && mode_branch.copied_value == after_palette(0x1c26c, 4)
        && mode_branch.mode_word == after_palette(0x4040e, 2)
        && mode_branch.call_address == (mode_branch.mode_word == 5 ? 0x40566U : 0x4056eU)
        && mode_branch.call_target == (mode_branch.mode_word == 5 ? 0x36a8cU : 0x1fb9aU));
    const auto& mode_dispatch = *after_first_title_vbl->native_callback_mode_dispatch;
    if (mode_branch.mode_word == 5) assert(mode_dispatch.stop_before_address == 0x201cc);
    else {
        assert(mode_dispatch.stop_before_address == 0x1fbaa
            && mode_dispatch.table_address == after_palette(0x1f97c, 4)
            && mode_dispatch.table_offset == after_palette(mode_dispatch.table_address + 10U, 2));
        const auto displacement = static_cast<std::int16_t>(mode_dispatch.table_offset);
        assert(static_cast<std::int64_t>(mode_dispatch.stream_address)
            == static_cast<std::int64_t>(mode_dispatch.table_address) + displacement);
        assert(after_first_title_vbl->native_callback_mode_text_prefix
            && after_first_title_vbl->native_callback_mode_text_prefix->eon_applied
            && !after_first_title_vbl->native_callback_mode_text_prefix->original_execution_observed);
        const auto& prefix = *after_first_title_vbl->native_callback_mode_text_prefix;
        assert(prefix.stream_address == mode_dispatch.stream_address
            && prefix.next_address == prefix.stream_address + 7U
            && prefix.source_offset == (prefix.stream_address == 0x1c7f2 ? 79735U : 90097U)
            && prefix.source_size == (prefix.stream_address == 0x1c7f2 ? 28U : 27U)
            && prefix.text_key == (prefix.stream_address == 0x1c7f2
                ? "deuteros.amiga.title.credit-french" : "deuteros.amiga.title.credit-german")
            && prefix.cursor == after_palette(0x1f168, 4) + 0xa0U
            && after_palette(0x1f96c, 4) == 0x1f964
            && after_palette(0x1f970, 4) == 0x1f8ec);
        assert(after_first_title_vbl->native_callback_mode_text_render
            && after_first_title_vbl->native_callback_mode_text_render->eon_rendered
            && !after_first_title_vbl->native_callback_mode_text_render->original_execution_observed);
        const auto& rendered = *after_first_title_vbl->native_callback_mode_text_render;
        assert(rendered.position == prefix.cursor && rendered.glyph_count == prefix.source_size
            && rendered.cursor_after == prefix.cursor + prefix.source_size
            && rendered.text_key == prefix.text_key && after_palette(0x1f974, 4) == rendered.cursor_after);
        assert(after_first_title_vbl->native_callback_post_text_input
            && after_first_title_vbl->native_callback_post_text_input->eon_applied
            && !after_first_title_vbl->native_callback_post_text_input->original_execution_observed);
        const auto& input_gate = *after_first_title_vbl->native_callback_post_text_input;
        assert(input_gate.input_word == after_palette(0x1ffd4, 2)
            && input_gate.stop_before_address == ((input_gate.input_word & 1U) ? 0x222ccU
                : (input_gate.input_word & 2U) ? 0x223bcU : 0x223f0U));
        if (!(input_gate.input_word & 1U)) assert(after_palette(0x222be, 1) == 0);
        if (input_gate.stop_before_address == 0x223bc) {
            assert(after_first_title_vbl->native_callback_post_text_dispatch
                && after_first_title_vbl->native_callback_post_text_dispatch->eon_applied
                && !after_first_title_vbl->native_callback_post_text_dispatch->original_execution_observed);
            const auto& dispatch = *after_first_title_vbl->native_callback_post_text_dispatch;
            const auto pointer = after_palette(0x222a2, 4);
            assert(dispatch.stop_before_address == 0x223dc && dispatch.return_address == 0x223de
                && dispatch.target == (pointer ? pointer : 0x36a8cU) && dispatch.fallback == !pointer
                && after_palette(0x3f77c, 2) == 0);
        }
        // Exercise both dispatch arms with the live original code. The
        // isolated pointer values are test inputs, not observed game state.
        {
            eon::NativeRuntimeMemory fixture;
            eon::NativeRuntimeEffectBatch seed{"deuteros-post-text-dispatch-test", true, {}};
            const auto copy_byte = [&](const std::uint32_t address) {
                seed.effects.push_back({seed.effects.size() + 1U,
                    {eon::NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
                    after_palette(address, 1)});
            };
            for (std::uint32_t i = 0; i < 48; ++i) copy_byte(0x223bc + i);
            for (std::uint32_t i = 0; i < 4; ++i) copy_byte(0x222a2 + i);
            seed.effects.push_back({seed.effects.size() + 1U,
                {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a13},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, 0x55});
            assert(fixture.apply(seed).accepted);
            for (const std::uint32_t pointer : {0U, 0x123456U}) {
                auto branch = fixture;
                assert(branch.apply({"test-pointer", true, {{1,
                    {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x222a2},
                    eon::MemoryTransferElementWidth::longword,
                    eon::NativeRuntimeByteOrder::big_endian, pointer}}}).accepted);
                auto gate = input_gate;
                gate.input_word = 2; gate.stop_before_address = 0x223bc;
                const auto next = eon::advance_deuteros_amiga_callback_post_text_dispatch(gate, branch);
                assert(next.accepted && next.checkpoint.target == (pointer ? pointer : 0x36a8cU)
                    && next.checkpoint.fallback == !pointer && next.checkpoint.return_address == 0x223de
                    && branch.read_linear_range(0x3f77c, 2) == std::vector<std::uint8_t>({0, 0})
                    && branch.read_linear_range(0x20a13, 1)
                        == std::vector<std::uint8_t>({static_cast<std::uint8_t>(pointer ? 0x55 : 0)}));
                const auto before_reject = branch.checksum();
                assert(!eon::advance_deuteros_amiga_callback_post_text_dispatch(gate, branch).accepted
                    && branch.checksum() == before_reject);
            }
        }
        for (std::uint32_t column = 0; column < rendered.glyph_count; ++column) {
            const auto ch = after_palette(prefix.next_address + column, 1);
            assert(ch >= 0x20 && ch <= 0x7e);
            for (std::uint32_t row = 0; row < 8; ++row) {
                const auto glyph = after_palette(0x1f46eU + (ch - 0x20U) * 8U + row, 1);
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto bg = after_palette(0x1f8ecU + plane * 2U + 1U, 1);
                    const auto fg = after_palette(0x1f964U + plane * 2U + 1U, 1);
                    assert(after_palette(rendered.position + column + row * 0x28U + plane * 0x1f40U, 1)
                        == ((bg & (~glyph & 255U)) | (fg & glyph)));
                }
            }
        }
        const auto translator = eon::Translator::from_language("sv");
        const auto localized = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
        assert(localized && localized->text_overlays.size() == 1);
        const auto& overlay = localized->text_overlays.front();
        assert(overlay.x == 0 && overlay.y == 4 && overlay.width == rendered.glyph_count * 8U
            && overlay.height == 8 && overlay.utf8 == translator.translate(
                prefix.stream_address == 0x1c7f2 ? "@1991 i.r.bird. v1(French)" : "@1991 i.r.bird v1 (German)"));
    }
    const auto after_second_title_vbl = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(after_second_title_vbl && after_second_title_vbl->native_callback_palette_generate
        && after_second_title_vbl->native_callback_palette_generate->seed_after
            == after_first_title_vbl->native_callback_palette_generate->seed_after
        && !after_second_title_vbl->native_callback_palette_waiting_for_pulse);
    const auto display_base = after_palette(0x1f168, 4);
    for (std::size_t i = 0; i < before_title_vbl->initialized_bytes.size(); ++i) {
        const auto& before = before_title_vbl->initialized_bytes[i];
        const auto& after = after_title_vbl->initialized_bytes[i];
        assert(before.location == after.location);
        if (before.location.address_space != eon::NativeRuntimeAddressSpace::linear
            || before.location.segment || before.location.offset < 0x20284
            || before.location.offset >= 0x20288) {
            const auto address = before.location.offset;
            bool palette_write = before.location.address_space == eon::NativeRuntimeAddressSpace::linear
                && !before.location.segment && ((address >= 0x1bf8c && address < 0x1c078)
                    || (address >= 0x1c0a2 && address < 0x1c118)
                    || (address >= 0x1f42a && address < 0x1f42c));
            if (before.location.address_space == eon::NativeRuntimeAddressSpace::linear && !before.location.segment) {
                palette_write |= (first_title_vbl.title_clock_prefix_applied || second_title_vbl.title_clock_prefix_applied)
                    && (address == 0x202baU || (address >= 0x20294U && address < 0x20298U)
                    || (address >= 0x12ee8U && address < 0x12eeaU)
                    || (address >= 0x13788U && address < 0x13790U)
                    || (address >= 0x40410U && address < 0x40414U));
                palette_write |= (first_title_vbl.title_clock_status_applied || second_title_vbl.title_clock_status_applied)
                    && ((address >= 0x20278U && address < 0x2027cU)
                        || (address >= 0x2027cU && address < 0x2027eU));
                palette_write |= first_title_vbl.title_button_timer_applied
                    && address >= 0x1ffd6U && address < 0x1ffd8U
                    && !(after_palette(0x1ffd4, 2) & 1U) && after_palette(0x1ffd6, 2) == 25U;
                palette_write |= address >= 0x13810U + 10U * 0xf6U && address < 0x13810U + 16U * 0xf6U;
                palette_write |= address >= 0x13810U + 18U * 0xf6U && address < 0x13810U + 98U * 0xf6U;
                palette_write |= address >= 0x1305eU + 2U * 18U && address < 0x1305eU + 2U * 98U;
                palette_write |= address >= 0x256c0U && address <= 0x256e2U;
                palette_write |= address >= 0x1965aU + 42U && address <= 0x1965aU + 160U;
                palette_write |= address >= 0x19722U + 42U && address <= 0x19722U + 160U;
                palette_write |= address >= 0x1970cU && address <= 0x1970cU + 20U;
                palette_write |= address >= 0x1c26cU && address < 0x1c270U;
                palette_write |= address >= 0x1f96cU && address < 0x1f978U;
                palette_write |= address == 0x1f98cU;
                palette_write |= address == 0x222beU && after_first_title_vbl->native_callback_post_text_input
                    && !(after_first_title_vbl->native_callback_post_text_input->input_word & 1U);
                if (after_first_title_vbl->native_callback_mode_text_render && address >= display_base) {
                    const auto delta = address - display_base, plane = delta / 0x1f40U, within = delta % 0x1f40U;
                    const auto columns = after_first_title_vbl->native_callback_mode_text_render->glyph_count;
                    palette_write |= plane < 4U && within >= 0xa0U && within < 0xa0U + 8U * 0x28U
                        && (within - 0xa0U) % 0x28U < columns;
                }
                palette_write |= address >= 0x1970cU && address < 0x19711U;
                for (std::uint32_t i = 0; i < record_ids.size(); ++i) {
                    const auto id = record_ids[i], slot = 10U + i;
                    palette_write |= address == 0x19722U + id || address == 0x1965aU + id
                        || (address >= 0x1305eU + 2U * slot && address < 0x13060U + 2U * slot);
                }
            }
            if (!palette_write) assert(before.value == after.value);
        }
    }

    // A real host pointer event changes the hit, then the same position
    // exercises the original unchanged-selection RTS on the next callback.
    if (after_first_title_vbl->native_callback_post_text_input
        && after_first_title_vbl->native_callback_post_text_input->stop_before_address == 0x223f0) {
        // The first hover comes from the post-credit input gate, before any
        // action has returned. Row three, left half selects Earth City.
        const auto earth_hover = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
            0, 0, 0, 32, 72, false});
        if (!earth_hover.accepted || earth_hover.title_hit_selection_boundary
            || !earth_hover.title_hit_selection || earth_hover.title_hit_selection->selector_index != 7)
            throw std::runtime_error("Deuteros first Earth City hover: "
                + earth_hover.title_hit_selection_boundary.value_or(earth_hover.error));
        assert(earth_hover.title_hit_selection->selector_identity == 4);
        const auto earth_surface = host.deuteros_amiga_title_planar_surface();
        assert(earth_surface);
        for (const auto& language : {"en", "sv"}) {
            const auto translator = eon::Translator::from_language(language);
            const auto localized = host.deuteros_amiga_localized_initializer_title_surface(language, translator);
            assert(localized && localized->text_overlays.size() == 1
                && localized->text_overlays.front().utf8 == translator.translate("Earth City")
                && localized->text_overlays.front().width == (french_live ? 88 : 72));
        }
        const auto unchanged_earth = host.deuteros_amiga_title_planar_surface();
        assert(unchanged_earth && unchanged_earth->rgba == earth_surface->rgba);
        // The first French probe ends at the first owned hover.
        if (french_live && !french_time) return 0;
        const eon::DeuterosAmigaInputDeviceEonHostEvent pointer_event{
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
            0, 0, 0, 32, 24, false};
        const auto first = host.observe_deuteros_amiga_sdl_input_event(pointer_event);
        const auto second = host.observe_deuteros_amiga_sdl_input_event(pointer_event);
        if (!second.accepted) throw std::runtime_error("Deuteros repeated pointer: " + second.error);
        if (!first.accepted || !first.title_hit_selection || !second.title_hit_selection
            || second.title_hit_selection->selector_changed) {
            std::cerr << "Deuteros pointer selection: first accepted=" << first.accepted
                << " selection=" << first.title_hit_selection.has_value()
                << " error=" << first.error << " boundary=" << first.title_hit_selection_boundary.value_or("")
                << "; second accepted=" << second.accepted
                << " selection=" << second.title_hit_selection.has_value()
                << " changed=" << (second.title_hit_selection && second.title_hit_selection->selector_changed)
                << " error=" << second.error << " boundary=" << second.title_hit_selection_boundary.value_or("") << '\n';
        }
        assert(first.accepted && first.title_hit_selection && second.title_hit_selection
            && !second.title_hit_selection->selector_changed);
        const auto returned = host.deuteros_amiga_title_dependency_chain_checkpoint();
        assert(returned && returned->native_callback_selector_return
            && returned->native_callback_selector_return->eon_applied
            && !returned->native_callback_selector_return->original_execution_observed
            && returned->native_callback_selector_return->pointer_x == 32);
        if (time_button_only) {
            // Press the selected time button before a turn is pending, then
            // hold it through the short clock window using normal VBLs.
            const auto initial_clock = host.native_runtime_memory_checkpoint();
            if (!initial_clock || clock_word(*initial_clock, 0x20291, 1) != 0)
                throw std::runtime_error("Deuteros time button requires an initially idle turn");
            const auto click = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 32, 24, false});
            const auto clicked = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!click.accepted || click.title_hit_selection_boundary || !clicked
                || !clicked->native_callback_action_wait
                || clicked->native_callback_action_wait->phase != eon::DeuterosAmigaActionButtonPhase::waiting_release)
                throw std::runtime_error("Deuteros time-button click: "
                    + click.title_hit_selection_boundary.value_or(click.error));
            const auto pressed = host.native_runtime_memory_checkpoint();
            if (!pressed || !(clock_word(*pressed, 0x1ffd4, 2) & 1U)
                || clock_word(*pressed, 0x20276, 2) != clock_word(*initial_clock, 0x2027c, 2)
                || clock_word(*pressed, 0x2027c, 2) != 0x38 || clock_word(*pressed, 0x2027e, 2) != 0x3c)
                throw std::runtime_error("Deuteros time-button press did not open its clock window");
            bool turn_advanced = false;
            std::uint32_t last_stop = 0;
            std::string tick_error, trace;
            for (unsigned pulse = 0; pulse < 64; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(returned->native_callback_selector_return->generation);
                if (tick.status != eon::DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Deuteros held time-button VBL: " + tick.error);
                if (!tick.error.empty()) tick_error = tick.error;
                last_stop = tick.stop_before_address;
                if (pulse < 4) {
                    const auto state = host.native_runtime_memory_checkpoint();
                    if (state) trace += " pulse=" + std::to_string(pulse)
                        + " stop=" + std::to_string(last_stop)
                        + " clock=" + std::to_string(tick.title_clock_status_applied)
                        + " pending=" + std::to_string(clock_word(*state, 0x20291, 1))
                        + " period=" + std::to_string(clock_word(*state, 0x2027c, 2))
                        + " limit=" + std::to_string(clock_word(*state, 0x2027e, 2))
                        + " countdown=" + std::to_string(clock_word(*state, 0x1c397, 1))
                        + " scan=" + std::to_string(clock_word(*state, 0x1bf30, 1));
                }
                if (tick.title_clock_status_applied) {
                    const auto state = host.native_runtime_memory_checkpoint();
                    if (!state) throw std::runtime_error("Deuteros held time-button state missing");
                    if (clock_word(*state, 0x20291, 1) == 1
                        && clock_word(*state, 0x1bf30, 1) != clock_word(*pressed, 0x1bf30, 1)) {
                        turn_advanced = true;
                        break;
                    }
                }
            }
            if (!turn_advanced)
                throw std::runtime_error("Deuteros held time button did not reach turn status scan: stop="
                    + std::to_string(last_stop) + " error=" + tick_error + trace);
            const auto release = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                0, 1, 0, 32, 24, false});
            const auto released = host.deuteros_amiga_title_dependency_chain_checkpoint();
            const auto released_memory = host.native_runtime_memory_checkpoint();
            if (!release.accepted || release.title_hit_selection_boundary || !released
                || !released->native_callback_action_wait
                || released->native_callback_action_wait->phase != eon::DeuterosAmigaActionButtonPhase::waiting_press
                || released->native_callback_action_wait->stop_before_address != 0x23fb0
                || !released_memory || clock_word(*released_memory, 0x20291, 1) != 0
                || (clock_word(*released_memory, 0x1ffd4, 2) & 1U))
                throw std::runtime_error("Deuteros time-button release: "
                    + release.title_hit_selection_boundary.value_or(release.error));
            const auto next_press = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 32, 24, false});
            const auto resumed = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!next_press.accepted || next_press.title_hit_selection_boundary || !resumed
                || !resumed->native_callback_action_resume)
                throw std::runtime_error("Deuteros time-button next press: "
                    + next_press.title_hit_selection_boundary.value_or(next_press.error));
            const auto next_release = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                0, 1, 0, 64, 136, false});
            if (!next_release.accepted || next_release.title_hit_selection_boundary)
                throw std::runtime_error("Deuteros time-button next release: "
                    + next_release.title_hit_selection_boundary.value_or(next_release.error));
            const auto motion = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 64, 136, false});
            if (!motion.accepted || motion.title_hit_selection_boundary || !motion.title_hit_selection)
                throw std::runtime_error("Deuteros time-button Research motion: "
                    + motion.title_hit_selection_boundary.value_or(motion.error));
            const auto research_click = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 64, 136, false});
            const auto research_state = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!research_click.accepted || research_click.title_hit_selection_boundary || !research_state
                || !research_state->native_research_click || !research_state->native_research_entry)
                throw std::runtime_error("Deuteros time-button Research click: "
                    + research_click.title_hit_selection_boundary.value_or(research_click.error));
            return 0;
        }
        // Button messages use the last motion coordinates, even if the host
        // button event carries a different position.
        const auto left = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
            0, 1, 0x4000, 250, 150, false});
        if (!left.accepted) throw std::runtime_error("Deuteros left button: " + left.error);
        const auto button = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!button || !button->native_callback_button_prefix)
            throw std::runtime_error("Deuteros left button prefix: "
                + left.title_hit_selection_boundary.value_or("missing checkpoint"));
        assert(button->native_callback_button_prefix->eon_applied
            && !button->native_callback_button_prefix->original_execution_observed
            && button->native_callback_button_prefix->input_word & 1U);
        assert(button->native_callback_button_prefix->pointer_x == 32
            && button->native_callback_button_prefix->pointer_y == 24
            && button->native_callback_button_prefix->stop_before_address == 0x22354
            && button->native_callback_button_prefix->cleared_descriptor);
        if (!left.title_pre_dispatch || !button->native_callback_action_entry)
            throw std::runtime_error("Deuteros source action entry: "
                + left.title_hit_selection_boundary.value_or("missing pre-dispatch or entry"));
        const auto& entry = *button->native_callback_action_entry;
        const auto cleared_memory = host.native_runtime_memory_checkpoint();
        const auto cleared_byte = [&](const std::uint32_t address) {
            assert(cleared_memory);
            const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear,
                std::nullopt, address};
            const auto cell = std::lower_bound(cleared_memory->initialized_bytes.begin(),
                cleared_memory->initialized_bytes.end(), location,
                [](const auto& item, const auto& target) { return item.location < target; });
            assert(cell != cleared_memory->initialized_bytes.end() && cell->location == location);
            return cell->value;
        };
        assert(after_palette(0x1ffd8, 1) == 1 && cleared_byte(0x1ffd8) == 0
            && cleared_byte(0x1ffd9) == 1);
        std::uint32_t empty_image = 0;
        std::uint32_t sprite_image = 0;
        for (unsigned i = 0; i < 4; ++i) {
            empty_image = (empty_image << 8U) | cleared_byte(0x2008e + i);
            sprite_image = (sprite_image << 8U) | cleared_byte(0x1ffda + i);
        }
        assert(empty_image == 0x2001e && sprite_image == 0x2001e
            && button->native_graphics_compatibility
            && button->native_graphics_compatibility->eon_title_sprite_hidden);
        assert(left.title_pre_dispatch->selector_index == 1 && entry.eon_applied
            && !entry.original_execution_observed && entry.target == 0x23f60
            && entry.return_address == 0x22390 && entry.stop_before_address == 0x23f72
            && entry.copied_y == after_palette(0x202bc, 2) && entry.d0_word == 1);
        if (!button->native_callback_action_planar || !button->native_callback_action_wait)
            throw std::runtime_error("Deuteros action wait: "
                + left.title_hit_selection_boundary.value_or("missing planar/wait checkpoint"));
        test_deuteros_amiga_action_wait(host);

        if (french_live) {
            const auto returned = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!returned || !returned->native_callback_action_return
                || returned->native_callback_action_return->stream_address != 0x1d18e
                || !returned->native_callback_action_label
                || !returned->native_callback_action_label->text_key.ends_with("-french"))
                throw std::runtime_error("Deuteros French Time return unavailable");
            const auto motion = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 32, 72, false});
            const auto click = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 32, 72, false});
            const auto city = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!motion.accepted || motion.title_hit_selection_boundary || !click.accepted
                || click.title_hit_selection_boundary || !city || !city->native_earth_city_input_gate)
                throw std::runtime_error("Deuteros French Earth City: "
                    + click.title_hit_selection_boundary.value_or(click.error));
            if (french_research) {
                const auto release = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                    0, 1, 0, 32, 72, false});
                if (!release.accepted || release.title_hit_selection_boundary)
                    throw std::runtime_error("French Earth City release: "
                        + release.title_hit_selection_boundary.value_or(release.error));
                const auto research = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                    0, 0, 0, 64, 136, false});
                const auto hovered = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!research.accepted || research.title_hit_selection_boundary || !hovered
                    || !hovered->native_earth_city_hover
                    || hovered->native_earth_city_hover->selection.selector_identity != 12)
                    throw std::runtime_error("French Research hover: "
                        + research.title_hit_selection_boundary.value_or(research.error));
                const auto original = host.deuteros_amiga_title_planar_surface();
                const auto translator = eon::Translator::from_language("sv");
                const auto localized = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
                assert(original && localized && localized->text_overlays.size() == 1
                    && localized->text_overlays.front().utf8 == translator.translate("Research"));
                const auto unchanged = host.deuteros_amiga_title_planar_surface();
                assert(unchanged && unchanged->rgba == original->rgba);
                const auto click_research = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                    0, 1, 0x4000, 64, 136, false});
                const auto entered = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!click_research.accepted || click_research.title_hit_selection_boundary
                    || !entered || !entered->native_research_click || !entered->native_research_entry)
                    throw std::runtime_error("French Research click: "
                        + click_research.title_hit_selection_boundary.value_or(click_research.error));
                const auto release_research = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                    0, 1, 0, 64, 136, false});
                const auto released = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!release_research.accepted || release_research.title_hit_selection_boundary
                    || !released || !released->native_research_input_wait
                    || released->native_research_input_wait->waiting_for_release
                    || released->native_research_input_wait->stop_before_address != 0x223f0)
                    throw std::runtime_error("French Research release: "
                        + release_research.title_hit_selection_boundary.value_or(release_research.error));
                const auto grid_motion = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                    0, 0, 0, 266, 60, false});
                const auto grid = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!grid_motion.accepted || grid_motion.title_hit_selection_boundary || !grid
                    || !grid->native_research_descriptor_motion)
                    throw std::runtime_error("French Research grid motion: "
                        + grid_motion.title_hit_selection_boundary.value_or(grid_motion.error));
                const auto grid_click = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                    0, 1, 0x4000, 266, 60, false});
                const auto project = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!grid_click.accepted || grid_click.title_hit_selection_boundary || !project
                    || !project->native_research_descriptor_service
                    || !project->native_research_descriptor_service->accepted
                    || project->native_research_descriptor_service->record != 0x19f1c
                    || project->native_research_descriptor_service->localized.id
                        != "deuteros.amiga.research.orbital-factory-section-french")
                    throw std::runtime_error("French Research grid click: "
                        + grid_click.title_hit_selection_boundary.value_or(grid_click.error));
                const auto before = host.deuteros_amiga_title_planar_surface();
                const auto presentation = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
                assert(before && presentation);
                assert(std::ranges::any_of(presentation->text_overlays, [&](const auto& text) {
                    return text.utf8 == translator.translate("Orbital Factory Section");
                }));
                const auto after = host.deuteros_amiga_title_planar_surface();
                assert(after && before->rgba == after->rgba);
                const auto grid_release = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                    0, 1, 0, 266, 60, false});
                const auto returned_grid = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!grid_release.accepted || grid_release.title_hit_selection_boundary
                    || !returned_grid || !returned_grid->native_research_input_wait
                    || returned_grid->native_research_input_wait->waiting_for_release
                    || returned_grid->native_research_input_wait->stop_before_address != 0x223f0)
                    throw std::runtime_error("French Research project release: "
                        + grid_release.title_hit_selection_boundary.value_or(grid_release.error));
                const auto next_motion = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                    0, 0, 0, 266, 52, false});
                const auto next_click = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                    0, 1, 0x4000, 266, 52, false});
                const auto next_project = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!next_motion.accepted || next_motion.title_hit_selection_boundary
                    || !next_click.accepted || next_click.title_hit_selection_boundary || !next_project
                    || !next_project->native_research_descriptor_service
                    || next_project->native_research_descriptor_service->record != 0x19ef4)
                    throw std::runtime_error("French Research second project: "
                        + next_click.title_hit_selection_boundary.value_or(next_click.error));
                const auto next_presentation = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
                assert(next_presentation && std::ranges::any_of(next_presentation->text_overlays, [&](const auto& text) {
                    return text.utf8 == translator.translate("Hydrogen Methanol Fuel");
                }));
                const auto second_release = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                    0, 1, 0, 266, 52, false});
                if (!second_release.accepted || second_release.title_hit_selection_boundary)
                    throw std::runtime_error("French Research second release: "
                        + second_release.title_hit_selection_boundary.value_or(second_release.error));
                test_french_time_after_research(host, translator);
            }
            return 0;
        }

        const auto second_earth_hover = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
            0, 0, 0, 32, 72, false});
        if (!second_earth_hover.accepted || second_earth_hover.title_hit_selection_boundary
            || !second_earth_hover.title_hit_selection
            || second_earth_hover.title_hit_selection->selector_index != 7)
            throw std::runtime_error("Deuteros returned Earth City hover: "
                + second_earth_hover.title_hit_selection_boundary.value_or(second_earth_hover.error));
        const auto earth_click = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
            0, 1, 0x4000, 32, 72, false});
        if (!earth_click.accepted || earth_click.title_hit_selection_boundary
            || !earth_click.title_initializer_eon_candidate)
            throw std::runtime_error("Deuteros Earth City click: "
                + earth_click.title_hit_selection_boundary.value_or(earth_click.error));
        assert(earth_click.title_initializer_eon_candidate->selected_selector_index == 7
            && earth_click.title_initializer_eon_candidate->selected_action_target == 0x20cfe
            && !earth_click.title_initializer_eon_candidate->title_action_call_executed);
        const auto city_boundary = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!city_boundary || !city_boundary->native_earth_city_after_copy
            || !city_boundary->native_earth_city_after_descriptor)
            throw std::runtime_error("Deuteros Earth City descriptor continuation checkpoint is missing");
        if (!city_boundary->native_earth_city_input_gate)
            throw std::runtime_error("Deuteros Earth City input gate checkpoint is missing");
        const auto gate_address = city_boundary->native_earth_city_input_gate->stop_before_address;
        if (gate_address != 0x1f3ea)
            throw std::runtime_error("Deuteros Earth City initial input gate stopped at "
                + std::to_string(gate_address));
        const auto earth_release = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
            0, 1, 0, 32, 72, false});
        if (!earth_release.accepted)
            throw std::runtime_error("Deuteros Earth City release: " + earth_release.error);
        const auto released_city = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!released_city || !released_city->native_earth_city_input_gate)
            throw std::runtime_error("Deuteros Earth City release checkpoint is missing");
        const auto released_address = released_city->native_earth_city_input_gate->stop_before_address;
        if (released_address != 0x223f0)
            throw std::runtime_error("Deuteros Earth City release stopped at "
                + std::to_string(released_address));
        assert(city_boundary->native_earth_city_after_copy->returned.return_address == 0x20d04
            && city_boundary->native_earth_city_after_copy->palette.eon_load_rgb4
            && city_boundary->native_earth_city_after_copy->descriptor.eon_decoded);
        assert(city_boundary->native_earth_city_after_descriptor->accepted
            && city_boundary->native_earth_city_after_descriptor->returned.eon_completed
            && city_boundary->native_earth_city_after_descriptor->records.eon_completed
            && city_boundary->native_earth_city_after_descriptor->update.eon_completed
            && city_boundary->native_earth_city_after_descriptor->update.stop_before_address == 0x20d4e
            && !city_boundary->native_earth_city_after_descriptor->update.original_execution_observed);
        const auto city_surface = host.deuteros_amiga_title_planar_surface();
        assert(city_surface);
        const auto swedish = eon::Translator::from_language("sv");
        const auto localized_city = host.deuteros_amiga_localized_initializer_title_surface("sv", swedish);
        assert(localized_city && localized_city->text_overlays.size() == 1
            && localized_city->text_overlays.front().utf8 == swedish.translate("THE SUN"));
        assert(released_city->native_earth_city_dispatch
            && released_city->native_earth_city_released_selector
            && released_city->native_earth_city_released_selector->selection.selector_index == 7);
        const auto clicked_city = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
            0, 1, 0x4000, 32, 72, false});
        const auto pending_city_action = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!clicked_city.accepted || !pending_city_action || pending_city_action->native_earth_city_click)
            throw std::runtime_error("Deuteros Earth City selector click: "
                + clicked_city.title_hit_selection_boundary.value_or(clicked_city.error));
        if (!clicked_city.title_initializer_eon_candidate
            || !pending_city_action->native_earth_city_input_gate
            || pending_city_action->native_earth_city_input_gate->boundary
                != eon::DeuterosAmigaEarthCityInputBoundary::waiting_for_release)
            throw std::runtime_error("Deuteros Earth City stationary reentry: "
                + clicked_city.title_hit_selection_boundary.value_or("missing continuation"));
        const auto second_release = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
            0, 1, 0, 32, 72, false});
        const auto second_city = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!second_release.accepted || !second_city || !second_city->native_earth_city_released_selector
            || second_city->native_earth_city_click)
            throw std::runtime_error("Deuteros Earth City second release: " + second_release.error);
        const auto second_click = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
            0, 1, 0x4000, 32, 72, false});
        if (!second_click.accepted || !second_click.title_initializer_eon_candidate)
            throw std::runtime_error("Deuteros Earth City second stationary click: "
                + second_click.title_hit_selection_boundary.value_or(second_click.error));
        const auto third_release = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
            0, 1, 0, 32, 72, false});
        if (!third_release.accepted)
            throw std::runtime_error("Deuteros Earth City third release: " + third_release.error);
        if (continuous_only) {
            if (production_order_only) {
                eon::test::check_deuteros_amiga_continuous_session(host, true);
                eon::test::check_deuteros_amiga_production_order_host(host, production_interrupt_only);
                return 0;
            }
            if (second_queue_only) {
                eon::test::check_second_training_queue(host);
                return 0;
            }
            eon::test::check_deuteros_amiga_continuous_session(host, false, research_reentry);
            eon::test::check_deuteros_amiga_research_completion_host(host, research_reentry);
            return 0;
        }
        if (production_only) {
            const auto hover = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 32, 96, false});
            const auto selected = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!hover.accepted || hover.title_hit_selection_boundary || !selected
                || !selected->native_earth_city_hover
                || selected->native_earth_city_hover->selection.selector_identity != 13
                || selected->native_earth_city_hover->selection.selector_index != 9)
                throw std::runtime_error("Deuteros Production hover: "
                    + hover.title_hit_selection_boundary.value_or(hover.error));
            const auto translator = eon::Translator::from_language("sv");
            const auto surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
            const auto boundary = host.deuteros_amiga_title_stage_boundary();
            if (!surface || !boundary)
                throw std::runtime_error("Deuteros Production presentation: missing surface or source boundary");
            const auto label = std::ranges::find(boundary->admitted_game_text,
                "deuteros.amiga.title.production-german", &eon::AdmittedGameText::id);
            if (label == boundary->admitted_game_text.end() || label->original_text != "Produktion")
                throw std::runtime_error("Deuteros Production presentation: missing German source token");
            const auto localized = eon::localize_admitted_game_text(
                eon::Game::deuteros, eon::Platform::amiga, *label, "sv", translator);
            if (localized.displayed_text != translator.translate("Production"))
                throw std::runtime_error("Deuteros Production presentation: wrong catalog translation");
            // Swedish and the selected German source both spell this label
            // Produktion. The native glyphs already show the requested text.
            if (localized.displayed_text == label->original_text) {
                const auto original = host.deuteros_amiga_title_planar_surface();
                if (!original || !surface->text_overlays.empty() || surface->rgba != original->rgba)
                    throw std::runtime_error("Deuteros Production presentation: matching source changed");
            } else if (surface->text_overlays.empty()
                || surface->text_overlays.front().utf8 != localized.displayed_text) {
                throw std::runtime_error("Deuteros Production presentation: missing or incorrect overlay");
            }
            const auto click = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 32, 96, false});
            const auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!click.accepted || click.title_hit_selection_boundary || !state || !state->native_production_entry)
                throw std::runtime_error("Deuteros Production click: "
                    + click.title_hit_selection_boundary.value_or(click.error));
            const auto& entry = *state->native_production_entry;
            assert(entry.accepted && entry.eon_applied && !entry.original_execution_observed
                && entry.stop_before_address == 0x25130
                && entry.host_event_count == click.checkpoint.host_event_count
                && entry.host_event_count > third_release.checkpoint.host_event_count);
            if (click.title_initializer_eon_candidate)
                throw std::runtime_error("Deuteros Production press was also consumed by the title initializer");
            const auto memory = host.native_runtime_memory_checkpoint();
            if (!memory || !state->native_graphics_compatibility)
                throw std::runtime_error("Deuteros Production palette lacks live memory or graphics");
            if (!state->native_production_palette || !state->native_production_palette->accepted
                || state->native_production_palette->stop_before_address != 0x24c6a)
                throw std::runtime_error("Deuteros Production did not advance its live palette");
            if (!state->native_production_first_view || !state->native_production_first_view->accepted
                || state->native_production_first_view->stop_before_address != 0x24c74)
                throw std::runtime_error("Deuteros Production did not render its live first view");
            if (!state->native_production_second_view || !state->native_production_second_view->accepted
                || state->native_production_second_view->stop_before_address != 0x24c7e)
                throw std::runtime_error("Deuteros Production did not render its live second view");
            if (!state->native_production_third_view || !state->native_production_third_view->accepted
                || state->native_production_third_view->stop_before_address != 0x24ca2)
                throw std::runtime_error("Deuteros Production did not render its live third view");
            test_deuteros_amiga_production_palette(entry, *state->native_graphics_compatibility, *memory);
            test_deuteros_amiga_production_first_view(
                *state->native_production_palette, *state->native_graphics_compatibility, *memory);
            test_deuteros_amiga_production_second_view(
                *state->native_production_first_view, *state->native_graphics_compatibility, *memory);
            test_deuteros_amiga_production_third_view(
                *state->native_production_second_view, *state->native_graphics_compatibility, *memory);
            if (!state->native_production_status_prefix || !state->native_production_status_prefix->accepted)
                throw std::runtime_error("Deuteros Production did not resolve its live status prefix");
            test_deuteros_amiga_production_status_prefix(
                *state->native_production_third_view, *state->native_graphics_compatibility, *memory);
            if (state->native_production_status_prefix->boundary
                    == eon::DeuterosAmigaProductionStatusBoundaryEon::first_color
                && (!state->native_production_status_render || !state->native_production_status_render->accepted
                    || state->native_production_status_render->stop_before_address != 0x24bd4
                    || !state->native_production_status_return || !state->native_production_status_return->accepted
                    || state->native_production_status_return->stop_before_address != 0x24cda
                    || !state->native_production_status_field || !state->native_production_status_field->accepted))
                throw std::runtime_error("Deuteros Production did not render its first status glyph");
            if (state->native_production_status_field && state->native_production_status_field->table_index == 0x79
                && (!state->native_production_status_control || !state->native_production_status_control->accepted
                    || !state->native_production_status_glyph || !state->native_production_status_glyph->accepted
                    || !state->native_production_status_spacing || !state->native_production_status_spacing->accepted
                    || !state->native_production_status_position_return || !state->native_production_status_position_return->accepted
                    || state->native_production_status_position_return->stop_before_address != 0x24cec
                    || !state->native_production_status_next_field || !state->native_production_status_next_field->accepted
                    || state->native_production_status_next_field->stop_before_address != 0x24cf6
                    || state->native_production_status_spacing->glyph_count != 9))
                throw std::runtime_error("Deuteros Production did not advance its status field glyph");
            if (state->native_production_status_next_field
                && state->native_production_status_next_field->table_index == 0x101
                && state->native_production_status_next_field->stream == 0x1d790) {
                assert(state->native_production_status_known_text
                    && state->native_production_status_known_text->accepted
                    && state->native_production_status_known_text->text_key == "deuteros.amiga.production.status-unknown");
                const auto localized = host.deuteros_amiga_localized_initializer_title_surface(
                    "sv", eon::Translator::from_language("sv"));
                assert(localized && std::ranges::any_of(localized->text_overlays, [](const auto& cell) {
                    return cell.utf8 == "Okänd";
                }));
            }
            if (state->native_production_status_field
                && state->native_production_status_field->table_index == 0x100) {
                assert(state->native_production_status_known_text
                    && state->native_production_status_known_text->accepted
                    && state->native_production_status_known_text->stop_before_address == 0x24d06);
                test_deuteros_amiga_production_status_graphics_live(*state->native_graphics_compatibility, *memory);
                if (!state->native_production_status_layout)
                    throw std::runtime_error("Deuteros Production did not advance its live layout");
                test_deuteros_amiga_production_status_layout_live(*state->native_production_status_layout, *memory);
                if (!state->native_production_status_layout_graphics)
                    throw std::runtime_error("Deuteros Production did not advance its live layout graphics: "
                        + click.title_hit_selection_boundary.value_or(click.error));
                test_deuteros_amiga_production_status_layout_graphics_live(
                    *state->native_production_status_layout_graphics, *memory);
                if (!state->native_production_status_layout_return)
                    throw std::runtime_error("Deuteros Production did not advance its live layout return: "
                        + click.title_hit_selection_boundary.value_or(click.error));
                test_deuteros_amiga_production_status_layout_return_live(
                    *state->native_production_status_layout_return, *memory);
                const auto localized = host.deuteros_amiga_localized_initializer_title_surface(
                    "sv", eon::Translator::from_language("sv"));
                assert(localized && std::ranges::any_of(localized->text_overlays, [](const auto& cell) {
                    return cell.utf8 == "Tom";
                }));
                if (state->native_production_status_layout_return->branch
                    == eon::DeuterosAmigaProductionStatusLayoutBranchEon::empty)
                    assert(localized && std::ranges::any_of(localized->text_overlays, [](const auto& cell) {
                        return cell.utf8 == "Ingen";
                    }));
            }
            if (!state->native_production_status_layout_return
                || state->native_production_status_layout_return->branch
                    != eon::DeuterosAmigaProductionStatusLayoutBranchEon::empty)
                throw std::runtime_error("Deuteros Production did not reach the empty status return");
            {
                using Kind = eon::DeuterosAmigaInputDeviceEonHostEventKind;
                const auto send = [&host](Kind kind, std::uint16_t x, std::uint16_t y) {
                    const auto input = host.observe_deuteros_amiga_sdl_input_event({kind, 0,
                        static_cast<std::uint8_t>(kind == Kind::mouse_motion ? 0 : 1),
                        static_cast<std::uint16_t>(kind == Kind::mouse_button_down ? 0x4000 : 0), x, y, false});
                    if (!input.accepted || input.title_hit_selection_boundary)
                        throw std::runtime_error("Deuteros Production navigation: "
                            + input.title_hit_selection_boundary.value_or(input.error));
                };
                const auto generation = entry.generation;
                send(Kind::mouse_button_up, 32, 96);
                auto navigation = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!navigation || !navigation->native_earth_city_input_gate
                    || !navigation->native_earth_city_released_selector
                    || navigation->native_earth_city_input_gate->generation != generation)
                    throw std::runtime_error("Deuteros Production did not return to Earth City");
                send(Kind::mouse_motion, 32, 24);
                send(Kind::mouse_button_down, 32, 24);
                navigation = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!navigation || !navigation->native_callback_action_wait
                    || navigation->native_callback_action_wait->generation != generation
                    || navigation->native_callback_action_wait->phase != eon::DeuterosAmigaActionButtonPhase::waiting_release)
                    throw std::runtime_error("Deuteros Production did not open Time");
                send(Kind::mouse_button_up, 32, 24);
                for (unsigned pulse = 0; pulse < 64; ++pulse) {
                    const auto tick = host.tick_deuteros_amiga_vblank(generation);
                    if (tick.status != eon::DeuterosAmigaVblankTickStatus::tick_applied)
                        throw std::runtime_error("Deuteros Production navigation VBL: " + tick.error);
                }
                send(Kind::mouse_motion, 32, 24);
                send(Kind::mouse_button_down, 32, 24);
                send(Kind::mouse_button_up, 32, 24);
                send(Kind::mouse_motion, 32, 24);
                send(Kind::mouse_button_down, 32, 24);
                navigation = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!navigation || !navigation->native_callback_action_wait
                    || navigation->native_callback_action_wait->phase != eon::DeuterosAmigaActionButtonPhase::waiting_release)
                    throw std::runtime_error("Deuteros Production navigation did not reopen Time");
            }
            return 0;
        }
        const auto training_hover = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
            0, 0, 0, 32, 136, false});
        const auto training_state = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!training_hover.accepted || training_hover.title_hit_selection_boundary
            || !training_state || !training_state->native_earth_city_hover
            || training_state->native_earth_city_hover->selection.selector_identity != 10
            || training_state->native_earth_city_hover->selection.selector_index != 15)
            throw std::runtime_error("Deuteros Training hover: "
                + training_hover.title_hit_selection_boundary.value_or(training_hover.error));
        const auto training_translation = eon::Translator::from_language("sv");
        const auto training_surface = host.deuteros_amiga_localized_initializer_title_surface("sv", training_translation);
        assert(training_surface && !training_surface->text_overlays.empty()
            && training_surface->text_overlays.front().utf8 == training_translation.translate("Training"));
        if (training_only) {
            const auto click = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 32, 136, false});
            const auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!click.accepted || click.title_hit_selection_boundary || !state
                || !state->native_training_entry || !state->native_training_palette || !state->native_training_view
                || !state->native_training_offscreen || !state->native_training_conditional || !state->native_training_blit
                || !state->native_training_return || !state->native_training_control_text || !state->native_training_numbers
                || !state->native_training_complete || !state->native_training_mode_return || !state->native_training_input_wait)
                throw std::runtime_error("Deuteros Training click: "
                    + click.title_hit_selection_boundary.value_or(click.error));
            const auto& entry = *state->native_training_entry;
            const auto& palette = *state->native_training_palette;
            const auto& view = *state->native_training_view;
            const auto& offscreen = *state->native_training_offscreen;
            const auto& conditional = *state->native_training_conditional;
            const auto& blit = *state->native_training_blit;
            const auto& returned = *state->native_training_return;
            const auto& control = *state->native_training_control_text;
            const auto& numbers = *state->native_training_numbers;
            const auto& complete = *state->native_training_complete;
            const auto& mode_return = *state->native_training_mode_return;
            const auto& training_wait = *state->native_training_input_wait;
            assert(training_wait.eon_applied && !training_wait.original_execution_observed
                && training_wait.waiting_for_release && training_wait.stop_before_address == 0x1f3ea
                && training_wait.host_event_count == entry.host_event_count && (training_wait.input_word & 1U));
            if (mode_return.cache_updated && (!state->native_training_changed_mode_stream || !state->native_training_packed_text
                    || !state->native_training_packed_label))
                throw std::runtime_error("Deuteros Training changed mode stream: "
                    + click.title_hit_selection_boundary.value_or(click.error));
            if (state->native_training_changed_mode_stream) {
                const auto& stream = *state->native_training_changed_mode_stream;
                assert(mode_return.cache_updated && stream.accepted && stream.eon_rendered
                    && !stream.original_execution_observed && stream.generation == mode_return.generation
                    && stream.selection_sequence == mode_return.selection_sequence
                    && stream.blank_count == 18 && stream.stop_before_address == 0x1ff08);
                const auto& packed = *state->native_training_packed_text;
                const auto& label = *state->native_training_packed_label;
                assert(packed.accepted && packed.eon_rendered && !packed.original_execution_observed
                    && packed.generation == stream.generation && packed.selection_sequence == stream.selection_sequence
                    && packed.position == stream.cursor && packed.text_key == "deuteros.amiga.title.earth"
                    && packed.stop_before_address == 0x1fb9a);
                assert(label.accepted && label.eon_rendered && !label.original_execution_observed
                    && label.generation == packed.generation && label.selection_sequence == packed.selection_sequence
                    && label.position == packed.continuation_cursor && label.stop_before_address == 0x1f3e0);
                const auto localized = host.deuteros_amiga_localized_initializer_title_surface("sv", training_translation);
                assert(localized && !localized->text_overlays.empty()
                    && localized->text_overlays.front().utf8 == training_translation.translate("Earth"));
            }
            assert(mode_return.accepted && !mode_return.original_execution_observed
                && mode_return.generation == complete.generation
                && mode_return.selection_sequence == complete.selection_sequence
                && mode_return.stop_before_address == (mode_return.cache_updated ? 0x20ae2U : 0x2239eU));
            assert(complete.accepted && complete.eon_applied && !complete.original_execution_observed
                && complete.generation == numbers.generation && complete.selection_sequence == numbers.selection_sequence
                && complete.callback_pointer == 0x215b6 && complete.stop_before_address == 0x22390);
            assert(control.accepted && control.eon_applied && !control.original_execution_observed
                && control.generation == returned.generation && control.selection_sequence == returned.selection_sequence
                && (control.source == 0x1c913 || control.source == 0x1c950 || control.source == 0x1c94c)
                && control.stop_before_address == 0x24298);
            assert(returned.accepted && returned.eon_applied && !returned.original_execution_observed
                && returned.generation == blit.generation && returned.selection_sequence == blit.selection_sequence
                && returned.cursor == 0x241cc && returned.glyph_index == 0x22
                && returned.stop_before_address == 0x24292
                && (returned.cursor_words == std::array<std::uint16_t, 3>{0xfb, 0xc9, 0x29}));
            assert(conditional.accepted && conditional.eon_resolved && !conditional.original_execution_observed
                && conditional.generation == offscreen.generation
                && conditional.selection_sequence == offscreen.selection_sequence
                && conditional.stop_before_address == 0x2e55e && conditional.tail_target == 0x2d580
                && conditional.skipped_calls == 3 && (conditional.conditions == std::array<std::uint16_t, 3>{}));
            assert(blit.accepted && blit.eon_copied && !blit.original_execution_observed
                && blit.generation == offscreen.generation && blit.selection_sequence == offscreen.selection_sequence
                && blit.source == 0x256c0 && blit.destination == view.destination - 0x286U + 0xe98U
                && blit.copied_bytes == 6864 && blit.stop_before_address == 0x2d5c0);
            assert(offscreen.accepted && offscreen.eon_decoded && !offscreen.original_execution_observed
                && offscreen.generation == view.generation && offscreen.selection_sequence == view.selection_sequence
                && offscreen.source == 0x4915e && offscreen.source_read_end == 0x4a6f3
                && offscreen.source_cursor == 0x4a6f1 && offscreen.destination == 0x256c0
                && offscreen.output_bytes == 6864 && offscreen.stop_before_address == 0x2e526
                && (offscreen.packet_families == std::array<std::uint32_t, 4>{73, 28, 2, 6}));
            assert(entry.accepted && entry.eon_applied && !entry.original_execution_observed
                && entry.stop_before_address == 0x24226 && entry.return_address == 0x242de
                && palette.accepted && palette.eon_load_rgb4 && !palette.original_execution_observed
                && palette.generation == entry.generation && palette.selection_sequence == entry.selection_sequence
                && palette.stop_before_address == 0x2422c);
            assert(view.accepted && view.eon_decoded && !view.original_execution_observed
                && view.generation == entry.generation && view.selection_sequence == entry.selection_sequence
                && view.source == 0x468ea && view.source_end == 0x4915e && view.output_bytes == 22848
                && view.stop_before_address == 0x24236
                && (view.packet_families == std::array<std::uint32_t, 4>{704, 692, 6, 2}));
            const auto memory = host.native_runtime_memory_checkpoint();
            assert(memory && state->native_graphics_compatibility);
            test_deuteros_amiga_training_offscreen_replay(view, *state->native_graphics_compatibility, *memory);
            test_deuteros_amiga_training_conditional_replay(offscreen, *state->native_graphics_compatibility, *memory);
            test_deuteros_amiga_training_return_replay(blit, *state->native_graphics_compatibility, *memory);
            test_deuteros_amiga_training_control_text_replay(returned, *state->native_graphics_compatibility, *memory);
            const auto live_byte = [&memory](std::uint32_t address) {
                const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear, std::nullopt, address};
                const auto cell = std::lower_bound(memory->initialized_bytes.begin(), memory->initialized_bytes.end(),
                    location, [](const auto& item, const auto& target) { return item.location < target; });
                assert(cell != memory->initialized_bytes.end() && cell->location == location);
                return cell->value;
            };
            const auto live_long = [&live_byte](std::uint32_t address) {
                std::uint32_t value = 0;
                for (std::uint32_t i = 0; i < 4; ++i) value = (value << 8U) | live_byte(address + i);
                return value;
            };
            assert(live_byte(0x1be86) == 1 && live_byte(0x22d34) == 0
                && live_byte(0x22d35) == 1 && live_long(0x222b2) == complete.callback_pointer);
            assert(live_long(0x1be88) == mode_return.value && live_long(0x1be8c) == mode_return.detail
                && mode_return.value == (0x80000000U | live_byte(0x19d48))
                && mode_return.detail == 0xf0U + (live_byte(0x19d1a) == 0
                    ? 1U + (live_byte(0x19d48) != 0 ? 1U : 0U) : 0U));
            assert(live_long(0x1f96c) == 0x1f954 && live_long(0x1f970) == 0x1f8ec
                && live_long(0x1f974) == numbers.cursor_after
                && control.cursor == state->native_graphics_compatibility->display_base + 0x1047U);
            for (std::uint32_t i = 0; i < 3; ++i)
                assert(live_byte(0x241ceU + i * 2U) == 0
                    && live_byte(0x241cfU + i * 2U) == returned.cursor_words[i]);
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                for (std::uint32_t row = 0; row < 78; ++row)
                    for (std::uint32_t col = 0; col < 22; ++col)
                        if (!deuteros_amiga_training_number_covers(
                                blit.destination + plane * 0x1f40U + row * 0x28U + col,
                                *state->native_graphics_compatibility, numbers))
                            assert(live_byte(blit.source + plane * 0x1a40U + row * 0x38U + col)
                                == live_byte(blit.destination + plane * 0x1f40U + row * 0x28U + col));
            test_deuteros_amiga_training_view_replay(view, palette, blit, numbers,
                *state->native_graphics_compatibility, *memory);
            test_deuteros_amiga_training_numbers_live(numbers, control, *state->native_graphics_compatibility, *memory);
            test_deuteros_amiga_training_complete_replay(numbers, *state->native_graphics_compatibility, *memory);
            test_deuteros_amiga_training_mode_return_replay(complete, *state->native_graphics_compatibility, *memory);
            if (mode_return.cache_updated)
                test_deuteros_amiga_training_changed_mode_stream_replay(mode_return,
                    *state->native_graphics_compatibility, *memory);
            if (mode_return.cache_updated)
                test_deuteros_amiga_training_packed_text_replay(*state->native_training_changed_mode_stream,
                    *state->native_graphics_compatibility, *memory);
            if (mode_return.cache_updated)
                test_deuteros_amiga_training_packed_label_replay(*state->native_training_packed_text,
                    *state->native_graphics_compatibility, *memory);
            if (mode_return.cache_updated)
                test_deuteros_amiga_training_input_wait_replay(*state->native_training_packed_label,
                    entry, *memory);
            std::vector<std::uint8_t> pixels;
            pixels.reserve(offscreen.output_bytes);
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                for (std::uint32_t row = 0; row < 78; ++row)
                    for (std::uint32_t col = 0; col < 22; ++col) {
                        const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear,
                            std::nullopt, offscreen.destination + plane * 0x1a40U + row * 0x38U + col};
                        const auto cell = std::lower_bound(memory->initialized_bytes.begin(),
                            memory->initialized_bytes.end(), location,
                            [](const auto& item, const auto& target) { return item.location < target; });
                        assert(cell != memory->initialized_bytes.end() && cell->location == location);
                        pixels.push_back(cell->value);
                    }
            assert(eon::to_hex(eon::sha256(pixels)) == "aeef15824609e36e62b3f82c7eb7addc1afb43e17a47c18fa835ca78e3ad6c3a");
            const auto surface = host.deuteros_amiga_title_planar_surface();
            const auto boundary = host.deuteros_amiga_title_stage_boundary();
            assert(surface && boundary);
            std::array<std::uint8_t, 32> words{};
            for (std::size_t i = 0; i < 16; ++i) {
                const auto color = boundary->graphics_setup_palette[i];
                const auto word = i < palette.rgb4.size() ? palette.rgb4[i]
                    : static_cast<std::uint16_t>(((color.red / 17U) & 15U) << 8U
                        | ((color.green / 17U) & 15U) << 4U | ((color.blue / 17U) & 15U));
                words[2U * i] = static_cast<std::uint8_t>(word >> 8U);
                words[2U * i + 1U] = static_cast<std::uint8_t>(word);
            }
            assert(surface->palette_rgb4_sha256 == eon::to_hex(eon::sha256(words)));
            const auto release = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                0, 1, 0, 32, 136, false});
            const auto resumed = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!release.accepted || release.title_hit_selection_boundary || !resumed || !resumed->native_training_input_wait)
                throw std::runtime_error("Deuteros Training release: "
                    + release.title_hit_selection_boundary.value_or(release.error));
            const auto& input = *resumed->native_training_input_wait;
            assert(!input.waiting_for_release && input.host_event_count > training_wait.host_event_count);
            assert(input.selector_resumed && input.stop_before_address == 0x223f0);
            if (!live_byte(0x1ffd8)) {
                assert(resumed->native_training_graphics_return && resumed->native_training_graphics_return->accepted
                    && resumed->native_training_graphics_return->eon_sprite_updated
                    && !resumed->native_training_graphics_return->original_graphics_return_observed);
            }
            if (slot_six_only) {
                const auto hover = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                    0, 0, 0, 238, 130, false});
                const auto selected = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!hover.accepted || hover.title_hit_selection_boundary || !selected
                    || !selected->native_training_control_selection || !selected->native_training_control_highlight)
                    throw std::runtime_error("Training slot six hover: "
                        + hover.title_hit_selection_boundary.value_or(hover.error));
                const auto memory = host.native_runtime_memory_checkpoint();
                assert(memory && selected->native_graphics_compatibility);
                const auto click = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                    0, 1, 0x4000, 238, 130, false});
                const auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!click.accepted || click.title_hit_selection_boundary || !state
                    || !state->native_training_control_dispatch || !state->native_training_slot_six
                    || !state->native_training_slot_six_palette || !state->native_graphics_compatibility)
                    throw std::runtime_error("Training slot six click: "
                        + click.title_hit_selection_boundary.value_or(click.error));
                assert(state->native_training_slot_six_palette->rgb4.size() == 5
                    && state->native_training_slot_six_palette->host_event_count == click.checkpoint.host_event_count);
                const auto clicked_memory = host.native_runtime_memory_checkpoint();
                assert(clicked_memory);
                eon::NativeRuntimeMemory live_fixture;
                eon::NativeRuntimeEffectBatch live_seed{"training-slot-six-live-result", true, {}};
                for (const auto& cell : clicked_memory->initialized_bytes)
                    live_seed.effects.push_back({live_seed.effects.size() + 1U, cell.location,
                        eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, cell.value});
                assert(live_fixture.apply(live_seed).accepted);
                eon::test::check_deuteros_amiga_training_slot_six_live(*state->native_training_control_dispatch,
                    *state->native_training_slot_six, *state->native_training_slot_six_palette,
                    *state->native_graphics_compatibility, live_fixture);
                assert(state->native_training_slot_six_return && state->native_training_slot_six_return->accepted
                    && state->native_training_slot_six_return->host_event_count == click.checkpoint.host_event_count);
                eon::test::check_deuteros_amiga_training_slot_six_return(*state->native_training_slot_six,
                    *state->native_training_slot_six_palette, *state->native_graphics_compatibility, live_fixture);
                const auto surface = host.deuteros_amiga_title_planar_surface();
                const auto boundary = host.deuteros_amiga_title_stage_boundary();
                assert(surface && boundary && state->native_training_palette);
                std::array<std::uint8_t, 32> words{};
                for (std::size_t i = 0; i < 16; ++i) {
                    const auto color = boundary->graphics_setup_palette[i];
                    auto word = static_cast<std::uint16_t>(((color.red / 17U) & 15U) << 8U
                        | ((color.green / 17U) & 15U) << 4U | ((color.blue / 17U) & 15U));
                    if (i < state->native_training_palette->rgb4.size()) word = state->native_training_palette->rgb4[i];
                    if (i < state->native_training_slot_six_palette->rgb4.size())
                        word = state->native_training_slot_six_palette->rgb4[i];
                    words[2U * i] = static_cast<std::uint8_t>(word >> 8U);
                    words[2U * i + 1U] = static_cast<std::uint8_t>(word);
                }
                assert(surface->palette_rgb4_sha256 == eon::to_hex(eon::sha256(words)));
                eon::NativeRuntimeMemory fixture;
                eon::NativeRuntimeEffectBatch seed{"training-slot-six-live-fixture", true, {}};
                for (const auto& cell : memory->initialized_bytes)
                    seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                        eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, cell.value});
                assert(fixture.apply(seed).accepted);
                assert(eon::resolve_deuteros_amiga_training_slot_six(fixture, 238, 130));
                assert(!eon::resolve_deuteros_amiga_training_slot_six(fixture, 246, 130));
                assert(!eon::resolve_deuteros_amiga_training_slot_six(fixture, 238, 133));
                return 0;
            }
            const eon::DeuterosAmigaInputDeviceEonHostEvent move_to_city{
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion, 0, 0, 0, 32, 72, false};
            const auto city = host.observe_deuteros_amiga_sdl_input_event(move_to_city);
            if (!city.accepted || city.title_hit_selection_boundary || !city.title_hit_selection
                || city.title_hit_selection->selector_identity != 4)
                throw std::runtime_error("Deuteros Training to Earth City hover: "
                    + city.title_hit_selection_boundary.value_or(city.error));
            const auto same_city = host.observe_deuteros_amiga_sdl_input_event(move_to_city);
            const auto selected_city = host.deuteros_amiga_title_dependency_chain_checkpoint();
            assert(same_city.accepted && same_city.title_hit_selection && !same_city.title_hit_selection->selector_changed
                && selected_city && selected_city->native_callback_selector_return
                && selected_city->native_callback_selector_return->eon_applied);
            const auto recruit_hover = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 310, 128, false});
            const auto recruit = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!recruit_hover.accepted || recruit_hover.title_hit_selection_boundary || !recruit
                || !recruit->native_training_control_selection || !recruit->native_training_control_highlight)
                throw std::runtime_error("Deuteros Training recruit hover: "
                    + recruit_hover.title_hit_selection_boundary.value_or(recruit_hover.error));
            assert(recruit->native_training_control_selection->hit.index == 24
                && recruit->native_training_control_highlight->source_offset == 90577
                && recruit->native_training_control_highlight->glyph_count == 6);
            const auto localized_recruit = host.deuteros_amiga_localized_initializer_title_surface("en", eon::Translator{});
            assert(localized_recruit && !localized_recruit->text_overlays.empty());
            const auto recruit_memory = host.native_runtime_memory_checkpoint();
            assert(recruit_memory && recruit->native_graphics_compatibility);
            {
                eon::NativeRuntimeMemory fixture;
                eon::NativeRuntimeEffectBatch seed{"training-highlight-reuse-fixture", true, {}};
                for (const auto& cell : recruit_memory->initialized_bytes)
                    seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                        eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, cell.value});
                assert(fixture.apply(seed).accepted);
                eon::test::check_deuteros_amiga_training_highlight_reuse(
                    *recruit->native_training_control_selection, *recruit->native_training_control_highlight,
                    *recruit->native_graphics_compatibility, fixture);
            }
            const auto repeated_recruit = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 310, 128, false});
            if (!repeated_recruit.accepted || repeated_recruit.title_hit_selection_boundary)
                throw std::runtime_error("Deuteros Training repeated recruit hover: "
                    + repeated_recruit.title_hit_selection_boundary.value_or(repeated_recruit.error));
            const auto away_from_recruit = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 310, 199, false});
            assert(away_from_recruit.accepted);
            const auto returned_to_recruit = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 310, 128, false});
            const auto returned_recruit = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!returned_to_recruit.accepted || returned_to_recruit.title_hit_selection_boundary
                || !returned_recruit || !returned_recruit->native_training_control_highlight)
                throw std::runtime_error("Deuteros Training recruit re-entry: "
                    + returned_to_recruit.title_hit_selection_boundary.value_or(returned_to_recruit.error));
            const auto recruit_click = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 310, 128, false});
            const auto adjusted = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!recruit_click.accepted || recruit_click.title_hit_selection_boundary || !adjusted
                || !adjusted->native_training_control_dispatch || !adjusted->native_training_adjustment
                || !adjusted->native_training_adjustment_redraw)
                throw std::runtime_error("Deuteros Training recruit click: "
                    + recruit_click.title_hit_selection_boundary.value_or(recruit_click.error));
            const auto& change = *adjusted->native_training_adjustment;
            assert(change.accepted && change.eon_applied && !change.original_execution_observed
                && change.changed && change.stop_before_address == 0x2423c
                && change.value_after == change.value_before + 1U
                && change.resource_after == change.resource_before - 1U);
            const auto& redraw = *adjusted->native_training_adjustment_redraw;
            assert(redraw.accepted && redraw.eon_rendered && !redraw.original_execution_observed
                && redraw.generation == change.generation && redraw.host_event_count == change.host_event_count
                && redraw.values[0] == change.resource_after && redraw.values[1] == change.value_after
                && redraw.cursor_after == adjusted->native_training_numbers->positions[3] + 3U
                && redraw.stop_before_address == 0x242ca);
            const auto redraw_memory = host.native_runtime_memory_checkpoint();
            assert(redraw_memory);
            {
                // Private synthetic gate blocks the adjustment. The button
                // checkpoint is reconstructed from the live click receipt.
                eon::NativeRuntimeMemory fixture;
                eon::NativeRuntimeEffectBatch seed{"training-no-change-fixture", true, {}};
                for (const auto& cell : redraw_memory->initialized_bytes)
                    seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                        eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, cell.value});
                assert(fixture.apply(seed).accepted);
                assert(fixture.apply({"training-no-change-gate", true, {{1,
                    {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d64},
                    eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
                assert(adjusted->native_training_control_selection);
                const auto& selection = *adjusted->native_training_control_selection;
                eon::DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
                button.generation = selection.generation;
                button.host_event_count = change.host_event_count;
                button.pointer_x = selection.mouse_x;
                button.pointer_y = selection.mouse_y;
                button.input_word = 1;
                button.stop_before_address = 0x22354;
                button.eon_applied = true;
                const auto blocked = eon::advance_deuteros_amiga_training_adjustment(selection,
                    button, adjusted->native_training_control_dispatch->dispatch, fixture);
                assert(blocked.accepted && !blocked.changed);
                eon::test::check_deuteros_amiga_training_no_change_return(blocked, selection, fixture);
                const auto returned = eon::advance_deuteros_amiga_training_no_change_return(blocked, selection, fixture);
                assert(returned.accepted);
                // The artificial blocking word is not part of the mode cache.
                eon::test::check_deuteros_amiga_training_no_change_mode(returned, selection,
                    *adjusted->native_graphics_compatibility, fixture);
                const auto first_mode = eon::advance_deuteros_amiga_training_no_change_mode(returned, selection,
                    *adjusted->native_graphics_compatibility, fixture);
                assert(first_mode.accepted);
                const auto mode = eon::advance_deuteros_amiga_training_no_change_mode(returned, selection,
                    *adjusted->native_graphics_compatibility, fixture);
                assert(mode.accepted && !mode.cache_updated);
                eon::test::check_deuteros_amiga_training_no_change_input(mode, returned, fixture);
            }
            const auto byte = [&](std::uint32_t address) {
                const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear, std::nullopt, address};
                const auto cell = std::lower_bound(redraw_memory->initialized_bytes.begin(),
                    redraw_memory->initialized_bytes.end(), location,
                    [](const auto& item, const auto& target) { return item.location < target; });
                assert(cell != redraw_memory->initialized_bytes.end() && cell->location == location);
                return cell->value;
            };
            constexpr std::array<unsigned, 4> colors{15, 12, 8, 13};
            for (unsigned field = 0; field < 4; ++field) {
                const unsigned count = field == 0 ? 4 : 3;
                auto value = redraw.values[field];
                std::array<std::uint8_t, 4> glyphs{' ', ' ', ' ', ' '};
                for (unsigned n = count; n > 0; --n) {
                    glyphs[n - 1] = static_cast<std::uint8_t>('0' + value % 10);
                    value /= 10;
                    if (!value) break;
                }
                for (unsigned col = 0; col < count; ++col)
                    for (unsigned row = 0; row < 8; ++row)
                        for (unsigned plane = 0; plane < 4; ++plane) {
                            const auto bits = byte(0x1f46e + (glyphs[col] - 0x20U) * 8U + row);
                            const auto bg = byte(0x1f8ed + plane * 2U);
                            const auto fg = byte(0x1f8ed + colors[field] * 8U + plane * 2U);
                            const auto expected = static_cast<std::uint8_t>((bg & ~bits) | (fg & bits));
                            assert(byte(redraw.positions[field] + col + row * 0x28U + plane * 0x1f40U) == expected);
                        }
            }
            bool repeated = false, clock_advanced = false;
            for (unsigned pulse = 0; pulse < 52; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(change.generation);
                if (tick.status != eon::DeuterosAmigaVblankTickStatus::tick_applied
                    || !tick.title_button_timer_applied)
                    throw std::runtime_error("Deuteros Training held VBL: " + tick.error);
                clock_advanced |= tick.title_clock_prefix_applied;
                if (tick.title_training_repeat_applied) { repeated = true; break; }
            }
            assert(repeated && clock_advanced);
            const auto held = host.deuteros_amiga_title_dependency_chain_checkpoint();
            assert(held && held->native_training_held_repeat && held->native_training_adjustment_redraw
                && held->native_training_held_repeat->accepted
                && held->native_training_adjustment_redraw->repeat_pulse > 0
                && held->native_training_held_repeat->adjustment.host_event_count == change.host_event_count
                && held->native_training_held_repeat->adjustment.value_after == change.value_after + 1U);
            const eon::DeuterosAmigaInputDeviceEonHostEvent release_event{
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                0, 1, 0, 310, 128, false};
            const auto held_release = host.observe_deuteros_amiga_sdl_input_event(release_event);
            assert(held_release.accepted);
            {
                // The public chain exposes the selection, dispatch and redraw.
                // Reconstruct only the button-prefix receipt from the admitted
                // click; the release and memory below come from the live host.
                const auto released_memory = host.native_runtime_memory_checkpoint();
                assert(released_memory && held->native_graphics_compatibility);
                eon::NativeRuntimeMemory fixture;
                eon::NativeRuntimeEffectBatch seed{"training-live-release-fixture", true, {}};
                for (const auto& cell : released_memory->initialized_bytes)
                    seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                        eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, cell.value});
                assert(fixture.apply(seed).accepted);
                const auto& selection = *adjusted->native_training_control_selection;
                eon::DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
                button.generation = selection.generation;
                button.host_event_count = change.host_event_count;
                button.pointer_x = selection.mouse_x;
                button.pointer_y = selection.mouse_y;
                button.input_word = 1;
                button.stop_before_address = 0x22354;
                button.eon_applied = true;
                const auto& dispatch = adjusted->native_training_control_dispatch->dispatch;
                const auto& last_redraw = *held->native_training_adjustment_redraw;
                eon::test::check_deuteros_amiga_training_adjustment_release(selection, button, dispatch,
                    last_redraw, release_event, held_release, fixture);
                const auto receipt = eon::advance_deuteros_amiga_training_adjustment_release(selection, button,
                    dispatch, last_redraw, release_event, held_release, fixture);
                eon::test::check_deuteros_amiga_training_adjustment_resume(receipt,
                    *held->native_graphics_compatibility, fixture);
                // Replay the dispatcher on the private post-release memory.
                // The live host has already handled the same release.
                const auto mode = eon::advance_deuteros_amiga_training_adjustment_resume(receipt,
                    *held->native_graphics_compatibility, fixture);
                assert(mode.accepted);
                eon::test::check_deuteros_amiga_training_adjustment_continuation(receipt, mode,
                    *held->native_graphics_compatibility, fixture);
            }
            for (unsigned pulse = 0; pulse < 30; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(change.generation);
                assert(tick.status == eon::DeuterosAmigaVblankTickStatus::tick_applied
                    && tick.title_button_timer_applied && !tick.title_training_repeat_applied);
            }
            return 0;
        }
        if (research_only) {
            const auto hover = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 64, 136, false});
            const auto selected = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!hover.accepted || hover.title_hit_selection_boundary || !selected
                || !selected->native_earth_city_hover
                || selected->native_earth_city_hover->selection.selector_identity != 12
                || selected->native_earth_city_hover->selection.selector_index != 16)
                throw std::runtime_error("Deuteros Research hover: "
                    + hover.title_hit_selection_boundary.value_or(hover.error));
            if (selected->native_earth_city_hover->selection.selector_changed
                && (!selected->native_callback_hover_highlight || !selected->native_graphics_compatibility))
                throw std::runtime_error("Deuteros Research hover fixture: missing highlight or graphics");
            if (selected->native_callback_hover_highlight && selected->native_graphics_compatibility) {
                const auto& actual = *selected->native_earth_city_hover;
                const auto& highlight = *selected->native_callback_hover_highlight;
                if (highlight.selection_sequence == actual.selection.sequence) {
                    // Replay the real selected label into an isolated copy.
                    // The live coordinator has already advanced its text cursor.
                    const auto snapshot = host.native_runtime_memory_checkpoint();
                    assert(snapshot);
                    eon::NativeRuntimeMemory fixture;
                    eon::NativeRuntimeEffectBatch seed{"research-hover-loop-fixture", true, {}};
                    const auto within = [](std::uint64_t address, std::uint32_t start, std::uint32_t size) {
                        return address >= start && address - start < size;
                    };
                    for (const auto& cell : snapshot->initialized_bytes) {
                        if (cell.location.address_space != eon::NativeRuntimeAddressSpace::linear) continue;
                        const auto address = cell.location.offset;
                        if (!(within(address, selected->native_graphics_compatibility->display_base, 0x7d00)
                            || within(address, 0x1f168, 4) || within(address, 0x1c482, 0x480)
                            || within(address, 0x1f46e, 0x2f8) || within(address, 0x1f8ec, 0x420)
                            || within(address, 0x1ffc8, 0x18) || within(address, 0x20290, 2)
                            || within(address, 0x22292, 0x10) || within(address, 0x222be, 1)
                            || within(address, 0x2248c, 0x14) || within(address, 0x40410, 6)
                            || within(address, 0x40574, 0x100) || within(address, 0x23e4e, 14)
                            || within(address, 0x22bb4, 0x22) || within(address, 0x1bf36, 1)
                            || within(address, 0x22d34, 2) || within(address, 0x1eed6, 2)
                            || within(address, 0x1f238, 0x22))) continue;
                        seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, cell.value});
                    }
                    assert(fixture.apply(seed).accepted);
                    assert(fixture.apply({"research-hover-loop-rewind-cursor", true, {{1,
                        {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
                        eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian,
                        highlight.cursor}}}).accepted);
                    const auto rendered = eon::advance_deuteros_amiga_department_hover_text(highlight,
                        actual.selection, *selected->native_graphics_compatibility, fixture);
                    if (!rendered.accepted) throw std::runtime_error("Deuteros Research hover fixture: " + rendered.error);
                    eon::test::check_deuteros_amiga_research_pause_return(fixture);
                    eon::DeuterosAmigaResearchSelectorEon receipt;
                    receipt.accepted = true; receipt.generation = actual.generation;
                    receipt.host_event_count = actual.host_event_count; receipt.selection = actual.selection;
                    if (eon::deuteros_action_button_detail::read(fixture, 0x20291, 1) == 0
                        && eon::deuteros_action_button_detail::read(fixture, 0x20290, 1) == 0)
                        eon::test::check_deuteros_amiga_research_hover_loop(receipt, rendered.checkpoint, fixture);
                }
            }
            const auto click = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 64, 136, false});
            const auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!click.accepted || click.title_hit_selection_boundary || !state || !state->native_research_click
                || !state->native_research_entry || !state->native_research_palette
                || !state->native_research_first_view || !state->native_research_second_view
                || !state->native_research_third_view || !state->native_research_fourth_view
                || !state->native_research_buffer_blit || !state->native_research_status_prefix
                || !state->native_research_status_render || !state->native_research_status_return
                || !state->native_graphics_compatibility)
                throw std::runtime_error("Deuteros Research click: "
                    + click.title_hit_selection_boundary.value_or(click.error));
            const auto& result = *state->native_research_click;
            const auto& entry = *state->native_research_entry;
            const auto& palette = *state->native_research_palette;
            const auto& view = *state->native_research_first_view;
            const auto& second = *state->native_research_second_view;
            const auto& third = *state->native_research_third_view;
            const auto& fourth = *state->native_research_fourth_view;
            const auto& buffer_blit = *state->native_research_buffer_blit;
            const auto& status_prefix = *state->native_research_status_prefix;
            const auto& status_render = *state->native_research_status_render;
            const auto& status_return = *state->native_research_status_return;
            if (!state->native_research_status_none || !state->native_research_after_none
                || state->native_research_after_none->path != eon::DeuterosResearchAfterNonePath::return_to_caller
                || !state->native_research_action_return || !state->native_research_input_wait
                || !state->native_research_input_wait->accepted
                || !state->native_research_input_wait->waiting_for_release
                || state->native_research_input_wait->stop_before_address != 0x1f3ea)
                throw std::runtime_error("Deuteros Research initial None path did not reach the input wait: "
                    + click.title_hit_selection_boundary.value_or("missing or different continuation"));
            assert(state->native_research_action_return->accepted
                && state->native_research_action_return->stop_before_address == 0x2239e
                && state->native_research_input_wait->host_event_count == click.checkpoint.host_event_count);
            const auto changed_display_fixture = host.native_runtime_memory_checkpoint();
            assert(changed_display_fixture);
            eon::test::check_deuteros_amiga_research_changed_display(*state->native_research_action_return,
                entry, *state->native_graphics_compatibility, *changed_display_fixture);
            if (state->native_research_marker_suffix_text) {
                if (!state->native_research_action_return)
                    throw std::runtime_error("Deuteros Research action return: "
                        + click.title_hit_selection_boundary.value_or("missing receipt"));
                const auto& action_return = *state->native_research_action_return;
                assert(action_return.accepted && !action_return.original_execution_observed
                    && action_return.generation == entry.generation
                    && action_return.selection_sequence == entry.selection_sequence
                    && action_return.host_event_count == entry.host_event_count);
                assert(action_return.stop_before_address == 0x223aa
                    || action_return.stop_before_address == 0x20ae2
                    || action_return.stop_before_address == 0x2239e);
                if (action_return.stop_before_address == 0x2239e)
                    assert(state->native_research_input_wait && state->native_research_input_wait->accepted);
            }
            assert(status_return.accepted && status_return.eon_resolved
                && !status_return.original_execution_observed
                && status_return.generation == status_prefix.generation
                && status_return.selection_sequence == status_prefix.selection_sequence
                && status_return.rendered_bars > 0 && status_return.rendered_bars <= 16
                && status_return.stop_before_address == (status_return.selected_record ? 0x252b8U : 0x252c6U));
            if (status_return.selected_record) {
                assert(state->native_research_status_blit);
                assert(!state->native_research_status_zero_return && !state->native_research_status_none);
                const auto& status_blit = *state->native_research_status_blit;
                assert(status_blit.accepted && status_blit.eon_copied && !status_blit.original_execution_observed
                    && status_blit.generation == status_return.generation
                    && status_blit.selection_sequence == status_return.selection_sequence
                    && status_blit.selected_record == status_return.selected_record
                    && status_blit.source == 0x256c0 && status_blit.destination == buffer_blit.destination
                    && status_blit.copied_bytes == 0x3640 && status_blit.stop_before_address == 0x252c2);
                assert(state->native_research_status_marker);
                const auto& marker = *state->native_research_status_marker;
                assert(marker.accepted && marker.eon_applied && marker.record == status_blit.selected_record
                    && marker.generation == status_blit.generation
                    && marker.selection_sequence == status_blit.selection_sequence
                    && marker.stop_before_address == 0x1fa08);
            } else {
                assert(!state->native_research_status_blit && !state->native_research_status_marker);
                assert(state->native_research_status_zero_return && state->native_research_status_none);
                const auto& zero = *state->native_research_status_zero_return;
                const auto& none = *state->native_research_status_none;
                assert(zero.accepted && zero.eon_applied && zero.stop_before_address == 0x2532e
                    && none.accepted && none.generation == status_return.generation
                    && none.selection_sequence == status_return.selection_sequence
                    && none.position == zero.cursor && none.cursor_after == zero.cursor + none.source_size);
            }
            assert(status_render.accepted && status_render.eon_rendered
                && !status_render.original_execution_observed
                && status_render.generation == status_prefix.generation
                && status_render.selection_sequence == status_prefix.selection_sequence
                && status_render.stop_before_address == (status_prefix.stop_before_address == 0x251d0
                    ? 0x251deU : 0x25222U));
            assert(status_prefix.accepted && status_prefix.eon_resolved
                && !status_prefix.original_execution_observed
                && status_prefix.generation == buffer_blit.generation
                && status_prefix.selection_sequence == buffer_blit.selection_sequence
                && status_prefix.status_pointer == 0x19dfc
                && (status_prefix.stop_before_address == 0x251d0
                    || status_prefix.stop_before_address == 0x25214)
                && (status_prefix.color_command == 10 || status_prefix.color_command == 12
                    || status_prefix.color_command == 14));
            assert(result.accepted && result.button.eon_applied
                && result.dispatch.selector_index == 16 && result.dispatch.selector_identity == 12
                && result.dispatch.selected_row_address == 0x3f912
                && result.target.target == 0x255c0 && result.target.return_address == 0x22390
                && !result.dispatch.original_action_call_executed && !result.target.original_execution_observed);
            assert(entry.accepted && entry.row_address == 0x3f99e && entry.stop_before_address == 0x255ca
                && entry.return_address == 0x22390 && entry.flags_after == (result.dispatch.flags_after | 3U)
                && !entry.original_execution_observed);
            assert(palette.accepted && palette.eon_load_rgb4 && !palette.original_execution_observed
                && palette.stop_before_address == 0x2524e && palette.generation == entry.generation
                && palette.rgb4 == (std::array<std::uint16_t, 8>{0, 0x9a7, 0x785, 0x563, 0x330, 0, 0x24, 0x46}));
            assert(view.accepted && view.eon_decoded && !view.original_execution_observed
                && view.generation == entry.generation && view.source == 0x53852
                && view.source_end == 0x5580c && view.output_bytes == 22848
                && view.destination == state->native_graphics_compatibility->display_base + 0x286
                && view.stop_before_address == 0x25254
                && view.packet_families == (std::array<std::uint32_t, 4>{609, 618, 4, 9}));
            assert(second.accepted && second.eon_decoded && !second.original_execution_observed
                && second.generation == view.generation && second.source == 0x52f08
                && second.source_end == 0x53851 && second.output_bytes == 3192
                && second.destination == state->native_graphics_compatibility->display_base + 0x3e2
                && second.stop_before_address == 0x2525e
                && second.packet_families == (std::array<std::uint32_t, 4>{27, 13, 1, 0}));
            assert(third.accepted && third.eon_decoded && !third.original_execution_observed
                && third.generation == view.generation && third.source == 0x76f3c
                && third.source_end == 0x7709f && third.output_bytes == 384
                && third.destination == state->native_graphics_compatibility->display_base + 0x17ee
                && third.stop_before_address == 0x25268
                && third.packet_families == (std::array<std::uint32_t, 4>{7, 5, 0, 0}));
            assert(fourth.accepted && fourth.eon_decoded && !fourth.original_execution_observed
                && fourth.generation == view.generation && fourth.source == 0x78d5c
                && fourth.source_end == 0x7926d && fourth.output_bytes == 7680
                && fourth.destination == state->native_graphics_compatibility->display_base + 0xa90
                && fourth.stop_before_address == 0x25272
                && fourth.packet_families == (std::array<std::uint32_t, 4>{72, 75, 1, 95}));
            assert(buffer_blit.accepted && buffer_blit.eon_copied && !buffer_blit.original_execution_observed
                && buffer_blit.generation == view.generation && buffer_blit.source == 0x256c0
                && buffer_blit.destination == state->native_graphics_compatibility->display_base + 0x3c6
                && buffer_blit.copied_bytes == 28U * 124U * 4U && buffer_blit.stop_before_address == 0x25298);
            const auto live_memory = host.native_runtime_memory_checkpoint();
            assert(live_memory);
            {
                // Recreate the owned cells used by the status service chain,
                // including both localized control and text destinations.
                // The live coordinator and its replay history stay untouched.
                eon::NativeRuntimeMemory fixture;
                eon::NativeRuntimeEffectBatch seed{"research-status-test-fixture", true, {}};
                const auto in_range = [](std::uint64_t address, std::uint32_t start, std::uint32_t size) {
                    return address >= start && address - start < size;
                };
                const auto base = state->native_graphics_compatibility->display_base;
                for (const auto& cell : live_memory->initialized_bytes) {
                    if (cell.location.address_space != eon::NativeRuntimeAddressSpace::linear) continue;
                    const auto address = cell.location.offset;
                    if (!in_range(address, base, 0x7d00) && !in_range(address, 0x1f168, 4)
                        && !in_range(address, 0x253ac, 2) && !in_range(address, 0x255ca, 0x28)
                        && !in_range(address, 0x2238e, 0x34) && !in_range(address, 0x20aa6, 0x16)
                        && !in_range(address, 0x20abc, 0x64) && !in_range(address, 0x20b20, 0x40)
                        && !in_range(address, 0x1be86, 0x0e) && !in_range(address, 0x22d34, 2)
                        && !in_range(address, 0x222b2, 4) && !in_range(address, 0x222be, 1)
                        && !in_range(address, 0x19d48, 1) && !in_range(address, 0x19d1a, 1)
                        && !in_range(address, 0x1ffd4, 6) && !in_range(address, 0x1ee16, 1)
                        && !in_range(address, 0x1f3e0, 0x18) && !in_range(address, 0x2022a, 0x18)
                        && !in_range(address, 0x19d24, 4) && !in_range(address, 0x19dfc, 4)
                        && !in_range(address, 0x19dff, 1) && !in_range(address, 0x19e01, 1)
                        && !in_range(address, 0x12fec, 4) && !in_range(address, 0x256c0, 0x3640)
                        && !in_range(address, 0x2d9d8, 8) && !in_range(address, 0x2da4c, 0x56)
                        && !in_range(address, 0x19e54, 0x3a0) && !in_range(address, 0x202b8, 1)
                        && !in_range(address, 0x25178, 0xc8) && !in_range(address, 0x25298, 0x2e)
                        && !in_range(address, 0x252c2, 0x48) && !in_range(address, 0x2532c, 0x48)
                        && !in_range(address, 0x253ae, 0x10) && !in_range(address, 0x254f8, 0x46)
                        && !in_range(address, 0x1c516, 2) && !in_range(address, 0x1c56c, 2)
                        && !in_range(address, 0x1c582, 2) && !in_range(address, 0x1c5da, 2)
                        && !in_range(address, 0x1c5ba, 2) && !in_range(address, 0x1cfba, 37)
                        && !in_range(address, 0x1d0ae, 39) && !in_range(address, 0x25374, 0x10)
                        && !in_range(address, 0x1cfdf, 12) && !in_range(address, 0x1d0d5, 18)
                        && !in_range(address, 0x25384, 0x2a) && !in_range(address, 0x1fe54, 0x8a)
                        && !in_range(address, 0x1ce7f, 3) && !in_range(address, 0x1cf52, 3)
                        && !in_range(address, 0x1cab0, 8) && !in_range(address, 0x1caf3, 6)
                        && !in_range(address, 0x1cd88, 8) && !in_range(address, 0x1cd90, 2)
                        && !in_range(address, 0x1f46e, 0x2f8) && !in_range(address, 0x1f8ec, 0x420)
                        && !in_range(address, 0x1fc9c, 0x6e) && !in_range(address, 0x20a8c, 0x1a))
                        continue;
                    seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                        eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, cell.value});
                }
                assert(fixture.apply(seed).accepted);
                eon::test::check_deuteros_amiga_research_status_prefix(buffer_blit,
                    *state->native_graphics_compatibility, fixture);
                eon::test::check_deuteros_amiga_research_status_render(status_prefix,
                    *state->native_graphics_compatibility, fixture);
                eon::test::check_deuteros_amiga_research_status_return(buffer_blit,
                    *state->native_graphics_compatibility, fixture);
                eon::test::check_deuteros_amiga_research_status_blit(buffer_blit,
                    *state->native_graphics_compatibility, fixture);
                if (state->native_research_marker_suffix_text) {
                    eon::test::check_deuteros_amiga_research_action_return(
                        *state->native_research_marker_suffix_text, entry,
                        *state->native_graphics_compatibility, fixture);
                }
            }
            const auto byte_at = [&live_memory](std::uint32_t address) {
                const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear, std::nullopt, address};
                const auto& cells = live_memory->initialized_bytes;
                const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                    [](const auto& cell, const auto& key) { return cell.location < key; });
                assert(found != cells.end() && found->location == location);
                return found->value;
            };
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                for (std::uint32_t row = 0; row < 124; ++row)
                    for (std::uint32_t col = 0; col < 28; ++col)
                        assert(byte_at(buffer_blit.source + plane * 124U * 28U + row * 28U + col)
                            == byte_at(buffer_blit.destination + plane * 0x1f40U + row * 0x28U + col));
            const auto surface = host.deuteros_amiga_title_planar_surface();
            assert(surface);
            // Reconstruct the four source planes from the visible rectangle.
            // This also checks that the decoded view reaches presentation.
            std::vector<std::uint8_t> visible_planes;
            for (unsigned plane = 0; plane < 4; ++plane)
                for (unsigned y = 16; y < 184; ++y)
                    for (unsigned column = 0; column < 34; ++column) {
                        std::uint8_t value = 0;
                        for (unsigned bit = 0; bit < 8; ++bit) {
                            const auto pixel = y * 320U + 48U + column * 8U + bit;
                            assert(surface->valid_pixels[pixel]);
                            const auto color = surface->color_indices[pixel];
                            value |= static_cast<std::uint8_t>(((color >> plane) & 1U) << (7U - bit));
                            const auto rgb = color < palette.rgb4.size() ? palette.rgb4[color] : 0U;
                            if (color < palette.rgb4.size()) {
                                assert(surface->rgba[4U * pixel] == ((rgb >> 8U) & 15U) * 17U);
                                assert(surface->rgba[4U * pixel + 1U] == ((rgb >> 4U) & 15U) * 17U);
                                assert(surface->rgba[4U * pixel + 2U] == (rgb & 15U) * 17U);
                            }
                        }
                        visible_planes.push_back(value);
                    }
            std::size_t visible_index = 0;
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                for (std::uint32_t row = 0; row < 168; ++row)
                    for (std::uint32_t col = 0; col < 34; ++col)
                        assert(visible_planes[visible_index++] == byte_at(view.destination
                            + plane * 0x1f40U + row * 0x28U + col));
            if (state->native_research_input_wait && state->native_research_input_wait->waiting_for_release) {
                const auto checkpoint_byte = [](const auto& checkpoint, std::uint32_t address) {
                    const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear, std::nullopt, address};
                    const auto& cells = checkpoint.initialized_bytes;
                    const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                        [](const auto& cell, const auto& key) { return cell.location < key; });
                    if (found == cells.end() || found->location != location)
                        throw std::runtime_error("Deuteros Research input graphics byte is unowned");
                    return found->value;
                };
                // $255d6 selects display mode 1; $255de's action mode 5
                // occupies a different word.
                assert(checkpoint_byte(*live_memory, 0x1be86) == 1);
                const auto sprite_before_release = checkpoint_byte(*live_memory, 0x1ffd8);
                const auto release = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                    0, 1, 0, 64, 136, false});
                const auto resumed = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!release.accepted || release.title_hit_selection_boundary || !resumed || !resumed->native_research_input_wait)
                    throw std::runtime_error("Deuteros Research release: "
                        + release.title_hit_selection_boundary.value_or(release.error));
                const auto& input = *resumed->native_research_input_wait;
                if (!sprite_before_release) {
                    const auto after_release_memory = host.native_runtime_memory_checkpoint();
                    assert(after_release_memory && checkpoint_byte(*after_release_memory, 0x1ffd8) == 1);
                }
                if (!input.accepted || input.waiting_for_release
                    || input.stop_before_address != ((input.input_word & 2U) ? 0x223bcU : 0x223f0U))
                    throw std::runtime_error("Deuteros Research release stopped at "
                        + std::to_string(input.stop_before_address) + " with input "
                        + std::to_string(input.input_word) + " and disposition "
                        + std::to_string(static_cast<unsigned>(release.disposition)));
                assert(input.generation == state->native_research_input_wait->generation
                    && input.selection_sequence == state->native_research_input_wait->selection_sequence
                    && input.accepted && !input.waiting_for_release
                    && input.host_event_count > state->native_research_input_wait->host_event_count
                    && input.stop_before_address == ((input.input_word & 2U) ? 0x223bcU : 0x223f0U));
                if (input.stop_before_address == 0x223f0) {
                    if (!resumed->native_research_selector)
                        throw std::runtime_error("Deuteros Research selector: missing receipt");
                    const auto& selection = *resumed->native_research_selector;
                    assert(selection.accepted && selection.generation == input.generation
                        && selection.host_event_count == input.host_event_count
                        && selection.previous_selection_sequence == input.selection_sequence
                        && selection.selection.sequence > input.selection_sequence);
                    if (!resumed->native_research_hover_loop || !resumed->native_research_hover_loop->queue_empty)
                        throw std::runtime_error("Deuteros Research initial hover loop not ready");
                    if (resumed->native_research_hover_loop && resumed->native_research_hover_loop->queue_empty) {
                        const auto motion = host.observe_deuteros_amiga_sdl_input_event({
                            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                            0, 0, 0, 32, 72, false});
                        const auto moved = host.deuteros_amiga_title_dependency_chain_checkpoint();
                        if (!motion.accepted || motion.title_hit_selection_boundary || !moved
                            || !moved->native_research_selector
                            || moved->native_research_selector->selection.selector_identity != 4)
                            throw std::runtime_error("Deuteros Research loop motion: "
                                + motion.title_hit_selection_boundary.value_or(motion.error));
                        if (!moved->native_research_hover_loop || !moved->native_research_hover_loop->queue_empty)
                            throw std::runtime_error("Deuteros Research motion hover loop not ready");
                        if (moved->native_research_hover_loop && moved->native_research_hover_loop->queue_empty) {
                            const auto back = host.observe_deuteros_amiga_sdl_input_event({
                                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                                0, 0, 0, 64, 136, false});
                            const auto research = host.deuteros_amiga_title_dependency_chain_checkpoint();
                            if (!back.accepted || back.title_hit_selection_boundary || !research
                                || !research->native_research_selector
                                || research->native_research_selector->selection.selector_identity != 12)
                                throw std::runtime_error("Deuteros Research loop return: "
                                    + back.title_hit_selection_boundary.value_or(back.error));
                            if (!research->native_research_hover_loop || !research->native_research_hover_loop->queue_empty)
                                throw std::runtime_error("Deuteros Research return hover loop not ready");
                            if (research->native_research_hover_loop && research->native_research_hover_loop->queue_empty) {
                                // Leave the actual pointer idle over Research. No
                                // memory writes or synthetic button events are used.
                                const auto before_idle = host.native_runtime_memory_checkpoint();
                                assert(before_idle);
                                const auto initial_elapsed = clock_word(*before_idle, 0x20278, 4);
                                const auto period_limit = clock_word(*before_idle, 0x2027e, 2);
                                const auto initial_period = clock_word(*before_idle, 0x2027c, 2);
                                // The time button uses $3c while held and restores
                                // $f690 on its return. The initial title uses 200.
                                assert(period_limit == 200 || period_limit == 0x3c || period_limit == 0xf690);
                                assert(initial_period < period_limit);
                                for (unsigned pulse = 0; pulse < 256; ++pulse) {
                                    const auto tick = host.tick_deuteros_amiga_vblank(entry.generation);
                                    if (tick.status != eon::DeuterosAmigaVblankTickStatus::tick_applied)
                                        throw std::runtime_error("Deuteros idle VBL: " + tick.error);
                                }
                                const auto after_idle = host.native_runtime_memory_checkpoint();
                                assert(after_idle);
                                const auto elapsed = clock_word(*after_idle, 0x20278, 4) - initial_elapsed;
                                assert(elapsed > 0 && elapsed % 4U == 0
                                    && clock_word(*after_idle, 0x2027c, 2)
                                        == (static_cast<std::uint64_t>(initial_period) + elapsed) % period_limit
                                    && clock_word(*after_idle, 0x20291, 1) == 0);
                                const auto press = host.observe_deuteros_amiga_sdl_input_event({
                                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                                    0, 1, 0x4000, 64, 136, false});
                                const auto entered = host.deuteros_amiga_title_dependency_chain_checkpoint();
                                if (!press.accepted || press.title_hit_selection_boundary || !entered
                                    || !entered->native_research_click || !entered->native_research_entry)
                                    throw std::runtime_error("Deuteros Research loop action: "
                                        + press.title_hit_selection_boundary.value_or(press.error));
                                assert(entered->native_research_click->target.target == 0x255c0
                                    && entered->native_research_entry->accepted
                                    && entered->native_research_entry->stop_before_address == 0x255ca);
                            }
                        }
                    }
                } else {
                    assert(resumed->native_research_alternate_dispatch
                        && resumed->native_research_alternate_dispatch->accepted
                        && resumed->native_research_alternate_dispatch->stop_before_address == 0x223dc);
                }
            }
            // Exercise the real SDL handoff to the installed Research grid.
            // Its native coordinates are reached by Eon's viewport policy.
            const auto up = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                0, 1, 0, 64, 136, false});
            if (!up.accepted) throw std::runtime_error("Deuteros Research grid release: " + up.error);
            const auto grid_motion = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 266, 60, false});
            const auto grid = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!grid_motion.accepted || grid_motion.title_hit_selection_boundary || !grid
                || !grid->native_research_descriptor_motion)
                throw std::runtime_error("Deuteros Research grid motion: "
                    + grid_motion.title_hit_selection_boundary.value_or(grid_motion.error));
            const auto& grid_hit = *grid->native_research_descriptor_motion;
            assert(grid_hit.accepted && grid_hit.native_x == 548 && grid_hit.native_y == 66
                && grid_hit.hit.cell == 5 && grid_hit.hit.identity == 0x56
                && grid_hit.generation == grid_motion.checkpoint.generation
                && grid_hit.host_event_count == grid_motion.checkpoint.host_event_count
                && grid_motion.checkpoint.host_event_count > up.checkpoint.host_event_count
                && grid_motion.checkpoint.last_event_code == 0xff
                && grid_motion.checkpoint.last_mouse_x == 266
                && grid_motion.checkpoint.last_mouse_y == 60);
            const auto grid_click = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 266, 60, false});
            const auto grid_result = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!grid_click.accepted || !grid_result)
                throw std::runtime_error("Deuteros Research grid click: " + grid_click.error);
            assert(grid_click.checkpoint.generation == grid_hit.generation
                && grid_click.checkpoint.host_event_count > grid_hit.host_event_count
                && grid_click.checkpoint.last_event_code == 0x68);
            if (grid_click.title_hit_selection_boundary
                && *grid_click.title_hit_selection_boundary == "Deuteros Research detail is outside the admitted item or progress") {
                // The initial None path has no assigned team. The qualified
                // detail path must preserve this explicit source boundary.
                assert(!grid_result->native_research_descriptor_service);
                const auto snapshot = host.native_runtime_memory_checkpoint();
                assert(snapshot);
                const auto owned_byte = [&snapshot](std::uint32_t address) {
                    const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear, std::nullopt, address};
                    const auto& cells = snapshot->initialized_bytes;
                    const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                        [](const auto& cell, const auto& key) { return cell.location < key; });
                    assert(found != cells.end() && found->location == location);
                    return found->value;
                };
                assert(owned_byte(0x19dfc) == 0 && owned_byte(0x19dfd) == 0);
            } else {
                if (!grid_result->native_research_descriptor_service)
                    throw std::runtime_error("Deuteros Research grid detail: "
                        + grid_click.title_hit_selection_boundary.value_or("missing service"));
                const auto& detail = *grid_result->native_research_descriptor_service;
                assert(detail.accepted && detail.stop_before_address == 0x252c6
                    && detail.selection_sequence == grid_click.checkpoint.host_event_count);
                if (grid_result->native_research_action_return) {
                    const auto& returned = *grid_result->native_research_action_return;
                    assert(returned.accepted && returned.selection_sequence == detail.selection_sequence
                        && grid_result->native_research_input_wait
                        && grid_result->native_research_input_wait->waiting_for_release
                        && !grid_click.title_hit_selection_boundary);
                } else {
                    assert(grid_click.title_hit_selection_boundary);
                }
            }
            const auto grid_release = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                0, 1, 0, 266, 60, false});
            if (grid_click.title_hit_selection_boundary || !grid_result->native_research_action_return
                || !grid_result->native_research_input_wait)
                throw std::runtime_error("Deuteros Research grid return: "
                    + grid_click.title_hit_selection_boundary.value_or("missing owned return"));
            if (grid_result->native_research_input_wait
                && grid_result->native_research_input_wait->waiting_for_release) {
                const auto stationary = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!grid_release.accepted || grid_release.title_hit_selection_boundary || !stationary
                    || !stationary->native_research_descriptor_motion)
                    throw std::runtime_error("Deuteros Research stationary grid release: "
                        + grid_release.title_hit_selection_boundary.value_or(grid_release.error));
                const auto& retained = *stationary->native_research_descriptor_motion;
                assert(retained.accepted && retained.hit.cell == grid_hit.hit.cell
                    && retained.hit.identity == grid_hit.hit.identity && !retained.hit.selector_changed
                    && retained.native_x == grid_hit.native_x && retained.native_y == grid_hit.native_y
                    && retained.host_event_count == grid_release.checkpoint.host_event_count
                    && retained.host_event_count > grid_click.checkpoint.host_event_count);
                const auto stationary_click = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                    0, 1, 0x4000, 266, 60, false});
                const auto clicked = host.deuteros_amiga_title_dependency_chain_checkpoint();
                if (!stationary_click.accepted || stationary_click.title_hit_selection_boundary || !clicked
                    || !clicked->native_research_descriptor_service)
                    throw std::runtime_error("Deuteros Research stationary grid click: "
                        + stationary_click.title_hit_selection_boundary.value_or(stationary_click.error));
                assert(clicked->native_research_descriptor_service->selection_sequence
                    == stationary_click.checkpoint.host_event_count
                    && stationary_click.checkpoint.host_event_count > retained.host_event_count);
                const auto stationary_up = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                    0, 1, 0, 266, 60, false});
                if (!stationary_up.accepted) throw std::runtime_error("Deuteros Research stationary release: "
                    + stationary_up.error);
            }
            for (const auto& [x, y, identity] : {std::tuple{0U, 82U, 13U},
                     {0U, 98U, 0U}, {0U, 74U, 0U}, {0U, 130U, 10U}, {16U, 130U, 12U}}) {
                const auto department = host.observe_deuteros_amiga_sdl_input_event({
                    eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                    0, 0, 0, static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y), false});
                if (!department.accepted || department.title_hit_selection_boundary
                    || !department.title_hit_selection || department.title_hit_selection->selector_identity != identity)
                    throw std::runtime_error("Deuteros Research department return: "
                        + department.title_hit_selection_boundary.value_or(department.error)
                        + " at " + std::to_string(x) + "," + std::to_string(y)
                        + " expected " + std::to_string(identity) + " got "
                        + (department.title_hit_selection
                            ? std::to_string(department.title_hit_selection->selector_identity) : "none")
                        + " grid boundary " + grid_click.title_hit_selection_boundary.value_or("none")
                        + " return " + std::to_string(grid_result->native_research_action_return.has_value())
                        + " wait " + std::to_string(grid_result->native_research_input_wait.has_value()));
            }
            const auto grid_move = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
                0, 0, 0, 266, 52, false});
            const auto moved = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!grid_release.accepted || !grid_move.accepted || grid_move.title_hit_selection_boundary
                || !moved || !moved->native_research_descriptor_motion)
                throw std::runtime_error("Deuteros Research second grid motion: "
                    + grid_move.title_hit_selection_boundary.value_or(grid_move.error));
            const auto& second_hit = *moved->native_research_descriptor_motion;
            assert(second_hit.accepted && second_hit.hit.cell == 4
                && second_hit.host_event_count == grid_move.checkpoint.host_event_count
                && second_hit.host_event_count > grid_hit.host_event_count);
            const auto second_click = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
                0, 1, 0x4000, 266, 52, false});
            if (!second_click.accepted)
                throw std::runtime_error("Deuteros Research second grid click: " + second_click.error);
            const auto second_grid = host.deuteros_amiga_title_dependency_chain_checkpoint();
            assert(second_grid && second_click.checkpoint.host_event_count > second_hit.host_event_count);
            if (second_grid->native_research_descriptor_service)
                assert(second_grid->native_research_descriptor_service->selection_sequence
                    == second_click.checkpoint.host_event_count);
            else
                assert(second_click.title_hit_selection_boundary);
            bool clock_advanced = false;
            std::uint64_t previous_tick = 0;
            for (unsigned pulse = 0; pulse < 52; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(entry.generation);
                assert(tick.status == eon::DeuterosAmigaVblankTickStatus::tick_applied
                    && tick.tick_index > previous_tick);
                previous_tick = tick.tick_index;
                clock_advanced |= tick.title_clock_status_applied;
            }
            const auto clock_state = host.native_runtime_memory_checkpoint();
            assert(clock_state);
            const bool sequence_boundary = clock_word(*clock_state, 0x202ba, 1) == 7
                && clock_word(*clock_state, 0x202bc, 2) != 0;
            // An active sequence can hold the VBL at phase seven until its
            // service is admitted. Counter delivery remains observable there.
            if (!second_click.title_hit_selection_boundary && !clock_advanced && !sequence_boundary) {
                const auto snapshot = host.native_runtime_memory_checkpoint();
                assert(snapshot);
                throw std::runtime_error("Deuteros second grid clock tail unavailable"
                    + std::string(" pause=") + std::to_string(clock_word(*snapshot, 0x20291, 1))
                    + " auxiliary=" + std::to_string(clock_word(*snapshot, 0x202c8, 2))
                    + " phase=" + std::to_string(clock_word(*snapshot, 0x202ba, 1))
                    + " sequence=" + std::to_string(clock_word(*snapshot, 0x202bc, 2))
                    + " palette=" + std::to_string(clock_word(*snapshot, 0x20294, 2))
                    + " service=" + std::to_string(clock_word(*snapshot, 0x1c396, 1)));
            }
            return 0;
        }
        const auto away = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
            0, 0, 0, 32, 24, false});
        const auto away_city = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!away.accepted || away.title_hit_selection_boundary || !away_city
            || !away_city->native_earth_city_hover
            || away_city->native_earth_city_hover->selection.selector_identity == 4)
            throw std::runtime_error("Deuteros Earth City hover away: "
                + away.title_hit_selection_boundary.value_or(away.error));
        const auto back = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
            0, 0, 0, 32, 72, false});
        if (!away.accepted || !back.accepted || back.title_hit_selection_boundary)
            throw std::runtime_error("Deuteros Earth City hover return: "
                + back.title_hit_selection_boundary.value_or(back.error));
        const auto third_click = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
            0, 1, 0x4000, 32, 72, false});
        if (!third_click.accepted || !third_click.title_initializer_eon_candidate)
            throw std::runtime_error("Deuteros Earth City hover click: "
                + third_click.title_hit_selection_boundary.value_or(third_click.error));
        const auto news_release = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
            0, 1, 0, 32, 72, false});
        const auto news_hover = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
            0, 0, 0, 64, 56, false});
        const auto news_selection = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!news_release.accepted || !news_hover.accepted || news_hover.title_hit_selection_boundary
            || !news_selection || !news_selection->native_earth_city_hover
            || news_selection->native_earth_city_hover->selection.selector_identity != 31)
            throw std::runtime_error("Deuteros News Bulletins hover: "
                + news_hover.title_hit_selection_boundary.value_or(news_hover.error));
        const auto news_click = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
            0, 1, 0x4000, 64, 56, false});
        const auto news_action = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!news_click.accepted || !news_action || !news_action->native_news_bulletins_action
            || !news_action->native_news_bulletins_draw || !news_action->native_news_bulletins_panel
            || !news_action->native_news_bulletins_palette || !news_action->native_news_bulletins_selector
            || !news_action->native_news_bulletins_descriptor || !news_action->native_news_bulletins_copy_loop
            || !news_action->native_news_bulletins_post_copy || !news_action->native_news_bulletins_return
            || !news_action->native_news_bulletins_panel_update || !news_action->native_news_bulletins_panel_draw)
            throw std::runtime_error("Deuteros News Bulletins click: "
                + news_click.title_hit_selection_boundary.value_or(news_click.error));
        if (!news_action->native_news_bulletins_report_source || !news_action->native_news_post_panel
            || !news_action->native_news_bulletins_report_render || !news_action->native_news_post_report
            || !news_action->native_news_post_planar || !news_action->native_news_post_planar_loop
            || !news_action->native_news_post_planar_terminator || !news_action->native_news_post_clear_setup
            || !news_action->native_news_blt_bitmap || !news_action->native_news_wait_blit
            || !news_action->native_news_wait_return)
            throw std::runtime_error("Deuteros News report: "
                + news_click.title_hit_selection_boundary.value_or("missing report continuation"));
        if (!news_action->native_news_wait_mode
            || (!news_action->native_news_wait_stream && !news_action->native_news_wait_input))
            throw std::runtime_error("Deuteros News wait continuation: "
                + news_click.title_hit_selection_boundary.value_or("missing wait checkpoint"));
        assert(news_action->native_news_wait_mode->accepted
            && !news_action->native_news_wait_mode->original_execution_observed);
        if (news_action->native_news_wait_stream)
            assert(news_action->native_news_wait_mode->cache_updated
                && news_action->native_news_wait_stream->accepted
                && news_action->native_news_wait_stream->checkpoint.stop_before_address == 0x1ff08);
        if (news_action->native_news_wait_stream
            && (!news_action->native_news_wait_packed || !news_action->native_news_wait_label
                || !news_action->native_news_wait_input))
            throw std::runtime_error("Deuteros News packed continuation: "
                + news_click.title_hit_selection_boundary.value_or("missing checkpoint"));
        if (news_action->native_news_wait_packed)
            assert(news_action->native_news_wait_packed->accepted
                && news_action->native_news_wait_packed->checkpoint.text_key == "deuteros.amiga.title.earth");
        if (news_action->native_news_wait_label)
            assert(news_action->native_news_wait_label->accepted
                && news_action->native_news_wait_label->checkpoint.stop_before_address == 0x1f3e0);
        if (news_action->native_news_wait_input)
            assert(news_action->native_news_wait_input->accepted
                && !news_action->native_news_wait_input->original_execution_observed);
        const auto& report = *news_action->native_news_bulletins_report_render;
        // The News blit targets the first View's bitmap. Compare only the
        // transferred rectangle against its live source, without treating
        // unowned pixels elsewhere as a complete display.
        const auto blit_memory = host.native_runtime_memory_checkpoint();
        assert(blit_memory);
        const auto blit_byte = [&](std::uint32_t address) {
            const eon::NativeRuntimeLocation location{eon::NativeRuntimeAddressSpace::linear,
                std::nullopt, address};
            const auto cell = std::lower_bound(blit_memory->initialized_bytes.begin(),
                blit_memory->initialized_bytes.end(), location,
                [](const auto& item, const auto& target) { return item.location < target; });
            assert(cell != blit_memory->initialized_bytes.end() && cell->location == location);
            return cell->value;
        };
        const auto blit_long = [&](std::uint32_t address) {
            std::uint32_t value = 0;
            for (unsigned i = 0; i < 4; ++i) value = (value << 8U) | blit_byte(address + i);
            return value;
        };
        assert(blit_long(0x12e66) == 0x12e3a);
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto destination = blit_long(0x12e42 + plane * 4U);
            const auto source = blit_long(0x25628 + plane * 4U);
            for (std::uint32_t row = 0; row < 96; ++row)
                for (std::uint32_t column = 0; column < 30; ++column)
                    assert(blit_byte(destination + (row + 57U) * 40U + 8U + column)
                        == blit_byte(source + row * 40U + column));
        }
        assert(news_action->native_news_post_planar->stop_before_address == 0x396ca
            && news_action->native_news_post_planar->cleared_bytes == 0x7d00
            && news_action->native_news_post_planar_loop->stop_before_address == 0x396ec
            && news_action->native_news_post_planar_terminator->records_completed == 12
            && news_action->native_news_post_clear_setup->stop_before_address == 0x2e422
            && news_action->native_news_blt_bitmap->stop_before_address == 0x2e42c
            && news_action->native_news_wait_blit->stop_before_address == 0x3973e
            && news_action->native_news_wait_return->return_address == 0x22390
            && news_action->native_news_blt_bitmap->copied_bytes == 4U * 96U * 30U);
        assert(report.accepted && report.checkpoint.eon_rendered
            && report.checkpoint.text_key == "deuteros.amiga.news.report-german"
            && report.background_width == 7U * 8U && report.background_height == 8
            && report.background_indices.size() == 7U * 8U * 8U);
        const auto news_swedish = eon::Translator::from_language("sv");
        const auto localized_news = host.deuteros_amiga_localized_initializer_title_surface("sv", news_swedish);
        assert(localized_news && !localized_news->text_overlays.empty()
            && localized_news->text_overlays.front().utf8 == news_swedish.translate("Report"));
        if (news_action->native_news_wait_packed) {
            assert(localized_news->text_overlays.size() >= 2
                && localized_news->text_overlays[1].utf8 == news_swedish.translate("Earth"));
        }
        assert(news_action->native_news_bulletins_action->stop_before_address == 0x41a68
            && !news_action->native_news_bulletins_action->original_execution_observed
            && news_action->native_news_bulletins_draw->copied_bytes == 192
            && news_action->native_news_bulletins_draw->stop_before_address == 0x39638
            && news_action->native_news_bulletins_panel->byte_count == 0x22 * 0xa8 * 4
            && news_action->native_news_bulletins_palette->stop_before_address == 0x3964e
            && news_action->native_news_bulletins_palette->eon_load_rgb4
            && news_action->native_news_bulletins_selector->selector.eon_selected
            && news_action->native_news_bulletins_selector->selector.descriptor == 0xbd
            && news_action->native_news_bulletins_descriptor->checkpoint.output_bytes == 384
            && news_action->native_news_bulletins_copy_loop->checkpoint.copied_bytes == 1920
            && news_action->native_news_bulletins_post_copy->checkpoint.output_bytes == 384
            && news_action->native_news_bulletins_return->stop_before_address == 0x3965c
            && news_action->native_news_bulletins_panel_update->stop_before_address == 0x39664
            && news_action->native_news_bulletins_panel_draw->stop_before_address == 0x3966c);
        const auto news_surface = host.deuteros_amiga_title_planar_surface();
        assert(news_surface);
        std::size_t panel_background_pixels = 0;
        for (std::size_t y = 16; y < 184; ++y)
            for (std::size_t x = 48; x < 320; ++x) {
                const auto pixel = y * 320U + x;
                assert(news_surface->valid_pixels[pixel]);
                panel_background_pixels += news_surface->color_indices[pixel] == 0;
            }
        assert(panel_background_pixels >= 15000U);
        for (std::size_t y = 184; y < 200; ++y)
            for (std::size_t x = 0; x < 48; ++x)
                assert(news_surface->valid_pixels[y * 320U + x]);
        const auto& news_rgb4 = news_action->native_news_bulletins_palette->rgb4;
        std::array<std::uint8_t, 32> palette_words{};
        for (std::size_t i = 0; i < news_rgb4.size(); ++i) {
            palette_words[2U * i] = static_cast<std::uint8_t>(news_rgb4[i] >> 8U);
            palette_words[2U * i + 1U] = static_cast<std::uint8_t>(news_rgb4[i]);
        }
        const auto title_boundary = host.deuteros_amiga_title_stage_boundary();
        assert(title_boundary);
        const auto& setup_palette = title_boundary->graphics_setup_palette;
        for (std::size_t i = news_rgb4.size(); i < 16; ++i) {
            const auto color = setup_palette[i];
            const auto word = static_cast<std::uint16_t>(((color.red / 17U) & 15U) << 8U
                | ((color.green / 17U) & 15U) << 4U | ((color.blue / 17U) & 15U));
            palette_words[2U * i] = static_cast<std::uint8_t>(word >> 8U);
            palette_words[2U * i + 1U] = static_cast<std::uint8_t>(word);
        }
        assert(news_surface->palette_rgb4_sha256 == eon::to_hex(eon::sha256(palette_words)));
        if (news_action->native_news_wait_input
            && news_action->native_news_wait_input->waiting_for_release) {
            const auto released = host.observe_deuteros_amiga_sdl_input_event({
                eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up,
                0, 1, 0, 64, 56, false});
            const auto resumed = host.deuteros_amiga_title_dependency_chain_checkpoint();
            if (!released.accepted || !resumed || !resumed->native_news_wait_input
                || !resumed->native_news_wait_dispatch)
                throw std::runtime_error("Deuteros News wait release: "
                    + released.title_hit_selection_boundary.value_or(released.error));
            const auto& dispatch = *resumed->native_news_wait_dispatch;
            assert(dispatch.accepted && !dispatch.original_execution_observed);
            if (dispatch.selector_ready && (!resumed->native_news_wait_selector
                || !resumed->native_news_wait_selector->accepted))
                throw std::runtime_error("Deuteros News wait selector: "
                    + released.title_hit_selection_boundary.value_or("missing selector"));
        }
    }

    host.begin_source_revocation();
    assert(!host.deuteros_amiga_title_exec_compatibility_checkpoint());
    const auto revoked = host.advance_deuteros_amiga_title_exec_compatibility();
    assert(!revoked.accepted && !revoked.error.empty());
    host.finish_source_revocation();
    assert(!host.deuteros_amiga_vblank_registration_generation());
    assert(host.is_menu()
        && !host.deuteros_amiga_title_exec_compatibility_checkpoint()
        && !host.deuteros_amiga_title_dependency_chain_checkpoint());
    return 0;
}

int test_deuteros_amiga_second_queue_local(const std::filesystem::path& root) {
    return test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, false, true, false, true);
}

int test_deuteros_amiga_continuous(const std::filesystem::path& root) {
    return test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, false, true);
}

int test_deuteros_amiga_production_order(const std::filesystem::path& root) {
    return test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, false, true, false, false, true);
}

int test_deuteros_amiga_production_interrupt(const std::filesystem::path& root) {
    return test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, false,
        true, false, false, true, true);
}

int test_deuteros_amiga_research_reentry(const std::filesystem::path& root) {
    return test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, false, true, true);
}

int test_deuteros_amiga_french_earth_city(const std::filesystem::path& root) {
    return test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, false,
        false, false, false, false, false, true);
}

int test_deuteros_amiga_french_time_return(const std::filesystem::path& root) {
    return test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, false,
        false, false, false, false, false, true, true);
}

int test_deuteros_amiga_french_research(const std::filesystem::path& root) {
    return test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, false,
        false, false, false, false, false, true, true, true);
}

int test_deuteros_amiga_earth_zoom_pixels(const std::filesystem::path& root) {
    const auto releases = eon::find_release_archives(root);
    const auto release = std::ranges::find_if(releases, [](const auto& item) {
        return item.game == eon::Game::deuteros && item.platform == eon::Platform::amiga
            && item.language == "en";
    });
    if (release == releases.end()) return 77;
    const auto media = eon::VerifiedReleaseMedia::open(*release);
    const auto disk = media.borrow("6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    if (!disk) return 77;
    eon::test::check_deuteros_amiga_earth_zoom_pixels(*disk);
    eon::test::check_deuteros_amiga_earth_zoom_return(*disk);
    return 0;
}

int test_deuteros_amiga_shuttle_view_labels(const std::filesystem::path& root) {
    const auto releases = eon::find_release_archives(root);
    const auto release = std::ranges::find_if(releases, [](const auto& item) {
        return item.game == eon::Game::deuteros && item.platform == eon::Platform::amiga
            && item.language == "en";
    });
    if (release == releases.end()) return 77;
    const auto media = eon::VerifiedReleaseMedia::open(*release);
    const auto disk = media.borrow("6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    if (!disk) return 77;
    std::size_t count = 0, resource_labels = 0, bay_labels = 0, french_actions = 0, french_earth = 0;
    std::size_t french_packed_earth = 0;
    for (const auto& definition : eon::game_text_definitions()) {
        if (definition.id == "deuteros.amiga.title.earth-french") {
            if (!eon::verify_game_text_source(definition, *disk)) return 1;
            ++french_packed_earth;
        }
        if (definition.id == "deuteros.amiga.title.earth-city-french") {
            if (!eon::verify_game_text_source(definition, *disk)) return 1;
            ++french_earth;
        }
        if (definition.id.starts_with("deuteros.amiga.action.") && definition.source_language == "fr") {
            if (!eon::verify_game_text_source(definition, *disk)) return 1;
            ++french_actions;
        }
        if (definition.id.starts_with("deuteros.amiga.production.bay-vacant")) {
            if (!eon::verify_game_text_source(definition, *disk)) return 1;
            ++bay_labels;
        }
        if (definition.id.starts_with("deuteros.amiga.earth-shuttle.resource-label")) {
            if (!eon::verify_game_text_source(definition, *disk)) return 1;
            ++resource_labels;
        }
        if (!definition.id.starts_with("deuteros.amiga.shuttle-view.")) continue;
        if (!eon::verify_game_text_source(definition, *disk)) {
            std::cerr << "Shuttle text source mismatch: " << definition.id << '\n';
            return 1;
        }
        ++count;
    }
    if (count != 27 || resource_labels != 3 || bay_labels != 3 || french_actions != 3
        || french_earth != 1 || french_packed_earth != 1)
        std::cerr << "Shuttle label counts " << count << "/" << resource_labels << "/" << bay_labels
            << "/" << french_actions << "/" << french_earth << "/" << french_packed_earth << '\n';
    return count == 27 && resource_labels == 3 && bay_labels == 3 && french_actions == 3
        && french_earth == 1 && french_packed_earth == 1 ? 0 : 1;
}

int test_deuteros_amiga_exec_runtime(const std::filesystem::path& root) {
    const auto english = test_deuteros_amiga_exec_runtime_impl(root, true);
    if (english) return english;
    const auto normal = test_deuteros_amiga_exec_runtime_impl(root, false);
    if (normal) return normal;
    const auto training = test_deuteros_amiga_exec_runtime_impl(root, false, true);
    if (training) return training;
    const auto research = test_deuteros_amiga_exec_runtime_impl(root, false, false, true);
    if (research) return research;
    const auto slot_six = test_deuteros_amiga_exec_runtime_impl(root, false, true, false, false, true);
    if (slot_six) return slot_six;
    const auto time_button = test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, true);
    if (time_button) return time_button;
    const auto continuous = test_deuteros_amiga_exec_runtime_impl(root, false, false, false, false, false, false, true);
    if (continuous) return continuous;
    return test_deuteros_amiga_exec_runtime_impl(root, false, false, false, true);
}

static int test_deuteros_amiga_research_project_focused(const std::filesystem::path& root, unsigned test) {
    const auto releases = eon::find_release_archives(root);
    const auto release = std::ranges::find_if(releases, [](const auto& item) {
        return item.game == eon::Game::deuteros && item.platform == eon::Platform::amiga && item.language == "en";
    });
    if (release == releases.end()) return 77;
    const auto media = eon::VerifiedReleaseMedia::open(*release);
    const auto asset = media.borrow("6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    if (!asset || asset->size() != eon::AmigaAdf::standard_size) return 77;
    const eon::AmigaAdf disk{std::span<const std::uint8_t>(*asset)};
    const auto plan = eon::parse_deuteros_amiga_load_plan(disk);
    const auto stage = disk.bytes(plan.title_stage.disk_offset, plan.title_stage.length);
    eon::NativeRuntimeMemory memory;
    eon::NativeRuntimeEffectBatch image{"deuteros-project-completion-original-stage", true, {}};
    image.effects.reserve(stage.size());
    for (std::size_t index = 0; index < stage.size(); ++index) {
        image.effects.push_back({index + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, plan.title_stage.destination + index},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, stage[index]});
    }
    if (!memory.apply(image).accepted) return 1;
    if (test == 0) eon::test::check_deuteros_amiga_training_pending_audio(memory);
    if (test == 10) {
        const auto data = media.borrow("99909db1e190be02e049084743af44f00e331be6bf2d97b4831ada5fe4c30b4a");
        if (!data) return 77;
        eon::test::check_deuteros_research_disk_identity(memory, *asset, *data);
        const auto system_disk = eon::DeuterosResearchMountedDiskEon::admit(*asset);
        const auto data_disk = eon::DeuterosResearchMountedDiskEon::admit(*data);
        assert(system_disk && data_disk);
        eon::test::check_deuteros_post_timer_disk_identity(memory, *system_disk, *data_disk);
        eon::test::check_deuteros_post_timer_vblank_register(memory);
        eon::test::check_deuteros_post_timer_view_restore(memory);
        eon::test::check_deuteros_post_timer_view_restore_copy(memory, *system_disk);
        eon::test::check_deuteros_post_timer_view_restore_copy(memory, *data_disk);
        eon::test::check_deuteros_post_timer_restore_identity(memory, *system_disk);
        eon::test::check_deuteros_post_timer_restore_identity(memory, *data_disk);
        eon::test::check_deuteros_post_timer_restore_tail_copy(memory);
        eon::test::check_deuteros_post_timer_view_disk_block(memory, *system_disk);
        eon::test::check_deuteros_post_timer_view_disk_block(memory, *data_disk);
        eon::test::check_deuteros_post_timer_view_input_send(memory);
        eon::test::check_deuteros_post_timer_view_exec_cleanup(memory);
        eon::test::check_deuteros_post_timer_bootstrap_handoff(memory, *system_disk);
    }
    if (test == 10) eon::test::check_deuteros_research_special_descriptor(memory, true, true, true);
    else if (test == 9) eon::test::check_deuteros_research_special_descriptor(memory, true, true);
    else if (test == 8) eon::test::check_deuteros_research_special_descriptor(memory, true);
    else if (test == 7) eon::test::check_deuteros_research_special_descriptor(memory);
    else if (test == 6) eon::test::check_deuteros_research_special_selector(memory);
    else if (test == 5) eon::test::check_deuteros_research_special_palette(memory);
    else if (test == 4) eon::test::check_deuteros_research_special_panel(memory);
    else if (test == 3) eon::test::check_deuteros_research_special_service_prefix(memory);
    else if (test == 2) eon::test::check_deuteros_research_project_special(memory);
    else if (test == 1) eon::test::check_deuteros_research_project_skill(memory);
    else eon::test::check_deuteros_research_project_completion(memory);
    return 0;
}

int test_deuteros_amiga_research_project_completion(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 0);
}

int test_deuteros_amiga_research_project_skill(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 1);
}

int test_deuteros_amiga_research_project_special(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 2);
}

int test_deuteros_amiga_research_special_service_prefix(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 3);
}

int test_deuteros_amiga_research_special_panel(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 4);
}

int test_deuteros_amiga_research_special_palette(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 5);
}

int test_deuteros_amiga_research_special_selector(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 6);
}

int test_deuteros_amiga_research_special_descriptor(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 7);
}

int test_deuteros_amiga_research_special_copy_loop(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 8);
}

int test_deuteros_amiga_research_special_post_copy(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 9);
}

int test_deuteros_amiga_research_special_return(const std::filesystem::path& root) {
    return test_deuteros_amiga_research_project_focused(root, 10);
}

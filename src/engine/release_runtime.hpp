#pragma once

#include "engine/millennium_dos_post_gx_mcga_caller_return_eon.hpp"
#include "engine/millennium_dos_logical_pointer.hpp"
#include "engine/millennium_dos_eon_slot_store.hpp"
#include "engine/millennium_dos_f4_label_presentation.hpp"
#include "engine/millennium_dos_home_order_text.hpp"
#include "engine/millennium_dos_home_order_inline.hpp"
#include "engine/millennium_dos_home_order_return.hpp"
#include "engine/millennium_dos_target_order_return.hpp"
#include "engine/millennium_dos_colony_list_service.hpp"

#include "launcher.hpp"
#include "game_text_localization.hpp"
#include "engine/deuteros_amiga_opening.hpp"
#include "engine/deuteros_amiga_shuttle_planet_text_eon.hpp"
#include "engine/deuteros_amiga_shuttle_input_return_eon.hpp"
#include "engine/deuteros_amiga_shuttle_response_step_eon.hpp"
#include "engine/deuteros_amiga_shuttle_fuel_eon.hpp"
#include "engine/deuteros_amiga_research_disk_prompt_eon.hpp"
#include "engine/deuteros_amiga_research_disk_load_eon.hpp"
#include "engine/deuteros_amiga_scheduler_view_prefix_eon.hpp"
#include "engine/deuteros_amiga_selected_view_frame_eon.hpp"
#include "engine/deuteros_amiga_exec_compatibility_service.hpp"
#include "engine/deuteros_amiga_find_task_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_add_port_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_post_exec_graphics_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_response_queue_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_startup_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_planar_command_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_language_prompt_eon.hpp"
#include "engine/deuteros_amiga_language_input_eon.hpp"
#include "engine/deuteros_amiga_post_language_dispatch_eon.hpp"
#include "engine/deuteros_amiga_title_workspace_eon.hpp"
#include "engine/deuteros_amiga_title_workspace_load_eon.hpp"
#include "engine/deuteros_amiga_post_workspace_eon.hpp"
#include "engine/deuteros_amiga_first_descriptor_eon.hpp"
#include "engine/deuteros_amiga_first_descriptor_decode_eon.hpp"
#include "engine/deuteros_amiga_second_descriptor_eon.hpp"
#include "engine/deuteros_amiga_post_descriptors_eon.hpp"
#include "engine/deuteros_amiga_post_initializer_command_eon.hpp"
#include "engine/deuteros_amiga_compressed_title_text_eon.hpp"
#include "engine/deuteros_amiga_earth_city_planar_eon.hpp"
#include "engine/deuteros_amiga_earth_city_post_planar_eon.hpp"
#include "engine/deuteros_amiga_earth_city_copy_return_eon.hpp"
#include "engine/deuteros_amiga_earth_city_after_descriptor_eon.hpp"
#include "engine/deuteros_amiga_earth_city_after_update_eon.hpp"
#include "engine/deuteros_amiga_earth_city_input_gate_eon.hpp"
#include "engine/deuteros_amiga_earth_city_selector_loop_eon.hpp"
#include "engine/deuteros_amiga_earth_city_released_selector_eon.hpp"
#include "engine/deuteros_amiga_research_dispatch_eon.hpp"
#include "engine/deuteros_amiga_research_entry_eon.hpp"
#include "engine/deuteros_amiga_research_palette_eon.hpp"
#include "engine/deuteros_amiga_research_first_view_eon.hpp"
#include "engine/deuteros_amiga_research_second_view_eon.hpp"
#include "engine/deuteros_amiga_research_buffer_blit_eon.hpp"
#include "engine/deuteros_amiga_research_status_prefix_eon.hpp"
#include "engine/deuteros_amiga_research_status_render_eon.hpp"
#include "engine/deuteros_amiga_research_status_return_eon.hpp"
#include "engine/deuteros_amiga_research_status_blit_eon.hpp"
#include "engine/deuteros_amiga_research_status_none_eon.hpp"
#include "engine/deuteros_amiga_research_named_team_status_eon.hpp"
#include "engine/deuteros_amiga_research_status_after_none_eon.hpp"
#include "engine/deuteros_amiga_research_after_none_marker_eon.hpp"
#include "engine/deuteros_amiga_research_marker_text_eon.hpp"
#include "engine/deuteros_amiga_research_marker_progress_eon.hpp"
#include "engine/deuteros_amiga_research_marker_suffix_text_eon.hpp"
#include "engine/deuteros_amiga_research_action_return_eon.hpp"
#include "engine/deuteros_amiga_research_changed_display_eon.hpp"
#include "engine/deuteros_amiga_research_selector_eon.hpp"
#include "engine/deuteros_amiga_research_hover_loop_eon.hpp"
#include "engine/deuteros_amiga_research_hover_action_eon.hpp"
#include "engine/deuteros_amiga_research_descriptor_service_eon.hpp"
#include "engine/deuteros_amiga_research_descriptor_status_return_eon.hpp"
#include "engine/deuteros_amiga_research_status_marker_eon.hpp"
#include "engine/deuteros_amiga_news_bulletins_panel_draw_eon.hpp"
#include "engine/deuteros_amiga_news_bulletins_report_source_eon.hpp"
#include "engine/deuteros_amiga_news_bulletins_report_render_eon.hpp"
#include "engine/deuteros_amiga_news_post_clear_setup_eon.hpp"
#include "engine/deuteros_amiga_news_wait_blit_eon.hpp"
#include "engine/deuteros_amiga_news_wait_return_eon.hpp"
#include "engine/deuteros_amiga_news_wait_input_eon.hpp"
#include "engine/deuteros_amiga_news_wait_packed_eon.hpp"
#include "engine/deuteros_amiga_news_wait_selector_eon.hpp"
#include "engine/deuteros_amiga_news_wait_action_return_eon.hpp"
#include "engine/deuteros_amiga_training_entry_eon.hpp"
#include "engine/deuteros_amiga_production_entry_eon.hpp"
#include "engine/deuteros_amiga_mode_six_panel_eon.hpp"
#include "engine/deuteros_amiga_mode_six_bay_highlight_eon.hpp"
#include "engine/deuteros_amiga_production_click_eon.hpp"
#include "engine/deuteros_amiga_production_palette_eon.hpp"
#include "engine/deuteros_amiga_production_first_view_eon.hpp"
#include "engine/deuteros_amiga_production_second_view_eon.hpp"
#include "engine/deuteros_amiga_production_third_view_eon.hpp"
#include "engine/deuteros_amiga_production_status_types.hpp"
#include "engine/deuteros_amiga_training_palette_eon.hpp"
#include "engine/deuteros_amiga_training_view_eon.hpp"
#include "engine/deuteros_amiga_training_offscreen_eon.hpp"
#include "engine/deuteros_amiga_training_blit_eon.hpp"
#include "engine/deuteros_amiga_training_return_eon.hpp"
#include "engine/deuteros_amiga_training_control_text_eon.hpp"
#include "engine/deuteros_amiga_training_numbers_eon.hpp"
#include "engine/deuteros_amiga_training_complete_eon.hpp"
#include "engine/deuteros_amiga_training_mode_return_eon.hpp"
#include "engine/deuteros_amiga_changed_mode_stream_eon.hpp"
#include "engine/deuteros_amiga_training_packed_text_eon.hpp"
#include "engine/deuteros_amiga_training_packed_label_eon.hpp"
#include "engine/deuteros_amiga_training_input_wait_eon.hpp"
#include "engine/deuteros_amiga_training_no_change_mode_eon.hpp"
#include "engine/deuteros_amiga_training_adjustment_graphics_eon.hpp"
#include "engine/deuteros_amiga_training_selector_eon.hpp"
#include "engine/deuteros_amiga_training_control_dispatch_eon.hpp"
#include "engine/deuteros_amiga_training_slot_six_dispatch_eon.hpp"
#include "engine/deuteros_amiga_training_slot_six_return_eon.hpp"
#include "engine/deuteros_amiga_training_adjustment_eon.hpp"
#include "engine/deuteros_amiga_training_adjustment_redraw_eon.hpp"
#include "engine/deuteros_amiga_training_held_repeat_eon.hpp"
#include "engine/deuteros_amiga_news_action_wait_eon.hpp"
#include "engine/deuteros_amiga_post_title_text_eon.hpp"
#include "engine/deuteros_amiga_title_planar_helper_eon.hpp"
#include "engine/deuteros_amiga_title_planar_loop_eon.hpp"
#include "engine/deuteros_amiga_post_planar_selector_eon.hpp"
#include "engine/deuteros_amiga_post_planar_descriptor_eon.hpp"
#include "engine/deuteros_amiga_post_descriptor_copy_loop_eon.hpp"
#include "engine/deuteros_amiga_post_copy_return_eon.hpp"
#include "engine/deuteros_amiga_nested_initializer_pass_eon.hpp"
#include "engine/deuteros_amiga_nested_palette_eon.hpp"
#include "engine/deuteros_amiga_nested_title_descriptor_eon.hpp"
#include "engine/deuteros_amiga_nested_title_return_eon.hpp"
#include "engine/deuteros_amiga_nested_title_records_eon.hpp"
#include "engine/deuteros_amiga_nested_title_update_eon.hpp"
#include "engine/deuteros_amiga_nested_title_state_eon.hpp"
#include "engine/deuteros_amiga_nested_title_callback_eon.hpp"
#include "engine/deuteros_amiga_callback_selector_eon.hpp"
#include "engine/deuteros_amiga_callback_copy_pass_eon.hpp"
#include "engine/deuteros_amiga_callback_separator_eon.hpp"
#include "engine/deuteros_amiga_callback_palette_generate_eon.hpp"
#include "engine/deuteros_amiga_callback_record_init_eon.hpp"
#include "engine/deuteros_amiga_callback_groups_eon.hpp"
#include "engine/deuteros_amiga_callback_mode_branch_eon.hpp"
#include "engine/deuteros_amiga_callback_mode_dispatch_eon.hpp"
#include "engine/deuteros_amiga_callback_mode_text_prefix_eon.hpp"
#include "engine/deuteros_amiga_callback_mode_text_render_eon.hpp"
#include "engine/deuteros_amiga_callback_post_text_input_eon.hpp"
#include "engine/deuteros_amiga_callback_post_text_dispatch_eon.hpp"
#include "engine/deuteros_amiga_callback_selector_return_eon.hpp"
#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"
#include "engine/deuteros_amiga_callback_hover_highlight_eon.hpp"
#include "engine/deuteros_amiga_callback_hover_text_eon.hpp"
#include "engine/deuteros_amiga_callback_action_packed_text_eon.hpp"
#include "engine/deuteros_amiga_callback_action_label_eon.hpp"
#include "engine/deuteros_amiga_title_disk_identity_eon.hpp"
#include "engine/deuteros_amiga_title_program_entry_session.hpp"
#include "engine/deuteros_amiga_bootstrap_frame.hpp"
#include "engine/deuteros_amiga_main_stage_frame.hpp"
#include "engine/deuteros_amiga_paula.hpp"
#include "engine/deuteros_amiga_clock_paula_eon.hpp"
#include "engine/millennium_dos_pc_speaker.hpp"
#include "engine/millennium_dos_sibm_sample_playback.hpp"
#include "engine/millennium_dos_sibm_startup_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_owned_commands.hpp"
#include "data/deuteros_amiga_vblank_callback.hpp"
#include "engine/deuteros_amiga_title_display_trace_session.hpp"
#include "engine/deuteros_amiga_title_planar_patch.hpp"
#include "engine/runtime_session.hpp"
#include "engine/deuteros_atari_bootstrap_session.hpp"
#include "engine/deuteros_atari_native_runtime.hpp"
#include "engine/millennium_amiga_bootstrap_session.hpp"
#include "engine/millennium_amiga_bootstrap_relocator_session.hpp"
#include "engine/millennium_atari_bootstrap_session.hpp"
#include "engine/millennium_atari_config_consumer_session.hpp"
#include "engine/millennium_atari_post_config_entry_session.hpp"
#include "engine/millennium_dos_save_session.hpp"
#include "engine/millennium_dos_sound_selection_session.hpp"
#include "engine/millennium_dos_sound_driver_load_session.hpp"
#include "engine/millennium_dos_video_driver_load_session.hpp"
#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_zero_session.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_13_interrupt_session.hpp"
#include "engine/millennium_dos_video_function_four_eon_compatibility.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/millennium_dos_virtual_vga_eon_palette.hpp"
#include "engine/millennium_dos_title_memory_eon_compatibility.hpp"
#include "engine/millennium_dos_title_file_eon_compatibility.hpp"
#include "engine/millennium_dos_title_library_read_eon_compatibility.hpp"
#include "engine/millennium_dos_title_dos_vector_zero_eon_compatibility.hpp"
#include "engine/millennium_dos_title_virtual_dos_vector_policy_eon.hpp"
#include "engine/millennium_dos_title_int15_eon_no_cassette_service.hpp"
#include "engine/millennium_dos_title_keyboard_eon_compatibility_service.hpp"
#include "engine/millennium_dos_virtual_vga_eon_palette_block.hpp"
#include "engine/millennium_dos_video_function_31_session.hpp"
#include "engine/millennium_dos_compatibility_runner.hpp"
#include "engine/millennium_dos_title_exec_entry_session.hpp"
#include "engine/millennium_dos_title_child_compatibility_service.hpp"
#include "engine/millennium_dos_game_com_compatibility_service.hpp"
#include "engine/millennium_dos_game_function_four_eon_compatibility_service.hpp"
#include "engine/millennium_dos_title_initialization_session.hpp"
#include "engine/millennium_dos_gx_startup_trace_admission.hpp"
#include "engine/millennium_dos_title_handoff_trace_admission.hpp"
#include "engine/millennium_dos_native_process_admission.hpp"
#include "engine/millennium_dos_map_target_stack.hpp"
#include "engine/millennium_dos_owned_function_diagnostics.hpp"
#include "engine/millennium_dos_external_transfer_admission.hpp"
#include "engine/millennium_dos_title_session.hpp"
#include "engine/millennium_dos_title_to_game_session.hpp"
#include "engine/native_runtime_memory.hpp"
#include "data/deuteros_amiga_interrupt_worker.hpp"
#include "data/millennium_dos_game_flow.hpp"
#include "data/millennium_dos_sound_driver.hpp"
#include "data/millennium_dos_title_flow.hpp"
#include "data/millennium_dos_video_driver.hpp"
#include "data/millennium_dos_voice_bank.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include <variant>

namespace eon {

using MillenniumDosSaveDirectory = std::filesystem::path;

struct MillenniumDosResearchDebitAnimation;

struct ReferenceTrace;

enum class ReleaseRuntimeAdmission {
    unselected, active, identity_rejected, archive_rejected, adapter_rejected,
};

// Stable, media-safe diagnostic reason for a rejected native launch. It never
// includes paths, archive-member names, original bytes, or parser exceptions.
enum class ReleaseRuntimeRejection {
    none, launch_identity, original_media, runtime_capability,
    adapter_construction, input_contract, child_session, lifecycle_transition,
};

// This is intentionally a small, media-safe diagnostic vocabulary. It
// describes only which preservation boundary declined admission; it never
// surfaces archive paths, member names, original bytes, or parser exceptions.
[[nodiscard]] std::string_view release_runtime_admission_label(
    ReleaseRuntimeAdmission admission);
[[nodiscard]] std::string_view release_runtime_rejection_label(
    ReleaseRuntimeRejection rejection);

// Immutable decoded pixels remain derived from the caller's already verified
// original media. This DTO deliberately contains no SDL objects, and its
// bytes never escape into user media or a save file.
struct MillenniumDosPreviewAnimation {
    int width = 0;
    int height = 0;
    std::vector<std::vector<std::uint8_t>> rgba_frames;
};

// Presentation facts copied out of the coordinator-owned Deuteros opening
// adapter.  SDL may retain this value for its current draw only, but cannot
// retain a mutable VM, ADF, title-stage session, or an adapter borrow past a
// lifecycle transition.  `rgba_frame` is decoded from the admitted media and
// exists only while the recovered opening session remains active.
struct DeuterosAmigaOpeningPresentationSnapshot {
    DeuterosAmigaOpeningCheckpoint checkpoint;
    std::uint16_t palette_index = 0;
    std::size_t active_channel_count = 0;
    bool frame_composed_on_last_tick = false;
    std::optional<std::vector<std::uint8_t>> rgba_frame;
    std::vector<AdmittedGameText> admitted_game_text;
};

// The narrow, immutable facts that are safe to show after the opening has
// handed control to its hash-validated title stage.  This is deliberately a
// preservation boundary, not a title-stage executor or a display surface.
struct DeuterosAmigaTitleStageBoundarySnapshot {
    AmigaLoadStage stage;
    std::string original_sha256;
    DeuterosAmigaTitleEntryPrefixState entry_prefix_state;
    DeuterosAmigaTitleExecPrelude exec_prelude;
    bool local_prefix_executed = false;
    std::array<RgbColor, 20> graphics_setup_palette{};
    std::optional<DeuterosAmigaAlternateRendererTrace> alternate_renderer_trace;
    std::vector<AdmittedGameText> admitted_game_text;
};

// Copy-only diagnostics for the currently owned title dependency chain. It
// reports only boundaries already reached by the title-stage session.
struct DeuterosAmigaTitleDependencyChainCheckpoint {
    std::optional<DeuterosResearchDiskPromptEon> native_research_disk_prompt;
    std::optional<DeuterosAmigaLanguagePromptEonCheckpoint> native_language_prompt;
    std::optional<DeuterosAmigaLanguageInputEonCheckpoint> native_language_input;
    std::optional<DeuterosAmigaPostLanguageDispatchEonCheckpoint> native_post_language_dispatch;
    std::optional<DeuterosAmigaTitleWorkspaceEonCheckpoint> native_title_workspace;
    std::optional<DeuterosAmigaTitleWorkspaceLoadEonCheckpoint> native_title_workspace_load;
    std::optional<DeuterosAmigaPostWorkspaceEonCheckpoint> native_post_workspace;
    std::optional<DeuterosAmigaFirstDescriptorEonCheckpoint> native_first_descriptor;
    std::optional<DeuterosAmigaFirstDescriptorDecodeEonCheckpoint> native_first_descriptor_decode;
    std::optional<DeuterosAmigaFirstDescriptorEonCheckpoint> native_second_descriptor;
    std::optional<DeuterosAmigaDescriptorStreamEonCheckpoint> native_second_descriptor_decode;
    std::optional<DeuterosAmigaPostDescriptorsEonCheckpoint> native_post_descriptors;
    std::optional<DeuterosAmigaPostInitializerCommandEonCheckpoint> native_post_initializer_command;
    std::optional<DeuterosAmigaCompressedTitleTextEonCheckpoint> native_compressed_title_text;
    std::optional<DeuterosAmigaPostTitleTextEonCheckpoint> native_post_title_text;
    std::optional<DeuterosAmigaTitlePlanarHelperEonCheckpoint> native_title_planar_helper;
    std::optional<DeuterosAmigaTitlePlanarLoopEonCheckpoint> native_title_planar_loop;
    std::optional<DeuterosAmigaPostPlanarSelectorEonCheckpoint> native_post_planar_selector;
    std::optional<DeuterosAmigaPostPlanarDescriptorEonCheckpoint> native_post_planar_descriptor;
    std::optional<DeuterosAmigaPostDescriptorFirstCopyEonCheckpoint> native_post_descriptor_first_copy;
    std::optional<DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint> native_post_descriptor_copy_loop;
    std::optional<DeuterosAmigaPostCopyDescriptorEonCheckpoint> native_post_copy_descriptor;
    std::optional<DeuterosAmigaPostCopyReturnEonCheckpoint> native_post_copy_return;
    std::optional<DeuterosAmigaRepeatedTitlePassEonCheckpoint> native_repeated_title_pass;
    std::optional<DeuterosAmigaRepeatedInitializerEonCheckpoint> native_repeated_initializer;
    std::optional<DeuterosAmigaNestedInitializerPassEonCheckpoint> native_nested_initializer_pass;
    std::optional<DeuterosAmigaNestedPaletteEonCheckpoint> native_nested_palette;
    std::optional<DeuterosAmigaNestedTitleDescriptorEonCheckpoint> native_nested_title_descriptor;
    std::optional<DeuterosAmigaNestedTitleReturnEonCheckpoint> native_nested_title_return;
    std::optional<DeuterosAmigaNestedTitleRecordsEonCheckpoint> native_nested_title_records;
    std::optional<DeuterosAmigaNestedTitleUpdateEonCheckpoint> native_nested_title_update;
    std::optional<DeuterosAmigaNestedTitleStateEonCheckpoint> native_nested_title_state;
    std::optional<DeuterosAmigaNestedTitleCallbackEonCheckpoint> native_nested_title_callback;
    std::optional<DeuterosAmigaCallbackSelectorEonCheckpoint> native_callback_selector;
    std::optional<DeuterosAmigaCallbackCopyPassEonCheckpoint> native_callback_copy_pass;
    std::optional<DeuterosAmigaCallbackCursorEonCheckpoint> native_callback_cursor;
    std::optional<DeuterosAmigaCallbackNumericEonCheckpoint> native_callback_numeric;
    std::optional<DeuterosAmigaCallbackNumericRenderEonCheckpoint> native_callback_numeric_render;
    std::optional<DeuterosAmigaCallbackSeparatorEonCheckpoint> native_callback_separator;
    std::optional<DeuterosAmigaCallbackSecondFieldEonCheckpoint> native_callback_second_field;
    std::optional<DeuterosAmigaCallbackSecondRenderEonCheckpoint> native_callback_second_render;
    std::optional<DeuterosAmigaCallbackThirdFieldEonCheckpoint> native_callback_third_field;
    std::optional<DeuterosAmigaCallbackOuterReturnEonCheckpoint> native_callback_outer_return;
    std::optional<DeuterosAmigaCallbackOuterShiftEonCheckpoint> native_callback_outer_shift;
    std::optional<DeuterosAmigaCallbackGuardEonCheckpoint> native_callback_guard;
    std::optional<DeuterosAmigaCallbackGuardValueEonCheckpoint> native_callback_guard_value;
    std::optional<DeuterosAmigaCallbackPalettePrefixEonCheckpoint> native_callback_palette_prefix;
    std::optional<DeuterosAmigaCallbackPaletteGenerateEonCheckpoint> native_callback_palette_generate;
    std::optional<DeuterosAmigaCallbackRecordInitEonCheckpoint> native_callback_record_init;
    std::optional<DeuterosAmigaCallbackGroupsEonCheckpoint> native_callback_groups;
    std::optional<DeuterosAmigaCallbackModeBranchEonCheckpoint> native_callback_mode_branch;
    std::optional<DeuterosAmigaCallbackModeDispatchEonCheckpoint> native_callback_mode_dispatch;
    std::optional<DeuterosAmigaCallbackModeTextPrefixEonCheckpoint> native_callback_mode_text_prefix;
    std::optional<DeuterosAmigaCallbackModeTextRenderEonCheckpoint> native_callback_mode_text_render;
    std::optional<DeuterosAmigaCallbackPostTextInputEonCheckpoint> native_callback_post_text_input;
    std::optional<DeuterosAmigaCallbackPostTextDispatchEonCheckpoint> native_callback_post_text_dispatch;
    std::optional<DeuterosAmigaCallbackSelectorReturnEonCheckpoint> native_callback_selector_return;
    std::optional<DeuterosAmigaCallbackButtonPrefixEonCheckpoint> native_callback_button_prefix;
    std::optional<DeuterosAmigaModeSixPanelEon> native_mode_six_panel;
    std::optional<DeuterosAmigaModeSixBayHitEon> native_mode_six_bay_hit;
    std::optional<DeuterosAmigaModeSixBayHighlightEon> native_mode_six_bay_highlight;
    std::optional<DeuterosAmigaBaySelectionEon> native_mode_six_bay_selection;
    std::optional<DeuterosAmigaCallbackActionEntryEonCheckpoint> native_callback_action_entry;
    std::optional<DeuterosAmigaCallbackActionPlanarEonCheckpoint> native_callback_action_planar;
    std::optional<DeuterosAmigaActionButtonEonCheckpoint> native_callback_action_wait;
    std::optional<DeuterosAmigaActionResumeEonCheckpoint> native_callback_action_resume;
    std::optional<DeuterosAmigaActionReturnEonCheckpoint> native_callback_action_return;
    std::optional<DeuterosAmigaActionPackedTextEonCheckpoint> native_callback_action_packed_text;
    std::optional<DeuterosAmigaActionLabelEonCheckpoint> native_callback_action_label;
    std::optional<DeuterosAmigaActionInputReturnEonCheckpoint> native_callback_action_input_return;
    std::optional<DeuterosAmigaHoverHighlightEonCheckpoint> native_callback_hover_highlight;
    bool native_callback_palette_waiting_for_pulse = false;
    std::optional<DeuterosAmigaTitleDiskIdentityEonCheckpoint> native_title_disk_identity;
    std::string title_stage_sha256;
    DeuterosAmigaTitleExecBoundaryCheckpoint exec;
    std::optional<DeuterosAmigaTitleExecCompatibilityCheckpoint>
        native_exec_compatibility;
    std::optional<DeuterosAmigaGraphicsEonCheckpoint>
        native_graphics_compatibility;
    std::optional<DeuterosAmigaPostExecGraphicsEonCheckpoint>
        native_post_exec_graphics_compatibility;
    std::optional<DeuterosAmigaTitleStartupEonCheckpoint>
        native_title_startup_compatibility;
    std::optional<DeuterosAmigaTitleInitializerEonCheckpoint>
        native_title_initializer_compatibility;
    std::optional<DeuterosAmigaTitlePlanarCommandEonCheckpoint>
        native_title_planar_candidate;
    std::optional<DeuterosAmigaTitlePlanarRunEonCheckpoint> native_title_planar_run;
    std::optional<DeuterosAmigaEarthCityPlanarEonResult> native_earth_city_planar;
    std::optional<DeuterosAmigaEarthCityPostPlanarEonResult> native_earth_city_post_planar;
    std::optional<DeuterosAmigaEarthCityAfterCopyEonResult> native_earth_city_after_copy;
    std::optional<DeuterosAmigaEarthCityAfterDescriptorEonResult> native_earth_city_after_descriptor;
    std::optional<DeuterosAmigaEarthCityAfterUpdateEonResult> native_earth_city_after_update;
    std::optional<DeuterosAmigaEarthCityCallbackSelectorEonResult> native_earth_city_callback_selector;
    std::optional<DeuterosAmigaEarthCityCallbackReturnEonResult> native_earth_city_callback_return;
    std::optional<DeuterosAmigaEarthCityInputGateEonResult> native_earth_city_input_gate;
    std::optional<DeuterosAmigaEarthCityDispatchEonResult> native_earth_city_dispatch;
    std::optional<DeuterosAmigaEarthCityHoverEonResult> native_earth_city_hover;
    std::optional<DeuterosAmigaEarthCityClickEonResult> native_earth_city_click;
    std::optional<DeuterosAmigaEarthCityReleasedSelectorEonResult> native_earth_city_released_selector;
    std::optional<DeuterosAmigaResearchClickEon> native_research_click;
    std::optional<DeuterosAmigaResearchDescriptorMotionEon> native_research_descriptor_motion;
    std::optional<DeuterosResearchDescriptorServiceEon> native_research_descriptor_service;
    std::optional<DeuterosAmigaResearchEntryEon> native_research_entry;
    std::optional<DeuterosAmigaResearchPaletteEon> native_research_palette;
    std::optional<DeuterosAmigaResearchFirstViewEon> native_research_first_view;
    std::optional<DeuterosAmigaResearchSecondViewEon> native_research_second_view;
    std::optional<DeuterosAmigaResearchThirdViewEon> native_research_third_view;
    std::optional<DeuterosAmigaResearchFourthViewEon> native_research_fourth_view;
    std::optional<DeuterosAmigaResearchBufferBlitEon> native_research_buffer_blit;
    std::optional<DeuterosAmigaResearchStatusPrefixEon> native_research_status_prefix;
    std::optional<DeuterosAmigaResearchStatusRenderEon> native_research_status_render;
    std::optional<DeuterosAmigaResearchStatusReturnEon> native_research_status_return;
    std::optional<DeuterosAmigaResearchStatusBlitEon> native_research_status_blit;
    std::optional<DeuterosAmigaResearchStatusMarkerEon> native_research_status_marker;
    std::optional<DeuterosAmigaResearchStatusZeroReturnEon> native_research_status_zero_return;
    std::optional<DeuterosResearchStatusNoneEon> native_research_status_none;
    std::optional<DeuterosResearchNamedTeamStatusEon> native_research_named_team_status;
    std::optional<DeuterosResearchDescriptorStatusTailEon> native_research_descriptor_tail;
    std::optional<DeuterosResearchAfterNoneEon> native_research_after_none;
    std::optional<DeuterosResearchAfterNoneMarkerEon> native_research_after_none_marker;
    std::optional<DeuterosResearchMarkerTextEon> native_research_marker_first_text, native_research_marker_second_text;
    std::optional<DeuterosResearchMarkerProgressEon> native_research_marker_progress;
    std::optional<DeuterosResearchMarkerSuffixTextEon> native_research_marker_suffix_text;
    std::optional<DeuterosAmigaResearchActionReturnEon> native_research_action_return;
    std::optional<DeuterosAmigaResearchChangedDisplayEon> native_research_changed_display;
    std::optional<DeuterosAmigaResearchInputWaitEon> native_research_input_wait;
    std::optional<DeuterosAmigaResearchSelectorEon> native_research_selector;
    std::optional<DeuterosAmigaResearchAlternateDispatchEon> native_research_alternate_dispatch;
    std::optional<DeuterosAmigaResearchHoverLoopEon> native_research_hover_loop;
    std::optional<DeuterosAmigaResearchHoverClickEon> native_research_hover_click;
    std::optional<DeuterosAmigaResearchStatusPrefixEon> native_research_after_none_restart_prefix;
    std::optional<DeuterosAmigaNewsBulletinsActionEonResult> native_news_bulletins_action;
    std::optional<DeuterosAmigaNewsBulletinsDrawEonResult> native_news_bulletins_draw;
    std::optional<DeuterosAmigaNewsBulletinsPanelEonResult> native_news_bulletins_panel;
    std::optional<DeuterosAmigaNewsBulletinsPaletteEonResult> native_news_bulletins_palette;
    std::optional<DeuterosAmigaNewsBulletinsSelectorEonResult> native_news_bulletins_selector;
    std::optional<DeuterosAmigaPostPlanarDescriptorEonResult> native_news_bulletins_descriptor;
    std::optional<DeuterosAmigaPostDescriptorCopyLoopEonResult> native_news_bulletins_copy_loop;
    std::optional<DeuterosAmigaPostCopyDescriptorEonResult> native_news_bulletins_post_copy;
    std::optional<DeuterosAmigaNewsBulletinsReturnEonResult> native_news_bulletins_return;
    std::optional<DeuterosAmigaNewsBulletinsPanelUpdateEonResult> native_news_bulletins_panel_update;
    std::optional<DeuterosAmigaNewsBulletinsPanelDrawEonResult> native_news_bulletins_panel_draw;
    std::optional<DeuterosAmigaNewsBulletinsReportSourceEonResult> native_news_bulletins_report_source;
    std::optional<DeuterosAmigaNewsPostPanelEonResult> native_news_post_panel;
    std::optional<DeuterosAmigaNewsBulletinsReportRenderEonResult> native_news_bulletins_report_render;
    std::optional<DeuterosAmigaNewsPostReportEonResult> native_news_post_report;
    std::optional<DeuterosAmigaNewsPostPlanarEonResult> native_news_post_planar;
    std::optional<DeuterosAmigaNewsPostPlanarLoopEonResult> native_news_post_planar_loop;
    std::optional<DeuterosAmigaNewsPostPlanarTerminatorEonResult> native_news_post_planar_terminator;
    std::optional<DeuterosAmigaNewsPostClearSetupEonResult> native_news_post_clear_setup;
    std::optional<DeuterosAmigaNewsBltBitMapEonResult> native_news_blt_bitmap;
    std::optional<DeuterosAmigaNewsWaitBlitEonResult> native_news_wait_blit;
    std::optional<DeuterosAmigaNewsWaitReturnEonResult> native_news_wait_return;
    std::optional<DeuterosAmigaNewsWaitModeEonResult> native_news_wait_mode;
    std::optional<DeuterosAmigaActionReturnEonResult> native_news_wait_stream;
    std::optional<DeuterosAmigaNewsWaitInputEonResult> native_news_wait_input;
    std::optional<DeuterosAmigaActionPackedTextEonResult> native_news_wait_packed;
    std::optional<DeuterosAmigaActionLabelEonResult> native_news_wait_label;
    std::optional<DeuterosAmigaNewsWaitDispatchEonResult> native_news_wait_dispatch;
    std::optional<DeuterosAmigaNewsWaitSelectorEonResult> native_news_wait_selector;
    std::optional<DeuterosAmigaNewsWaitActionReturnEonResult> native_news_wait_action_return;
    std::optional<DeuterosAmigaNewsActionWaitEonResult> native_news_action_wait;
    std::optional<DeuterosAmigaTrainingEntryEonResult> native_training_entry;
    std::optional<DeuterosAmigaProductionEntryPrefixEon> native_production_entry;
    std::optional<DeuterosAmigaProductionPaletteEonResult> native_production_palette;
    std::optional<DeuterosAmigaProductionFirstViewEon> native_production_first_view;
    std::optional<DeuterosAmigaProductionSecondViewEon> native_production_second_view;
    std::optional<DeuterosAmigaProductionThirdViewEon> native_production_third_view;
    std::optional<DeuterosAmigaProductionStatusPrefixEon> native_production_status_prefix;
    std::optional<DeuterosAmigaProductionStatusRenderEon> native_production_status_render;
    std::optional<DeuterosAmigaProductionStatusReturnEon> native_production_status_return;
    std::optional<DeuterosAmigaProductionStatusFieldEon> native_production_status_field;
    std::optional<DeuterosAmigaProductionStatusControlEon> native_production_status_control;
    std::optional<DeuterosAmigaProductionStatusGlyphEon> native_production_status_glyph;
    std::optional<DeuterosAmigaProductionStatusSpacingEon> native_production_status_spacing;
    std::optional<DeuterosAmigaProductionStatusPositionReturnEon> native_production_status_position_return;
    std::optional<DeuterosAmigaProductionStatusNextFieldEon> native_production_status_next_field;
    std::optional<DeuterosAmigaProductionStatusKnownTextEon> native_production_status_known_text;
    std::optional<DeuterosAmigaProductionStatusLayoutEon> native_production_status_layout;
    std::optional<DeuterosAmigaProductionStatusLayoutGraphicsEon> native_production_status_layout_graphics;
    std::optional<DeuterosAmigaProductionStatusLayoutReturnEon> native_production_status_layout_return;
    std::optional<DeuterosAmigaTrainingPaletteEonResult> native_training_palette;
    std::optional<DeuterosAmigaTrainingViewEonResult> native_training_view;
    std::optional<DeuterosAmigaTrainingOffscreenEonResult> native_training_offscreen;
    std::optional<DeuterosAmigaTrainingConditionalEonResult> native_training_conditional;
    std::optional<DeuterosAmigaTrainingBlitEonResult> native_training_blit;
    std::optional<DeuterosAmigaTrainingReturnEonResult> native_training_return;
    std::optional<DeuterosAmigaTrainingControlTextEonResult> native_training_control_text;
    std::optional<DeuterosAmigaTrainingNumbersEonResult> native_training_numbers;
    std::optional<DeuterosAmigaTrainingCompleteEonResult> native_training_complete;
    std::optional<DeuterosAmigaTrainingModeReturnEonResult> native_training_mode_return;
    std::optional<DeuterosAmigaChangedModeStreamEonResult> native_training_changed_mode_stream;
    std::optional<DeuterosAmigaTrainingPackedTextEonResult> native_training_packed_text;
    std::optional<DeuterosAmigaPackedLabelEonResult> native_training_packed_label;
    std::optional<DeuterosAmigaActionInputReturnEonCheckpoint> native_training_input_wait;
    std::optional<DeuterosAmigaTrainingGraphicsReturnEonResult> native_training_graphics_return;
    std::optional<DeuterosAmigaTrainingControlSelectionEonResult> native_training_control_selection;
    std::optional<DeuterosAmigaTrainingControlHighlightEonResult> native_training_control_highlight;
    std::optional<DeuterosAmigaTrainingControlDispatchEonResult> native_training_control_dispatch;
    std::optional<DeuterosAmigaTrainingSlotSixEonResult> native_training_slot_six;
    std::optional<DeuterosAmigaTrainingSlotSixPaletteEonResult> native_training_slot_six_palette;
    std::optional<DeuterosAmigaTrainingSlotSixReturnEonResult> native_training_slot_six_return;
    std::optional<DeuterosAmigaTrainingAdjustmentEonResult> native_training_adjustment;
    std::optional<DeuterosAmigaTrainingAdjustmentRedrawEonResult> native_training_adjustment_redraw;
    std::optional<DeuterosAmigaTrainingHeldRepeatEonResult> native_training_held_repeat;
    std::optional<DeuterosAmigaInputDeviceEonCheckpoint>
        native_input_device_compatibility;
    std::optional<DeuterosAmigaInputSelectionEonCheckpoint>
        native_input_selection_compatibility;
    std::optional<DeuterosAmigaResponseQueueEonCheckpoint>
        native_response_queue_compatibility;
    std::optional<DeuterosAmigaFindTaskEonCheckpoint>
        native_find_task_compatibility;
    std::optional<DeuterosAmigaAddPortEonCheckpoint>
        native_add_port_compatibility;
    std::optional<DeuterosAmigaTrackdiskEonCheckpoint>
        native_trackdisk_compatibility;
    std::optional<DeuterosAmigaTitleOpenLibraryBoundaryCheckpoint> open_library;
    bool custom_chip_boundary_present = false;
    std::size_t observed_custom_chip_write_count = 0;
    bool custom_chip_complete = false;
    bool callback_exec_return_observed = false;
    bool service_setup_boundary_armed = false;
    std::optional<DeuterosAmigaTitleServiceSetupLocalPlan> service_setup_local_plan;
    std::optional<DeuterosAmigaTitleSecondServiceLocalPlan> second_service_local_plan;
    std::optional<DeuterosAmigaTitleThirdServiceLocalPlan> third_service_local_plan;
    std::optional<DeuterosAmigaTitleFourthServiceLocalPlan> fourth_service_local_plan;
    std::optional<DeuterosAmigaTitleFifthServiceLocalPlan> fifth_service_local_plan;
    std::optional<DeuterosAmigaMainStageLoopPrepareBodyPlan> main_stage_loop_prepare;
    std::optional<DeuterosAmigaMainStageLoopGraphicsPlan> main_stage_loop_graphics;
    std::optional<DeuterosAmigaSchedulerViewPrefixEon> native_scheduler_view_prefix;
    std::array<std::optional<DeuterosAmigaViewportPaletteEon>,2> native_viewport_palettes;
    std::optional<DeuterosAmigaMainStageAudioSetupPlan> main_stage_audio_setup;
    std::optional<std::uint16_t> main_stage_initial_resource_index;
    DeuterosAmigaMainStageState main_stage_state =
        DeuterosAmigaMainStageState::awaiting_profile_two_bootstrap;
    std::uint64_t last_command_sequence = 0;
    std::uint32_t stop_before_address = 0;
};
struct DeuterosAmigaTitleDependencyObservationResult {
    bool accepted=false;
    std::string error;
    std::optional<DeuterosAmigaTitleSelectorDispatchPlan> selector_dispatch;
    DeuterosAmigaTitleDependencyObservationResult() = default;
    DeuterosAmigaTitleDependencyObservationResult(bool accepted_value, std::string error_value)
        : accepted(accepted_value), error(std::move(error_value)) {}
};
struct DeuterosAmigaMainStageDriveResult {
    bool accepted = false;
    std::uint32_t steps = 0;
    bool awaiting_external_observation = false;
    bool step_limit_reached = false;
    // A native driver never fabricates the next ABI/input/device result.
    // Report the exact recovered instruction boundary so callers can surface
    // useful diagnostics without inspecting mutable coordinator internals.
    std::uint32_t stop_before_address = 0;
    std::string error;
};

enum class DeuterosAmigaVblankTickStatus : std::uint8_t {
    not_applicable,
    stale_generation,
    waiting_for_registration,
    tick_applied,
    pending_audio_service,
    rejected,
};

struct DeuterosAmigaVblankTickResult {
    DeuterosAmigaVblankTickStatus status = DeuterosAmigaVblankTickStatus::not_applicable;
    std::uint64_t generation = 0;
    std::uint64_t tick_index = 0;
    std::uint32_t counter_before = 0;
    std::uint32_t counter_after = 0;
    std::uint32_t stop_before_address = 0;
    bool palette_updated = false;
    bool title_counter_only = false;
    bool recovery_counter_applied = false;
    bool title_button_timer_applied = false;
    bool title_clock_prefix_applied = false;
    bool title_clock_status_applied = false;
    bool title_training_repeat_applied = false;
    bool audio_service_pending = false;
    bool audio_service_dispatched = false;
    std::array<std::uint16_t, 2> audio_dma_write_intents{};
    std::array<DeuterosAmigaOwnedAudioResult::ChannelRegisters, 4>
        audio_channel_register_intents{};
    struct HardwareIntent {
        std::uint32_t address = 0;
        MemoryTransferElementWidth width = MemoryTransferElementWidth::byte;
        std::uint32_t value = 0;
    };
    std::vector<HardwareIntent> audio_hardware_intents;
    std::string error;
};

// Result of an explicitly requested, hypothetical interrupt-worker scenario.
// This is a copy-only diagnostic: the ordered writes are intents and are
// never applied to native memory or hardware.
struct DeuterosAmigaWorkerScenarioResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::string scenario_label;
    std::string worker_sha256;
    std::uint32_t memory_base_address = 0;
    std::vector<DeuterosAmigaInterruptRegisterWrite> register_writes;
};

// Entry receipt for one externally observed call to the installed $224cc
// handler's worker. Its nested BSR must have placed $224ee at the observed
// A7 before execution reaches $22816.
struct DeuterosAmigaInterruptWorkerEntryObservation {
    std::uint64_t generation = 0;
    std::uint64_t trace_sequence = 0;
    std::uint32_t instruction_address = 0;
    std::uint32_t stack_pointer = 0;
    std::array<std::uint8_t, 4> return_address_bytes{};
};

struct DeuterosAmigaInterruptWorkerObservationResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint64_t trace_sequence = 0;
    std::string worker_sha256;
    std::size_t memory_byte_writes = 0;
    // Raw ordered custom-register values emitted by the bounded translation.
    // They are not a device effect, playback receipt, or interrupt cadence.
    std::vector<DeuterosAmigaInterruptRegisterWrite> register_writes;
};
enum class DeuterosAmigaSessionStopReason {
    external_observation,
    eon_compatibility_boundary,
    step_limit,
    failed,
    inactive,
};
struct DeuterosAmigaSessionDriveResult {
    bool accepted = false;
    std::uint32_t steps = 0;
    DeuterosAmigaSessionStopReason stop_reason = DeuterosAmigaSessionStopReason::inactive;
    std::uint32_t stop_before_address = 0;
    std::string error;
};

// Native Millennium DOS scheduler result.  It deliberately reports a typed
// stop before any ABI, BIOS, vector, far-memory or input boundary; those
// observations remain outside the compatibility service.
enum class MillenniumDosSessionStopReason {
    external_observation,
    eon_compatibility_boundary,
    step_limit,
    failed,
    inactive,
};
enum class MillenniumDosTitleExternalObservationKind {
    private_interrupt_result,
    dos_vector_result,
    setup_bios_result,
    far_words,
    far_word,
    far_byte,
    palette_bios_result,
};
// Value-only description of the next admitted title fact.  It intentionally
// contains no register, memory, file or device result: diagnostics may name
// a boundary but cannot turn it into synthetic runtime input.
struct MillenniumDosTitleExternalObservationRequirement {
    MillenniumDosTitleExternalObservationKind kind =
        MillenniumDosTitleExternalObservationKind::far_byte;
    std::uint16_t instruction_address = 0;
    std::uint16_t source_segment = 0;
    std::uint16_t source_offset = 0;
    std::uint16_t element_width = 0;
    std::uint16_t title_library_segment = 0;
    std::uint32_t title_library_cursor = 0;
    std::uint16_t title_library_first_read_count = 0;
    std::uint8_t descriptor_selected_mode = 0;
    unsigned descriptor_loop_iteration = 0;
    bool descriptor_loop_owned = false;
};
struct MillenniumDosSessionDriveResult {
    bool accepted = false;
    std::uint32_t steps = 0;
    MillenniumDosSessionStopReason stop_reason =
        MillenniumDosSessionStopReason::inactive;
    std::optional<MillenniumDosTitleInitializationState> title_state;
    std::optional<MillenniumDosTitleExternalObservationRequirement>
        external_observation_requirement;
    std::uint16_t stop_before_address = 0;
    std::string error;
    std::optional<MillenniumDosTitleInt15EonNoCassetteResult>
        eon_setup_int15_no_cassette;
    struct P00CodecOutput {
        std::uint16_t segment = 0;
        std::uint16_t offset = 0;
        std::uint32_t pixel_count = 0;
        std::string pixels_sha256;
    };
    std::optional<P00CodecOutput> eon_p00_codec_output;
    struct EgaPlanarOutput {
        std::uint16_t segment = 0;
        std::uint16_t offset = 0;
        std::uint16_t transform_width = 0;
        std::uint16_t transform_height = 0;
        std::uint16_t plane_stride = 0;
        std::uint32_t byte_count = 0;
        unsigned descriptor_iteration = 0;
        std::uint32_t lookup_file_offset = 0;
        std::string bytes_sha256;
    };
    std::optional<EgaPlanarOutput> eon_ega_planar_output;
    std::vector<EgaPlanarOutput> eon_ega_planar_outputs;
    std::uint16_t title_library_segment = 0;
    std::uint32_t title_library_cursor = 0;
    std::uint16_t title_library_first_read_count = 0;
    std::uint8_t descriptor_selected_mode = 0;
    unsigned descriptor_loop_iteration = 0;
    bool descriptor_loop_owned = false;
};

// A tagged envelope around one already-existing deterministic session driver.
// It deliberately does not normalize platform stop reasons, addresses, or
// checkpoints: callers must inspect the populated platform result.  The
// envelope simply lets a front end advance the currently active native
// session without guessing which recovered platform driver owns it.
enum class ActiveNativeSessionDriver {
    unavailable,
    millennium_dos,
    millennium_amiga,
    millennium_atari,
    deuteros_amiga,
    deuteros_atari,
};
struct ActiveNativeSessionDriveResult {
    ActiveNativeSessionDriver driver = ActiveNativeSessionDriver::unavailable;
    std::optional<MillenniumDosSessionDriveResult> millennium_dos;
    std::optional<DeuterosAmigaSessionDriveResult> deuteros_amiga;
    std::string error;
    bool boundary_reached = false;

    [[nodiscard]] bool accepted() const {
        return millennium_dos ? millennium_dos->accepted
             : deuteros_amiga ? deuteros_amiga->accepted : boundary_reached;
    }
};

// Media-safe facts for the exact Deuteros Atari ST bootstrap boundary.  The
// retained prefixes are only local copy/entry results; this DTO cannot select
// a protected state, issue Floprd, or cross the unrecovered XBIOS boundary.
struct DeuterosAtariBootstrapPresentationSnapshot {
    DeuterosAtariBootstrapCheckpoint checkpoint;
    std::size_t first_stage_disk_offset = 0;
    std::size_t first_stage_length = 0;
    DeuterosAtariFirstStageCopyExecutionPrefix copy_execution;
    DeuterosAtariSecondStageEntryExecutionPrefix entry_execution;
};

// Immutable, static Millennium Amiga bootstrap provenance. It contains the
// exact read-only load ranges and caller-side handoff facts, never a decoded
// first stage, an Amiga OS result, input, or runnable execution state.
struct MillenniumAmigaBootstrapPresentationSnapshot {
    MillenniumAmigaLoadPlan plan;
    MillenniumAmigaBootstrapOpaqueInvocationBoundary opaque_invocation_boundary;
    MillenniumAmigaFirstStageEntryBoundary first_stage_entry_boundary;
};
struct MillenniumAmigaBootstrapRelocatorObservation { std::uint64_t sequence=0; std::uint32_t instruction_address=0; std::uint32_t source_or_target_address=0; std::uint8_t value=0; };
struct MillenniumAmigaBootstrapRelocatorObservationResult { bool accepted=false; std::string error; };
struct MillenniumAmigaFirstStageEntryObservation {
    std::uint64_t sequence=0;
    MillenniumAmigaFirstStageRegisterObservation registers;
};
struct MillenniumAmigaFirstStageIllegalHandlerObservation {
    std::uint64_t sequence=0;
    MillenniumAmigaFirstStageIllegalObservation exception;
};
struct MillenniumAmigaSecondIllegalHandlerObservation {
    std::uint64_t sequence=0;
    MillenniumAmigaSecondIllegalObservation exception;
};
struct MillenniumAmigaFirstTraceHandlerObservation {
    std::uint64_t sequence=0;
    MillenniumAmigaFirstTraceObservation exception;
};
struct MillenniumAmigaTraceBranchChainRuntimeObservation {
    std::uint64_t sequence=0;
    MillenniumAmigaTraceBranchChainObservation trace;
};
struct MillenniumAmigaTraceRegisterPrefixRuntimeObservation {std::uint64_t sequence=0;MillenniumAmigaTraceRegisterPrefixObservation trace;};
struct MillenniumAmigaBusErrorRuntimeObservation {std::uint64_t sequence=0;MillenniumAmigaBusErrorObservation exception;};
struct MillenniumAmigaCustomChipExecRuntimeObservation {std::uint64_t sequence=0;MillenniumAmigaCustomChipExecBaseObservation hardware_and_exec_base;};
struct MillenniumAmigaExecTransitionRuntimeObservation {std::uint64_t sequence=0;MillenniumAmigaExecTransitionObservation returns;};
struct MillenniumAmigaOpenGraphicsRuntimeObservation {std::uint64_t sequence=0;MillenniumAmigaOpenGraphicsObservation service;};
struct MillenniumAmigaAllocationRuntimeObservation {std::uint64_t sequence=0;MillenniumAmigaAllocationObservation allocation;};
struct MillenniumAmigaGraphicsInitializationRuntimeObservation {std::uint64_t sequence=0;MillenniumAmigaGraphicsInitializationObservation services;};
struct MillenniumAmigaViewServiceRuntimeObservation {std::uint64_t sequence=0;MillenniumAmigaViewServiceObservation services;};
struct MillenniumAmigaInterruptControlRuntimeObservation {std::uint64_t sequence=0;MillenniumAmigaInterruptControlObservation control;};
struct MillenniumAmigaViewportRuntimeObservation {
    std::uint64_t sequence = 0;
    MillenniumAmigaViewportExecBaseObservation exec;
};
struct MillenniumAmigaViewportReturnRuntimeObservation {
    std::uint64_t sequence = 0;
    MillenniumAmigaViewportReturnObservation service;
};
struct MillenniumAmigaViewportIoReturnRuntimeObservation {
    std::uint64_t sequence = 0;
    MillenniumAmigaViewportIoReturnObservation service;
};
struct MillenniumAmigaNextCallRuntimeObservation {
    std::uint64_t sequence = 0;
    MillenniumAmigaNextCallObservation call;
};
struct MillenniumAmigaNextCalleeRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaNestedCallRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0, a3 = 0;
};
struct MillenniumAmigaNestedInitRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaAudioInitRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaNestedReturnRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaTableGateRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaTableRowRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaTableLoopRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaTableFinishRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaTableReturnRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaDisplaySelectRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
    std::uint16_t d0 = 0;
};
struct MillenniumAmigaDisplayInitRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaDisplayPointerRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaDisplayModeRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaDisplayRowRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaDisplayLoopRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaDisplayFinishRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaDisplayReturnRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0, stack_pointer = 0;
};
struct MillenniumAmigaInterruptServerRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaInterruptReturnRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsUnpackRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsPacketsRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsNextPacketsRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsWordPacketsRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsRowPacketRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsLiteralPacketRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsSecondRowPacketRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsThirdRowPacketsRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsFourthRowPacketsRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsFifthSixthRowsRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsLongRepeatRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaGraphicsFullUnpackRuntimeObservation {
    std::uint64_t sequence = 0;
    std::uint32_t entry = 0;
};
struct MillenniumAmigaPaletteTransitionRuntimeObservation {
    std::uint64_t sequence=0;
    std::uint32_t entry=0;
};
struct MillenniumAmigaPaletteServiceReturnRuntimeObservation {
    std::uint64_t sequence=0;
    std::uint32_t entry=0;
};
struct MillenniumAmigaPaletteFinalCallRuntimeObservation {
    std::uint64_t sequence=0;
    std::uint32_t entry=0;
};
struct MillenniumAmigaPaletteWaitInterruptRuntimeObservation {
    std::uint64_t sequence=0;
    std::uint32_t entry=0;
};
struct MillenniumAmigaBootstrapRelocatorCheckpoint {
    std::uint64_t generation=0;
    MillenniumAmigaBootstrapRelocatorState state=MillenniumAmigaBootstrapRelocatorState::awaiting_overread_byte;
    MillenniumAmigaBootstrapRelocatorBoundary boundary;
    std::size_t admitted_copy_effect_count=0;
    MillenniumAmigaBootstrapCustomChipEffect custom_chip_effect;
    std::uint32_t final_a3=0, final_a5=0, final_d1=0;
    std::size_t materialized_first_stage_byte_count=0;
    std::string first_stage_sha256;
    std::optional<MillenniumAmigaFirstStageEntryExecution> first_stage_entry_execution;
    std::optional<MillenniumAmigaFirstStageIllegalExecution> first_stage_illegal_execution;
    std::optional<MillenniumAmigaSecondIllegalExecution> second_illegal_execution;
    std::optional<MillenniumAmigaFirstTraceExecution> first_trace_execution;
    std::optional<MillenniumAmigaTraceBranchChainExecution> trace_branch_chain_execution;
    std::optional<MillenniumAmigaTraceRegisterPrefixExecution> trace_register_prefix_execution;
    std::optional<MillenniumAmigaBusErrorPrefixExecution> bus_error_prefix_execution;
    std::optional<MillenniumAmigaCustomChipExecPrefixExecution> custom_chip_exec_prefix_execution;
    std::optional<MillenniumAmigaExecTransitionExecution> exec_transition_execution;
    std::optional<MillenniumAmigaOpenGraphicsExecution> open_graphics_execution;
    std::optional<MillenniumAmigaAllocationConsumerExecution> allocation_consumer_execution;
    std::optional<MillenniumAmigaGraphicsInitializationExecution> graphics_initialization_execution;
    std::optional<MillenniumAmigaViewServiceExecution> view_service_execution;
    std::optional<MillenniumAmigaInterruptControlExecution> interrupt_control_execution;
    std::optional<MillenniumAmigaViewportSetupPrefix> viewport_setup_execution;
    std::optional<MillenniumAmigaViewportReturnPrefix> viewport_return_execution;
    std::optional<MillenniumAmigaViewportIoPrefix> viewport_io_execution;
    MillenniumAmigaViewportColorState viewport_color_state;
    std::optional<MillenniumAmigaViewportIoReturnPrefix> viewport_io_return_execution;
    std::optional<MillenniumAmigaNextCallPrefix> next_call_execution;
    std::optional<MillenniumAmigaNextCalleePrefix> next_callee_execution;
    std::optional<MillenniumAmigaNestedCallPrefix> nested_call_execution;
    std::optional<MillenniumAmigaNestedInitPrefix> nested_init_execution;
    std::optional<MillenniumAmigaAudioInitPrefix> audio_init_execution;
    std::optional<MillenniumAmigaNestedReturnPrefix> nested_return_execution;
    std::optional<MillenniumAmigaTableGatePrefix> table_gate_execution;
    std::optional<MillenniumAmigaTableRowPrefix> table_row_execution;
    std::optional<MillenniumAmigaTableLoopPrefix> table_loop_execution;
    std::optional<MillenniumAmigaTableFinishPrefix> table_finish_execution;
    std::optional<MillenniumAmigaTableReturnPrefix> table_return_execution;
    std::optional<MillenniumAmigaDisplaySelectPrefix> display_select_execution;
    std::optional<MillenniumAmigaDisplayInitPrefix> display_init_execution;
    std::optional<MillenniumAmigaDisplayPointerPrefix> display_pointer_execution;
    std::optional<MillenniumAmigaDisplayModePrefix> display_mode_execution;
    std::optional<MillenniumAmigaDisplayRowPrefix> display_row_execution;
    std::optional<MillenniumAmigaDisplayLoopPrefix> display_loop_execution;
    std::optional<MillenniumAmigaDisplayFinishPrefix> display_finish_execution;
    std::optional<MillenniumAmigaDisplayReturnPrefix> display_return_execution;
    std::optional<MillenniumAmigaInterruptServerPrefix> interrupt_server_execution;
    std::optional<MillenniumAmigaInterruptReturnPrefix> interrupt_return_execution;
    std::optional<MillenniumAmigaGraphicsUnpackPrefix> graphics_unpack_execution;
    std::optional<MillenniumAmigaGraphicsUnpackPackets> graphics_unpack_packets_execution;
    std::optional<MillenniumAmigaGraphicsUnpackNextPackets> graphics_unpack_next_packets_execution;
    std::optional<MillenniumAmigaGraphicsUnpackWordPackets> graphics_unpack_word_packets_execution;
    std::optional<MillenniumAmigaGraphicsUnpackRowPacket> graphics_unpack_row_packet_execution;
    std::optional<MillenniumAmigaGraphicsUnpackLiteralPacket> graphics_unpack_literal_packet_execution;
    std::optional<MillenniumAmigaGraphicsUnpackSecondRowPacket> graphics_unpack_second_row_packet_execution;
    std::optional<MillenniumAmigaGraphicsUnpackThirdRowPackets> graphics_unpack_third_row_packets_execution;
    std::optional<MillenniumAmigaGraphicsUnpackFourthRowPackets> graphics_unpack_fourth_row_packets_execution;
    std::optional<MillenniumAmigaGraphicsUnpackFifthSixthRows> graphics_unpack_fifth_sixth_rows_execution;
    std::optional<MillenniumAmigaGraphicsUnpackLongRepeat> graphics_unpack_long_repeat_execution;
    std::optional<MillenniumAmigaFullUnpack> graphics_unpack_full_execution;
    std::optional<MillenniumAmigaPaletteTransitionPrefix> palette_transition_execution;
    std::optional<MillenniumAmigaPaletteServiceReturn> palette_service_return_execution;
    std::optional<MillenniumAmigaPaletteFinalCall> palette_final_call_execution;
    std::optional<MillenniumAmigaPaletteWaitInterrupt> palette_wait_interrupt_execution;
};

// Immutable Millennium Atari ST bootstrap provenance.  It reports only the
// locally recovered copy, Fopen and Fread-prefix facts.  The snapshot cannot
// issue GEMDOS/XBIOS calls, materialize a guest Fread result, or cross the
// configuration-transfer boundary.
struct MillenniumAtariBootstrapPresentationSnapshot {
    AtariStPrgLoadDiagnostics native_prg_image;
    MillenniumAtariReadOnlyGemdosCheckpoint read_only_gemdos;
    MillenniumAtariConfigConsumerCheckpoint config_consumer;
    MillenniumAtariBootstrap bootstrap;
    MillenniumAtariBssEntry bss_entry;
    MillenniumAtariBssSource bss_source;
    MillenniumAtariMaterializedTarget target;
    MillenniumAtariBootstrapExecution execution;
    MillenniumAtariTrapEntry fopen_boundary;
    MillenniumAtariFopenResultGateExecution fopen_result_gate;
    MillenniumAtariFopenFallthrough fopen_fallthrough;
    MillenniumAtariFreadFramePrefixExecution fread_frame_prefix;
    MillenniumAtariFreadConfigTransferBoundary fread_config_transfer;
    MillenniumAtariRootInventory root_inventory;
    MillenniumAtariConfigEvidence config;
    MillenniumAtariConfigEntry config_entry;
    MillenniumAtariFreadConfigLoadAddressBoundary fread_config_load_address_boundary;
    MillenniumAtariFreadMappedConfigPrelude fread_mapped_config_prelude;
    std::optional<MillenniumAtariPostConfigEntryCheckpoint> post_config_entry;
    std::vector<AdmittedGameText> post_config_text;
};

// The recovered DOS title/runtime evidence for one exact archive identity.
// Spanish is title-only until its executable handoff is evidenced; English
// retains the additional parser outputs below. No field is a fallback for a
// different release, platform, or language.
struct MillenniumDosRuntimeAssets {
    MillenniumDosPreviewAnimation title;
    std::string language;
    std::optional<MillenniumDosPreviewAnimation> gx_canvas;
    // Immutable original labels and pointer-table topology. These establish
    // source data for a later recovered game core, not a host-generated UI
    // or a claim that any label has reached a live simulation state.
    std::optional<MillenniumDosGameData> static_game_data;
    std::optional<MillenniumDosStaticDataEvidence> static_data_evidence;
    // Authenticated copy-only localization capabilities created while the
    // complete original leaf was available. No commercial leaf bytes survive
    // in this presentation snapshot.
    std::vector<AdmittedGameText> admitted_game_text;
    // Source-bound launcher/menu strings admitted while the exact MILL.COM
    // image is available. Presentation must resolve these tokens in both
    // Original and Modern; retaining a token never retains executable bytes.
    std::vector<AdmittedGameText> admitted_launcher_text;
    // Exact original VOC catalogue metadata. Its presence does not permit
    // playback: event mapping, driver ABI and timing remain unrecovered.
    std::optional<MillenniumDosVoiceBankEvidence> voice_bank;
    std::optional<MillenniumDosTitleFlow> title_flow;
    std::optional<MillenniumDosSoundSelectionEvidence> sound_selection;
    std::optional<std::string> sound_selection_prompt;
    // These are identity-only admissions for the three supplied selectable
    // driver leaves. The driver bytes are discarded after validation: no
    // driver is executed, emulated, cached, or written by the runtime.
    std::optional<MillenniumDosSoundDriverLeaf> ibm_speaker_driver;
    std::optional<MillenniumDosSoundDriverLeaf> sound_blaster_driver;
    std::optional<MillenniumDosSoundDriverLeaf> covox_driver;
    std::optional<MillenniumDosSpanishTitleBoundary> spanish_title_boundary;
    std::optional<MillenniumDosGameFlow> game_flow;
    std::optional<MillenniumDosVideoDriverProfile> ega_video_driver;
    std::optional<MillenniumDosVideoDriverProfile> mcga_video_driver;
    std::optional<MillenniumDosSaveSession> initial_save;
};

// A value-only view of one admitted Millennium DOS session.  It deliberately
// copies decoded, media-derived values so SDL cannot retain the coordinator's
// adapter or any of its input/session objects across reset or a new launch.
struct MillenniumDosPresentationSnapshot {
    MillenniumDosRuntimeAssets assets;
};

// The only DOS startup-input facts the UI needs.  The raw title and sound
// selection sessions remain coordinator-owned; callers can request a fresh
// snapshot after forwarding an observation but cannot poll or mutate either
// session themselves.
struct MillenniumDosStartupInputSnapshot {
    bool sound_selection_active = false;
    bool sound_selection_awaiting_choice = false;
    std::optional<std::string> selected_original_filename;
    bool selected_driver_is_admitted = false;
    bool title_active = false;
    bool title_handed_off = false;
};
struct MillenniumDosSoundDriverLoadEntryObservation { std::uint64_t sequence=0; std::uint16_t code_segment=0; };
// A code segment is either an externally observed original-process value or
// an address reserved by Eon's native compatibility process.  The latter is
// deliberately never evidence about an original DOS allocation.
enum class MillenniumDosSoundDriverCodeSegmentProvenance {
    external_observation,
    eon_compatibility_process,
};
struct MillenniumDosSoundDriverOpenObservation { std::uint64_t sequence=0; std::uint16_t instruction=0; bool carry=false; std::uint16_t ax=0; };
struct MillenniumDosSoundDriverSeekObservation { std::uint64_t sequence=0; std::uint16_t instruction=0; bool carry=false; std::uint16_t bx=0,ax=0,dx=0; };
struct MillenniumDosSoundDriverAllocationObservation { std::uint64_t sequence=0; std::uint16_t instruction=0; bool carry=false; std::uint16_t ax=0; };
struct MillenniumDosSoundDriverReadObservation { std::uint64_t sequence=0; std::uint16_t instruction=0; bool carry=false; std::uint16_t bx=0,ax=0; };
struct MillenniumDosSoundDriverCloseObservation { std::uint64_t sequence=0; std::uint16_t instruction=0; bool carry=false; std::uint16_t bx=0; };
struct MillenniumDosSoundDriverVectorObservation { std::uint64_t sequence=0; std::uint16_t instruction=0,ax=0,dx=0; };
struct MillenniumDosSoundDriverStackObservation { std::uint64_t sequence=0; std::uint16_t instruction=0,address=0,value=0; };
struct MillenniumDosSoundDriverTitleExecObservation { std::uint64_t sequence=0; std::uint16_t instruction=0,ax=0,dx=0,parameter_block=0; };
using MillenniumDosSoundDriverLoadObservation = std::variant<MillenniumDosSoundDriverLoadEntryObservation,MillenniumDosSoundDriverOpenObservation,MillenniumDosSoundDriverSeekObservation,MillenniumDosSoundDriverAllocationObservation,MillenniumDosSoundDriverReadObservation,MillenniumDosSoundDriverCloseObservation,MillenniumDosSoundDriverVectorObservation,MillenniumDosSoundDriverStackObservation,MillenniumDosSoundDriverTitleExecObservation>;
struct MillenniumDosSoundDriverLoadObservationResult { bool accepted=false; std::string error; };
struct MillenniumDosSoundDriverLoadCheckpoint {
    std::uint64_t generation=0,last_sequence=0;
    MillenniumDosSoundDriverLoadState state=MillenniumDosSoundDriverLoadState::awaiting_open_result;
    MillenniumDosSoundDriverLoadBoundary boundary;
    MillenniumDosSoundDriverKind driver_kind=MillenniumDosSoundDriverKind::sound_blaster;
    std::size_t admitted_driver_byte_count=0;
    std::uint16_t file_handle=0,load_segment=0,code_segment=0;
    MillenniumDosSoundDriverCodeSegmentProvenance code_segment_provenance=
        MillenniumDosSoundDriverCodeSegmentProvenance::external_observation;
    MillenniumDosSoundDriverParentStackProvenance parent_stack_provenance=
        MillenniumDosSoundDriverParentStackProvenance::pending;
    std::vector<MillenniumDosSoundDriverRuntimeWordEffect> runtime_word_effects;
    std::vector<MillenniumDosSoundDriverRuntimeByteEffect> runtime_byte_effects;
};

struct MillenniumDosVideoDriverDosObservation {
    std::uint64_t sequence = 0;
    std::uint16_t instruction = 0;
    bool carry = false;
    std::uint16_t bx = 0, ax = 0, dx = 0;
};
struct MillenniumDosVideoDriverSetVectorRequestObservation {
    std::uint64_t sequence = 0;
    std::uint16_t instruction = 0x020c, ax = 0x2591, dx = 0;
    std::uint8_t interrupt = 0x21;
};
struct MillenniumDosVideoDriverSetVectorResultObservation {
    std::uint64_t sequence = 0;
    std::uint16_t instruction = 0x020c, ax = 0;
    bool carry = false;
};
struct MillenniumDosVideoDriverIvtObservation {
    std::uint64_t sequence = 0;
    std::uint8_t interrupt_number = 0x91;
    std::uint16_t offset = 0, segment = 0;
};
using MillenniumDosVideoDriverLoadObservation = std::variant<
    MillenniumDosVideoSelectorObservation, MillenniumDosVideoDriverDosObservation,
    MillenniumDosVideoDriverSetVectorRequestObservation,
    MillenniumDosVideoDriverSetVectorResultObservation,
    MillenniumDosVideoDriverIvtObservation>;
struct MillenniumDosVideoDriverLoadObservationResult { bool accepted = false; std::string error; };
struct MillenniumDosVideoDriverLoadCheckpoint {
    std::uint64_t generation = 0, last_sequence = 0;
    MillenniumDosVideoDriverLoadState state = MillenniumDosVideoDriverLoadState::awaiting_open_result;
    MillenniumDosVideoDriverLoadBoundary boundary;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::ega640;
    MillenniumDosVideoSelectorSource selector_source = MillenniumDosVideoSelectorSource::command_tail;
    std::uint8_t selector = 0;
    char observed_command = 0;
    std::uint8_t raw_detector_result = 0;
    std::size_t admitted_driver_byte_count = 0, loaded_byte_count = 0;
    std::uint16_t file_handle = 0, load_segment = 0;
    bool set_vector_carry = false, set_vector_result_observed = false;
    std::uint16_t set_vector_ax = 0;
    std::optional<MillenniumDosVideoDriverIvtObservation> ivt_observation;
    bool ivt_observation_matches_loaded_driver = false;
};

struct MillenniumDosVideoFunctionZeroCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t driver_segment = 0;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::ega640;
    MillenniumDosVideoFunctionZeroState state =
        MillenniumDosVideoFunctionZeroState::awaiting_cached_mode_query_result;
    std::optional<MillenniumDosVideoFunctionZeroBoundary> boundary;
    std::size_t bios_result_count = 0;
    std::optional<MillenniumDosVideoFunctionZeroOutcome> outcome;
};
struct MillenniumDosVideoFunctionZeroObservationResult {
    bool accepted = false;
    std::string error;
};

struct MillenniumDosTitleExecPrefixObservation {
    std::uint64_t sequence = 0;
    std::uint16_t prefix_address = 0;
    std::uint16_t jump_address = 0;
    std::uint16_t jump_destination = 0;
};
struct MillenniumDosTitleExecEntryObservationResult {
    bool accepted = false;
    std::string error;
};
struct MillenniumDosTitleInitializationObservationResult {
    bool accepted = false;
    std::string error;
};

struct MillenniumDosTitleEgaRetraceTickResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint64_t host_tick = 0;
};

struct MillenniumDosInt1cDeliveryResult {
    bool accepted = false;
    std::string error;
    std::uint64_t runtime_generation = 0, sequence = 0;
    std::uint16_t callback = 0, next_instruction = 0;
};

struct MillenniumDosInt1cDriverState {
    std::uint64_t runtime_generation = 0;
    bool bios_initialized = false, delivery_ready = false;
};

struct MillenniumDosPcSpeakerCheckpoint {
    std::uint64_t generation = 0;
    std::uint64_t last_write_sequence = 0;
    std::uint16_t last_instruction_address = 0;
    std::uint16_t last_port = 0;
    std::uint8_t last_value = 0;
    std::uint8_t port_61 = 0;
    std::uint16_t pit_divisor = 0;
    bool enabled = false;
};

struct MillenniumDosPcSpeakerWriteResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPcSpeakerCheckpoint checkpoint;
};
// The only externally observed continuation facts after the initial title
// file transaction.  This tagged boundary keeps UI/CLI integrations from
// inventing a state-machine step or treating an unrelated observation as a
// title continuation.  It carries observations only; it neither seeds native
// memory nor drives the recovered machine.
using MillenniumDosTitleContinuationObservation = std::variant<
    MillenniumDosTitleDosVectorResultObservation,
    MillenniumDosTitleSetupBiosResultObservation,
    MillenniumDosTitleFarWordsObservation,
    MillenniumDosTitleFarWordObservation,
    MillenniumDosTitleFarByteObservation,
    MillenniumDosTitleBiosResultObservation>;
struct MillenniumDosTitleExecEntryRuntimeCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosTitleExecEntryCheckpoint entry;
    std::optional<MillenniumDosTitleChildCompatibilityCheckpoint> compatibility_child;
    std::optional<MillenniumDosTitleInitializationCheckpoint> title_initialization;
};

struct MillenniumDosTitleCompatibilityRuntimeCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosTitleComCompatibilityCheckpoint process;
    std::optional<MillenniumDosTitleInitializationCheckpoint> title_initialization;
    std::optional<MillenniumDosVideoDriverEonCheckpoint> eon_video_driver;
    std::optional<MillenniumDosVideoFunctionZeroEonCheckpoint> eon_video_function_zero;
    std::optional<MillenniumDosVideoFunctionFourEonCheckpoint> eon_video_function_four;
    std::optional<MillenniumDosVideoFunctionNineteenEonCheckpoint>
        eon_video_function_nineteen;
    std::optional<MillenniumDosVirtualVgaEonPaletteCheckpoint> eon_virtual_vga_palette;
    std::optional<MillenniumDosTitleMemoryEonCheckpoint> eon_dos_memory_chain;
    std::optional<MillenniumDosTitleFileEonCheckpoint> eon_dos_file_chain;
    std::optional<MillenniumDosTitleLibraryReadEonCheckpoint> eon_dos_library_read_chain;
    std::optional<MillenniumDosVirtualVgaEonPaletteBlockCheckpoint>
        eon_vga_palette_block;
    std::optional<MillenniumDosTitleDosVectorZeroEonCheckpoint>
        eon_dos_vector_zero_prefix;
    std::optional<MillenniumDosTitleVirtualDosVectorPolicyEonCheckpoint>
        eon_virtual_dos_vector_policy;
    std::optional<MillenniumDosTitleInt15EonNoCassetteResult>
        eon_setup_int15_no_cassette;
    std::optional<MillenniumDosVirtualVgaEonCheckpoint> eon_virtual_vga;
};

struct MillenniumDosEgaPresentationState {
    std::uint64_t generation = 0;
    bool game_active = false;
    std::array<MillenniumDosVirtualVgaEonRgb6, 16> palette{};
    std::optional<std::array<MillenniumDosEgaPaletteRegisterWrite, 16>> game_palette;
};

struct MillenniumDosMcgaPresentationState {
    std::uint64_t generation = 0;
    bool game_active = false;
    bool native_dac_active = false;
    std::array<std::optional<MillenniumDosVirtualVgaEonRgb6>, 256> palette{};
};

struct MillenniumDosTitleToGameCallReturnObservation {
    std::uint64_t sequence = 0;
    std::uint16_t call_address = 0;
    std::uint16_t return_address = 0;
};
struct MillenniumDosTitleToGameStackWordObservation {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    std::uint16_t address = 0;
    std::uint16_t value = 0;
};
struct MillenniumDosTitleToGameInterruptObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t ax = 0;
    std::uint8_t al = 0;
    bool carry = false;
};
struct MillenniumDosTitleToGameObservationResult { bool accepted=false; std::string error; };
struct MillenniumDosNativeProcessObservationResult { bool accepted=false; std::string error; };
struct MillenniumDosTitleToGameCheckpoint {
    std::uint64_t generation = 0;
    std::uint64_t last_sequence = 0;
    MillenniumDosTitleToGameState state =
        MillenniumDosTitleToGameState::awaiting_title_cleanup_return;
    MillenniumDosTitleToGameBoundary boundary;
    std::vector<MillenniumDosTitleToGameByteEffect> effects;
    std::vector<MillenniumDosTitleToGameRegisterEffect> register_effects;
    std::vector<MillenniumDosTitleToGameStackWordEffect> stack_word_effects;
    std::uint16_t restored_stack_pointer = 0;
    std::uint8_t child_status_al = 0;
    std::uint64_t game_exec_sequence = 0;
    std::uint64_t child_entry_sequence = 0;
    std::uint16_t child_code_segment = 0;
    std::uint16_t initial_stack_segment = 0;
    std::uint16_t initial_stack_pointer = 0;
    MillenniumDosTitleToGameEntryProvenance child_entry_provenance =
        MillenniumDosTitleToGameEntryProvenance::unspecified;
    bool eon_title_exit_adopted = false;
    std::uint16_t eon_title_exit_ax = 0;
    std::uint64_t eon_title_exit_sequence = 0;
    bool eon_parent_exec_return_applied = false;
    bool eon_child_status_applied = false;
    std::uint16_t eon_child_status_ax = 0;
    bool eon_game_exec_requested = false;
    std::optional<MillenniumDosGameComCompatibilityCheckpoint> eon_game_process;
    std::optional<MillenniumDosGameFunctionFourEonCheckpoint> eon_game_function_four;
};

// Hash-gated, static dispatch provenance for 2200AD.EXE.  This deliberately
// describes the table encoded in the admitted executable, not a playable
// game session: no action has been observed, no handler has executed, and
// no native runtime cells are exposed or reconstructed here.
struct MillenniumDosStaticDispatchEntry {
    std::string function_id;
    std::uint8_t action = 0;
    std::uint16_t handler_address = 0;
};

struct MillenniumDosStaticDispatchDiagnostics {
    std::uint32_t action_poll_address = 0;
    std::uint8_t first_action = 0;
    std::size_t action_count = 0;
    std::uint16_t table_address = 0;
    std::size_t table_stride = 0;
    std::uint32_t dispatch_address = 0;
    std::array<std::uint16_t, 10> handler_addresses{};
    std::array<MillenniumDosStaticDispatchEntry, 10> handlers{};
};

// Value-only terminal checkpoint for the one admitted GX startup suffix.
// The write records are reconstructed from the exact original instructions;
// they neither expose original bytes nor name complete game-state semantics.
struct MillenniumDosGxStartupCheckpoint {
    MillenniumDosGxStartupSessionState state =
        MillenniumDosGxStartupSessionState::awaiting_private_return;
    std::size_t observed_post_overlay_call_return_count = 0;
    std::uint16_t overlay_return_boundary = 0;
    std::uint16_t private_interrupt_boundary = 0;
    std::vector<MillenniumDosGxOverlayStartupWrite> overlay_writes;
};

struct MillenniumDosGxActiveTraceAdmission {
    bool accepted = false;
    std::string error;
};

struct MillenniumDosPostOverlayPrivateInterruptReturnObservation {
    std::uint16_t interrupt_address = 0;
    std::uint16_t ax = 0;
};

struct MillenniumDosPostOverlayCallReturnObservation {
    std::uint16_t call_address = 0;
    std::uint16_t return_address = 0;
};

struct MillenniumDosPostOverlayAlObservation {
    std::uint16_t test_address = 0;
    std::uint8_t value = 0;
};

struct MillenniumDosPostOverlayRuntimeByteObservation {
    std::uint16_t load_address = 0;
    std::uint16_t runtime_address = 0;
    std::uint8_t value = 0;
};

struct MillenniumDosPostOverlayObservationResult {
    bool accepted = false;
    std::string error;
};
struct MillenniumDosHandlerCompletionObservation { std::size_t function_key_index=0; std::uint16_t terminal_instruction_address=0, dispatch_call_address=0, return_address=0; };
struct MillenniumDosHandlerCompletionCheckpoint { std::size_t function_key_index=0; std::uint16_t handler_address=0, terminal_instruction_address=0, return_address=0; };

struct MillenniumDosPostOverlayLoopCheckpoint {
    MillenniumDosPostOverlayLoopState state =
        MillenniumDosPostOverlayLoopState::awaiting_private_interrupt_return;
    MillenniumDosPostOverlayLoopBoundary boundary;
    std::size_t completed_call_return_count = 0;
    std::size_t action_poll_count = 0;
    std::size_t dispatch_generation = 0;
    std::optional<std::uint16_t> observed_private_interrupt_ax;
    std::optional<std::uint8_t> observed_action;
    std::optional<std::size_t> function_key_index;
    std::vector<MillenniumDosPostOverlayRuntimeByteEffect> runtime_effects;
};

// The post-overlay loop proves only the scaled dispatcher call and its index.
// A transition into a concrete handler additionally requires this independent,
// address-bound observation of the original dispatcher resolution.
struct MillenniumDosTenthFunctionDispatchObservation {
    std::uint16_t scaled_call_address = 0;
    std::uint16_t dispatcher_address = 0;
    std::size_t function_key_index = 0;
    std::uint16_t handler_address = 0;
};

struct MillenniumDosTenthFunctionWordObservation {
    std::uint16_t instruction_address = 0;
    std::uint16_t runtime_address = 0;
    std::uint16_t value = 0;
};
struct MillenniumDosTenthFunctionByteObservation {
    std::uint16_t instruction_address = 0;
    std::uint16_t runtime_address = 0;
    std::uint8_t value = 0;
};
struct MillenniumDosTenthFunctionCallReturnObservation {
    std::uint16_t call_address = 0;
    std::uint16_t return_address = 0;
};
struct MillenniumDosTenthFunctionZeroFlagObservation {
    std::uint16_t branch_address = 0;
    bool set = false;
};
struct MillenniumDosTenthFunctionBlObservation {
    std::uint16_t shift_address = 0;
    std::uint8_t value = 0;
};
struct MillenniumDosTenthFunctionObservationResult {
    bool accepted = false;
    std::string error;
};
struct MillenniumDosTenthFunctionCheckpoint {
    MillenniumDosTenthFunctionState state =
        MillenniumDosTenthFunctionState::awaiting_initialization_guard;
    MillenniumDosTenthFunctionBoundary boundary;
    std::size_t limit_loop_count = 0;
    std::size_t wait_loop_count = 0;
    std::vector<MillenniumDosTenthFunctionByteEffect> runtime_effects;
};

struct MillenniumDosSeventhFunctionDispatchObservation {
    std::uint16_t scaled_call_address = 0;
    std::uint16_t dispatcher_address = 0;
    std::size_t function_key_index = 0;
    std::uint16_t handler_address = 0;
};
struct MillenniumDosSeventhFunctionWordObservation {
    std::uint16_t instruction_address = 0;
    std::uint16_t runtime_address = 0;
    std::uint16_t value = 0;
};
struct MillenniumDosSeventhFunctionByteObservation {
    std::uint16_t instruction_address = 0;
    std::uint16_t runtime_address = 0;
    std::uint8_t value = 0;
};
struct MillenniumDosSeventhFunctionCallReturnObservation {
    std::uint16_t call_address = 0;
    std::uint16_t return_address = 0;
};
struct MillenniumDosSeventhFunctionReturnedBxObservation {
    std::uint16_t store_address = 0;
    std::uint16_t value = 0;
};
struct MillenniumDosSeventhFunctionObservationResult {
    bool accepted = false;
    std::string error;
};
struct MillenniumDosSeventhFunctionCheckpoint {
    MillenniumDosSeventhFunctionBoundary boundary;
    bool returned = false;
    bool returned_by_guard = false;
    std::vector<MillenniumDosSeventhFunctionWordEffect> runtime_effects;
};

struct MillenniumDosSixthFunctionDispatchObservation {
    std::uint16_t scaled_call_address = 0;
    std::uint16_t dispatcher_address = 0;
    std::size_t function_key_index = 0;
    std::uint16_t handler_address = 0;
};
struct MillenniumDosSixthFunctionWordObservation {
    std::uint16_t instruction_address = 0;
    std::uint16_t runtime_address = 0;
    std::uint16_t value = 0;
};
struct MillenniumDosSixthFunctionByteObservation {
    std::uint16_t instruction_address = 0;
    std::uint16_t runtime_address = 0;
    std::uint8_t value = 0;
};
struct MillenniumDosSixthFunctionCallReturnObservation {
    std::uint16_t call_address = 0;
    std::uint16_t return_address = 0;
};
struct MillenniumDosSixthFunctionBlObservation {
    std::uint16_t shift_address = 0;
    std::uint8_t value = 0;
};
struct MillenniumDosSixthFunctionAlObservation {
    std::uint16_t instruction_address = 0;
    std::uint8_t value = 0;
};
struct MillenniumDosSixthFunctionObservationResult {
    bool accepted = false;
    std::string error;
};
struct MillenniumDosSixthFunctionCheckpoint {
    MillenniumDosSixthFunctionState state =
        MillenniumDosSixthFunctionState::awaiting_initialization_guard;
    MillenniumDosSixthFunctionBoundary boundary;
    std::vector<MillenniumDosSixthFunctionEffect> effects;
    std::vector<std::uint8_t> shifted_bl_values;
    std::optional<MillenniumDosSixthFunctionFarClearEffect> caller_helper_far_clear_effect;
    std::optional<std::uint8_t> caller_helper_saved_byte;
    std::optional<MillenniumDosSixthFunctionStateClearEffect>
        caller_helper_state_clear_effect;
    std::vector<MillenniumDosSixthFunctionBulkEffect> caller_helper_bulk_effects;
};
struct MillenniumDosEighthFunctionDispatchObservation {
    std::uint16_t scaled_call_address = 0;
    std::uint16_t dispatcher_address = 0;
    std::size_t function_key_index = 0;
    std::uint16_t handler_address = 0;
};
struct MillenniumDosEighthFunctionCallReturnObservation {
    std::uint16_t call_address = 0;
    std::uint16_t return_address = 0;
};
struct MillenniumDosEighthFunctionBlObservation {
    std::uint16_t shift_address = 0;
    std::uint8_t value = 0;
};
struct MillenniumDosEighthFunctionObservationResult {
    bool accepted = false;
    std::string error;
};
struct MillenniumDosEighthFunctionCheckpoint {
    MillenniumDosEighthFunctionState state =
        MillenniumDosEighthFunctionState::awaiting_preflight_call_return;
    MillenniumDosEighthFunctionBoundary boundary;
    std::vector<MillenniumDosEighthFunctionByteEffect> effects;
    std::vector<std::uint8_t> shifted_bl_values;
};
struct MillenniumDosNinthFunctionDispatchObservation { std::uint16_t scaled_call_address=0; std::uint16_t dispatcher_address=0; std::size_t function_key_index=0; std::uint16_t handler_address=0; };
struct MillenniumDosNinthFunctionWordObservation { std::uint16_t instruction_address=0; std::uint16_t runtime_address=0; std::uint16_t value=0; };
struct MillenniumDosNinthFunctionByteObservation { std::uint16_t instruction_address=0; std::uint16_t runtime_address=0; std::uint8_t value=0; };
struct MillenniumDosNinthFunctionCallReturnObservation { std::uint16_t call_address=0; std::uint16_t return_address=0; };
struct MillenniumDosNinthFunctionObservationResult { bool accepted=false; std::string error; };
struct MillenniumDosNinthFunctionCheckpoint { MillenniumDosNinthFunctionState state=MillenniumDosNinthFunctionState::awaiting_guard; MillenniumDosNinthFunctionBoundary boundary; std::size_t loop_count=0; std::vector<MillenniumDosNinthFunctionByteEffect> effects; };
struct MillenniumDosNinthHandoffEntryObservation{std::uint64_t sequence=0;std::uint16_t instruction_address=0,target_address=0;};struct MillenniumDosNinthHandoffByteObservation{std::uint16_t instruction_address=0,runtime_address=0;std::uint8_t value=0;};struct MillenniumDosNinthHandoffWordObservation{std::uint16_t instruction_address=0,runtime_address=0,value=0;};struct MillenniumDosNinthHandoffCallReturnObservation{std::uint16_t call_address=0,return_address=0;};struct MillenniumDosNinthHandoffZeroFlagObservation{std::uint16_t instruction_address=0;bool set=false;};struct MillenniumDosNinthHandoffBlObservation{std::uint16_t instruction_address=0;std::uint8_t value=0;};struct MillenniumDosNinthHandoffObservationResult{bool accepted=false;std::string error;};struct MillenniumDosNinthHandoffCheckpoint{MillenniumDosNinthHandoffState state=MillenniumDosNinthHandoffState::first_call;MillenniumDosNinthHandoffBoundary boundary;std::vector<MillenniumDosNinthHandoffEffect> effects;};
struct MillenniumDosFourthFunctionDispatchObservation { std::uint16_t scaled_call_address=0; std::uint16_t dispatcher_address=0; std::size_t function_key_index=0; std::uint16_t handler_address=0; };
struct MillenniumDosFourthFunctionWordObservation { std::uint16_t instruction_address=0; std::uint16_t runtime_address=0; std::uint16_t value=0; };
struct MillenniumDosFourthFunctionCallReturnObservation { std::uint16_t call_address=0; std::uint16_t return_address=0; };
struct MillenniumDosFourthFunctionObservationResult { bool accepted=false; std::string error; };
struct MillenniumDosFourthFunctionCheckpoint { MillenniumDosFourthFunctionState state=MillenniumDosFourthFunctionState::awaiting_guard; MillenniumDosFourthFunctionBoundary boundary; std::vector<MillenniumDosFourthFunctionByteEffect> effects; };
struct MillenniumDosFifthFunctionDispatchObservation{std::uint16_t scaled_call_address=0,dispatcher_address=0;std::size_t function_key_index=0;std::uint16_t handler_address=0;}; struct MillenniumDosFifthFunctionCallReturnObservation{std::uint16_t call_address=0,return_address=0;}; struct MillenniumDosFifthFunctionObservationResult{bool accepted=false;std::string error;}; struct MillenniumDosFifthFunctionCheckpoint{MillenniumDosFifthFunctionState state=MillenniumDosFifthFunctionState::first_call;MillenniumDosFifthFunctionBoundary boundary;};
struct MillenniumDosThirdFunctionDispatchObservation {
    std::uint16_t scaled_call_address = 0;
    std::uint16_t dispatcher_address = 0;
    std::size_t function_key_index = 0;
    std::uint16_t handler_address = 0;
};
struct MillenniumDosThirdFunctionWordObservation {
    std::uint16_t instruction_address = 0;
    std::uint16_t runtime_address = 0;
    std::uint16_t value = 0;
};
struct MillenniumDosThirdFunctionCallReturnObservation {
    std::uint16_t call_address = 0;
    std::uint16_t return_address = 0;
};
struct MillenniumDosThirdFunctionBlObservation {
    std::uint16_t instruction_address = 0;
    std::uint8_t value = 0;
};
struct MillenniumDosThirdFunctionObservationResult { bool accepted = false; std::string error; };
struct MillenniumDosThirdFunctionCheckpoint {
    MillenniumDosThirdFunctionState state =
        MillenniumDosThirdFunctionState::awaiting_initialization_guard;
    MillenniumDosThirdFunctionBoundary boundary;
    std::vector<MillenniumDosThirdFunctionEffect> effects;
};
struct MillenniumDosFirstFunctionDispatchObservation {
    std::uint16_t scaled_call_address = 0;
    std::uint16_t dispatcher_address = 0;
    std::size_t function_key_index = 0;
    std::uint16_t handler_address = 0;
};
struct MillenniumDosFirstFunctionCallReturnObservation {
    std::uint16_t call_address = 0;
    std::uint16_t return_address = 0;
};
struct MillenniumDosFirstFunctionBlObservation {
    std::uint16_t instruction_address = 0;
    std::uint8_t value = 0;
};
struct MillenniumDosFirstFunctionObservationResult { bool accepted = false; std::string error; };
struct MillenniumDosFirstFunctionCheckpoint {
    MillenniumDosFirstFunctionState state = MillenniumDosFirstFunctionState::awaiting_display_return;
    MillenniumDosFirstFunctionBoundary boundary;
    std::vector<MillenniumDosFirstFunctionEffect> effects;
};
struct MillenniumDosSecondFunctionDispatchObservation { std::uint16_t scaled_call_address=0; std::uint16_t dispatcher_address=0; std::size_t function_key_index=0; std::uint16_t handler_address=0; };
struct MillenniumDosSecondFunctionRuntimeByteObservation { std::uint16_t instruction_address=0; std::uint16_t runtime_address=0; std::uint8_t value=0; };
struct MillenniumDosSecondFunctionCallReturnObservation { std::uint16_t call_address=0; std::uint16_t return_address=0; };
struct MillenniumDosSecondFunctionBlObservation { std::uint16_t instruction_address=0; std::uint8_t value=0; };
struct MillenniumDosSecondFunctionObservationResult { bool accepted=false; std::string error; };
struct MillenniumDosSecondFunctionCheckpoint { MillenniumDosSecondFunctionState state=MillenniumDosSecondFunctionState::awaiting_availability; MillenniumDosSecondFunctionBoundary boundary; std::vector<MillenniumDosSecondFunctionEffect> effects; };
struct MillenniumDosSecondFunctionCallbackEntryObservation { std::uint16_t entry_address=0; };
struct MillenniumDosSecondFunctionCallbackRuntimeByteObservation { std::uint16_t instruction_address=0;std::uint16_t runtime_address=0;std::uint8_t value=0; };
struct MillenniumDosSecondFunctionCallbackRuntimeWordObservation { std::uint16_t instruction_address=0;std::uint16_t runtime_address=0;std::uint16_t value=0; };
struct MillenniumDosSecondFunctionCallbackCallReturnObservation { std::uint16_t call_address=0;std::uint16_t return_address=0; };
struct MillenniumDosSecondFunctionCallbackBlObservation { std::uint16_t instruction_address=0;std::uint8_t value=0; };
struct MillenniumDosSecondFunctionCallbackJumpEntryObservation { std::uint16_t instruction_address=0;std::uint16_t target_address=0;std::uint64_t sequence=0; };
struct MillenniumDosSecondFunctionCallbackExternalReturnObservation { std::uint16_t return_instruction=0;std::uint16_t returned_to=0;std::uint64_t sequence=0; };
struct MillenniumDosSecondFunctionCallbackObservationResult { bool accepted=false;std::string error; };
struct MillenniumDosSecondFunctionCallbackCheckpoint { MillenniumDosSecondFunctionCallbackState state=MillenniumDosSecondFunctionCallbackState::awaiting_selection_byte;MillenniumDosSecondFunctionCallbackBoundary boundary;std::vector<MillenniumDosSecondFunctionCallbackEffect> effects;std::optional<MillenniumDosExternalTransferCheckpoint> external_transfer; };
struct MillenniumDosSharedHelperEntryObservation{std::uint16_t call_instruction=0,target_address=0,caller_ax=0;std::uint64_t sequence=0;};
struct MillenniumDosSharedHelperWordObservation{std::uint16_t instruction_address=0,address=0,value=0;};
struct MillenniumDosSharedHelperFarWordObservation{std::uint16_t instruction_address=0,segment=0,offset=0,value=0;};
struct MillenniumDosSharedHelperCallReturnObservation{std::uint16_t call_address=0,return_address=0;};
struct MillenniumDosSharedHelperExternalReturnObservation{std::uint16_t return_instruction=0,returned_to=0;std::uint64_t sequence=0;};
struct MillenniumDosSharedHelperObservationResult{bool accepted=false;std::string error;};
struct MillenniumDosSharedHelperCheckpoint{MillenniumDosSharedHelperState state;MillenniumDosSharedHelperBoundary boundary;std::vector<MillenniumDosSharedHelperEffect>effects;std::uint16_t selected_offset=0;MillenniumDosSharedHelperEntryObservation entry;std::optional<MillenniumDosSharedHelperExternalReturnObservation>returned;std::optional<MillenniumDosSharedHelperExternalReturnObservation>parent_return;};
struct MillenniumDosSpecialActionHelperEntryObservation{std::uint16_t dispatch_call=0,dispatch_target=0,runtime_address=0;std::uint8_t runtime_value=0;std::uint16_t helper_call=0,helper_target=0,caller_ax=0;std::uint64_t sequence=0;};
struct MillenniumDosGxAdapterEntryObservation{std::uint16_t dispatch_call=0,dispatch_target=0,runtime_address=0;std::uint8_t runtime_value=0;std::uint16_t helper_call=0,helper_target=0,caller_ax=0,code_segment=0;std::uint64_t sequence=0;};
struct MillenniumDosGxAdapterWordObservation{std::uint16_t instruction_address=0,runtime_address=0,value=0;std::uint64_t sequence=0;};
struct MillenniumDosGxAdapterTransferObservation{std::uint16_t instruction_address=0,segment=0,offset=0;std::uint64_t sequence=0;};
struct MillenniumDosGxAdapterReturnObservation{std::uint16_t instruction_address=0,segment=0,offset=0;std::uint64_t sequence=0;};
struct MillenniumDosGxAdapterObservationResult{bool accepted=false;std::string error;};
struct MillenniumDosGxAdapterCheckpoint{MillenniumDosGxOverlayAdapterState state;MillenniumDosGxOverlayAdapterBoundary boundary;MillenniumDosGxAdapterEntryObservation entry;std::optional<MillenniumDosGxAdapterWordObservation>segment;std::optional<MillenniumDosGxAdapterTransferObservation>transfer;std::optional<MillenniumDosGxAdapterReturnObservation>overlay_return;std::optional<MillenniumDosGxAdapterReturnObservation>adapter_return;std::optional<MillenniumDosGxAdapterReturnObservation>parent_return;};
struct MillenniumDosBdfByteObservation{std::uint16_t instruction_address=0,runtime_address=0;std::uint8_t value=0;};struct MillenniumDosBdfWordObservation{std::uint16_t instruction_address=0,runtime_address=0,value=0;};struct MillenniumDosBdfFarByteObservation{std::uint16_t instruction_address=0,segment=0,offset=0;std::uint8_t value=0;};struct MillenniumDosBdfModeTwoFarWordObservation{std::uint16_t instruction_address=0,segment=0,offset=0,value=0;};struct MillenniumDosBdfModeTwoFarByteObservation{std::uint16_t instruction_address=0,segment=0,offset=0;std::uint8_t value=0;};struct MillenniumDosBdfPollReturnObservation{std::uint16_t call_address=0,return_address=0,cx=0,dx=0;};struct MillenniumDosBdfMappingReturnObservation{std::uint16_t call_address=0,return_address=0,ax=0;};struct MillenniumDosBdfExternalReturnObservation{std::uint16_t return_instruction=0,returned_to=0;std::uint64_t sequence=0;};struct MillenniumDosBdfTerminalJumpObservation{std::uint16_t instruction_address=0,target_address=0;std::uint64_t sequence=0;std::optional<std::uint16_t>entry_di;std::optional<std::uint8_t>entry_dl;};struct MillenniumDosBdfObservationResult{bool accepted=false;std::string error;};struct MillenniumDosBdfModeTwoCheckpoint{MillenniumDosBdfModeTwoState state;MillenniumDosBdfModeTwoBoundary boundary;std::vector<MillenniumDosBdfModeTwoFarEffect>far_effects;std::vector<MillenniumDosBdfModeTwoFarByteEffect>far_byte_effects;std::vector<MillenniumDosBdfModeTwoRuntimeEffect>runtime_effects;};struct MillenniumDosBdfOtherModeCheckpoint{MillenniumDosBdfOtherModeState state;MillenniumDosBdfOtherModeBoundary boundary;std::vector<MillenniumDosBdfOtherModeFarEffect>far_effects;std::vector<MillenniumDosBdfOtherModeFarByteEffect>far_byte_effects;std::vector<MillenniumDosBdfOtherModePortEffect>port_effects;std::vector<MillenniumDosBdfOtherModeRuntimeEffect>runtime_effects;std::vector<MillenniumDosBdfOtherModeRuntimeByteEffect>runtime_byte_effects;};struct MillenniumDosBdfCheckpoint{MillenniumDosBdfServiceState state=MillenniumDosBdfServiceState::awaiting_active_byte;MillenniumDosBdfServiceBoundary boundary;std::vector<MillenniumDosBdfServiceEffect>effects;std::vector<MillenniumDosBdfFarMemoryEffect>far_memory_effects;MillenniumDosExternalTransferCheckpoint transfer;std::optional<MillenniumDosExternalTransferCheckpoint> terminal_transfer;std::optional<MillenniumDosBdfModeTwoCheckpoint>mode_two;std::optional<MillenniumDosBdfOtherModeCheckpoint>other_mode;};

// Owns the one immutable original-media identity that a runtime is permitted
// to consume. SDL textures, audio devices, and recovered game objects remain
// outside this class; this is the common source boundary for every platform
// adapter. Acquiring a launch re-hashes the outer archive before retaining it.
class ReleaseRuntimeCoordinator {
public:
    void configure_millennium_dos_save_directory(std::filesystem::path directory) {
        millennium_dos_eon_slots_.configure_directory(std::move(directory));
    }
    [[nodiscard]] bool acquire(const ResolvedLaunchRequest& launch);
    void reset();
    [[nodiscard]] const std::optional<ResolvedLaunchRequest>& active() const { return active_; }
    [[nodiscard]] ReleaseRuntimeAdmission admission() const { return admission_; }
    [[nodiscard]] ReleaseRuntimeRejection rejection() const { return rejection_; }
    [[nodiscard]] const std::string& rejection_detail() const { return rejection_detail_; }
    // A populated snapshot is proof that one exact adapter was constructed
    // after rehashing. It contains no source path or original bytes and is
    // cleared together with the adapter on every reset/rejection.
    [[nodiscard]] const std::optional<RuntimeSessionSnapshot>& session_snapshot() const {
        return session_snapshot_;
    }
    [[nodiscard]] std::optional<MillenniumDosPresentationSnapshot>
    millennium_dos_presentation() const;
    [[nodiscard]] std::optional<MillenniumDosStartupInputSnapshot>
    millennium_dos_startup_input() const;
    // Explicit standard-PC compatibility policy. No clock is started here.
    [[nodiscard]] std::uint64_t active_runtime_generation() const {
        return active_runtime_generation_;
    }
    [[nodiscard]] std::optional<MillenniumDosInt1cDriverState>
    millennium_dos_int1c_driver_state() const;
    [[nodiscard]] MillenniumDosInt1cDeliveryResult initialize_millennium_dos_int1c_bios(
        std::uint64_t expected_runtime_generation, std::uint8_t host_bios_shift_flags);
    [[nodiscard]] MillenniumDosInt1cDeliveryResult deliver_millennium_dos_int1c(
        std::uint64_t expected_runtime_generation, std::uint64_t delivery_sequence,
        std::optional<std::uint8_t> host_bios_shift_flags = std::nullopt);
    [[nodiscard]] MillenniumDosTitleKeyboardEonResult observe_millennium_dos_sdl_scan_code(
        std::uint8_t set1_scan_code, bool key_down);
    [[nodiscard]] MillenniumDosGameKeyboardEonResult observe_millennium_dos_game_sdl_scan_code(
        std::uint8_t set1_scan_code, bool key_down);
    void set_millennium_dos_mouse_state(std::optional<MillenniumDosMouseState> state) {
        millennium_dos_mouse_state_ = millennium_dos_pointer_.sample(state);
    }
    [[nodiscard]] MillenniumDosSoundDriverLoadObservationResult observe_millennium_dos_sound_driver_load(MillenniumDosSoundDriverLoadObservation);
    [[nodiscard]] std::optional<MillenniumDosSoundDriverLoadCheckpoint> millennium_dos_sound_driver_load_checkpoint() const;
    [[nodiscard]] MillenniumDosVideoDriverLoadObservationResult observe_millennium_dos_video_driver_load(MillenniumDosVideoDriverLoadObservation);
    [[nodiscard]] std::optional<MillenniumDosVideoDriverLoadCheckpoint> millennium_dos_video_driver_load_checkpoint() const;
    [[nodiscard]] MillenniumDosVideoFunctionZeroObservationResult
    observe_millennium_dos_video_function_zero_bios_result(
        MillenniumDosVideoFunctionZeroBiosResult observation);
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionZeroCheckpoint>
    millennium_dos_video_function_zero_checkpoint() const;
    // Evaluates the hash-bound private function-$1f prefix only after the
    // loaded driver is confirmed at INT $91 and its current state byte is
    // present in owned DOS memory. This is a native capability checkpoint,
    // not evidence that TITLES.EXE or 2200AD.EXE called it.
    [[nodiscard]] std::optional<MillenniumDosVideoFunction31Outcome>
    millennium_dos_video_function_31_checkpoint() const;
    [[nodiscard]] std::optional<MillenniumDosCompatibilityRunnerCheckpoint> tick_millennium_dos_compatibility_runner();
    [[nodiscard]] MillenniumDosSessionDriveResult
    drive_millennium_dos_session(std::uint32_t step_limit = 64);
    [[nodiscard]] MillenniumDosTitleExecEntryObservationResult
    observe_millennium_dos_title_child_process_entry(MillenniumDosTitleExecProcessEntry);
    [[nodiscard]] MillenniumDosTitleExecEntryObservationResult
    advance_millennium_dos_title_entry_prefix(MillenniumDosTitleExecPrefixObservation);
    [[nodiscard]] std::optional<MillenniumDosTitleExecEntryRuntimeCheckpoint>
    millennium_dos_title_exec_entry_checkpoint() const;
    [[nodiscard]] std::optional<MillenniumDosTitleCompatibilityRuntimeCheckpoint>
    millennium_dos_title_compatibility_checkpoint() const;
    [[nodiscard]] std::optional<MillenniumDosVideoDriverKind> millennium_dos_title_retrace_driver() const;
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    observe_millennium_dos_title_private_interrupt_result(
        MillenniumDosTitlePrivateInterruptResultObservation);
    [[nodiscard]] MillenniumDosTitleEgaRetraceTickResult
    tick_millennium_dos_title_ega_retrace(std::uint64_t expected_generation,
        std::uint64_t host_tick);
    [[nodiscard]] MillenniumDosTitleEgaRetraceTickResult
    tick_millennium_dos_title_mcga_retrace(std::uint64_t expected_generation,
        std::uint64_t host_tick);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    advance_millennium_dos_title_ega_loading_string();
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    advance_millennium_dos_title_mcga_loading_string();
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    advance_millennium_dos_title_keyboard_vector_restore();
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    advance_millennium_dos_title_cleanup_prefix();
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    advance_millennium_dos_title_mouse_reset();
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    advance_millennium_dos_title_exit_jump();
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    advance_millennium_dos_title_exit_timer_vector_restore();
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    advance_millennium_dos_title_exit_dos_register_setup();
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    observe_millennium_dos_title_selected_callee_result(
        MillenniumDosTitleSelectedCalleeResultObservation);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    observe_millennium_dos_title_bios_result(
        MillenniumDosTitleBiosResultObservation);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    observe_millennium_dos_title_dos_memory_result(
        MillenniumDosTitleDosResultObservation);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult
    observe_millennium_dos_title_dos_file_result(
        MillenniumDosTitleDosFileResultObservation);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult observe_millennium_dos_title_dos_vector_result(MillenniumDosTitleDosVectorResultObservation);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult observe_millennium_dos_title_setup_bios_result(MillenniumDosTitleSetupBiosResultObservation);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult observe_millennium_dos_title_far_words(MillenniumDosTitleFarWordsObservation);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult observe_millennium_dos_title_far_word(MillenniumDosTitleFarWordObservation);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult observe_millennium_dos_title_far_byte(MillenniumDosTitleFarByteObservation);
    [[nodiscard]] MillenniumDosTitleInitializationObservationResult observe_millennium_dos_title_continuation(MillenniumDosTitleContinuationObservation);
    [[nodiscard]] MillenniumDosTitleModeTwoDriveResult drive_millennium_dos_title_mode_two(
        MillenniumDosTitleModeTwoDriveRequest);
    [[nodiscard]] MillenniumDosTitleToGameObservationResult
    observe_millennium_dos_title_to_game_call_return(
        MillenniumDosTitleToGameCallReturnObservation observation);
    [[nodiscard]] MillenniumDosTitleToGameObservationResult
    observe_millennium_dos_title_to_game_stack_word(
        MillenniumDosTitleToGameStackWordObservation observation);
    [[nodiscard]] MillenniumDosTitleToGameObservationResult
    observe_millennium_dos_title_to_game_title_termination(
        MillenniumDosTitleToGameInterruptObservation observation);
    [[nodiscard]] MillenniumDosTitleToGameObservationResult
    observe_millennium_dos_title_to_game_parent_exec_return(
        MillenniumDosTitleToGameInterruptObservation observation);
    [[nodiscard]] MillenniumDosTitleToGameObservationResult
    observe_millennium_dos_title_to_game_child_status(
        MillenniumDosTitleToGameInterruptObservation observation);
    [[nodiscard]] MillenniumDosTitleToGameObservationResult
    observe_millennium_dos_title_to_game_exec_request(
        MillenniumDosTitleToGameExecRequest observation);
    [[nodiscard]] MillenniumDosTitleToGameObservationResult
    observe_millennium_dos_title_to_game_process_entry(
        MillenniumDosTitleToGameProcessEntry observation);
    [[nodiscard]] MillenniumDosNativeProcessObservationResult
    observe_millennium_dos_native_private_interrupt_return(
        MillenniumDosNativePrivateInterruptReturnObservation observation);
    [[nodiscard]] MillenniumDosNativeProcessObservationResult
    observe_millennium_dos_native_bios_interrupt_return(
        MillenniumDosNativeBiosInterruptReturnObservation observation);
    [[nodiscard]] std::optional<MillenniumDosTitleToGameCheckpoint>
    millennium_dos_title_to_game_checkpoint() const;
    // A value-only diagnostics view. It is available only for the live,
    // exact Millennium DOS title adapter and is revoked with that adapter.
    [[nodiscard]] std::optional<MillenniumDosStaticDispatchDiagnostics>
    millennium_dos_static_dispatch_diagnostics() const;
    // Value-only view of the exact English DOS child continuation. It starts
    // from a static recovery boundary and records whether a live title-to-game
    // entry and subsequent native observations have connected to it.
    [[nodiscard]] std::optional<MillenniumDosNativeProcessCheckpoint>
    millennium_dos_native_process_checkpoint() const;
    [[nodiscard]] std::optional<MillenniumDosEgaPresentationState>
    millennium_dos_ega_presentation_state() const;
    [[nodiscard]] std::optional<MillenniumDosF4LabelPresentation>
    millennium_dos_f4_label_presentation() const;
    [[nodiscard]] std::optional<MillenniumDosMcgaPresentationState>
    millennium_dos_mcga_presentation_state() const;
    [[nodiscard]] RuntimeInputDisposition observe_input(const RuntimeInputObservation& observation);
    // Advances exactly one recovered Deuteros Amiga opening tick using the
    // coordinator-owned held observation. All non-opening sessions return no
    // result, so SDL cannot accidentally tick a different platform adapter.
    [[nodiscard]] std::optional<DeuterosAmigaVmEvents> tick_deuteros_amiga_opening();
    [[nodiscard]] DeuterosAmigaMainStageDriveResult
    drive_deuteros_amiga_main_stage(std::uint32_t step_limit = 64, bool fire_held = false, bool right_held = false);
    [[nodiscard]] std::optional<std::uint64_t>
    deuteros_amiga_vblank_registration_generation() const;
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    register_deuteros_amiga_main_stage_vblank_server();
    [[nodiscard]] DeuterosAmigaVblankTickResult
    tick_deuteros_amiga_vblank(std::uint64_t expected_generation);
    [[nodiscard]] DeuterosAmigaSessionDriveResult
    drive_deuteros_amiga_session(std::uint32_t step_limit = 64, bool fire_held = false, bool right_held = false);
    // Runs the hash-admitted worker translator only over caller-supplied,
    // explicitly labeled hypothetical memory. It is generation-bound and
    // has no effect on the active runtime session, memory, devices, frames,
    // input, or audio. It does not imply that the original invoked the worker.
    [[nodiscard]] std::optional<std::uint64_t>
    deuteros_amiga_worker_scenario_generation() const;
    [[nodiscard]] DeuterosAmigaWorkerScenarioResult
    evaluate_deuteros_amiga_worker_scenario(std::uint64_t generation,
        std::string scenario_label, std::uint32_t memory_base_address,
        std::span<const std::uint8_t> hypothetical_memory) const;
    [[nodiscard]] DeuterosAmigaInterruptWorkerObservationResult
    observe_deuteros_amiga_interrupt_worker(
        DeuterosAmigaInterruptWorkerEntryObservation observation);
    [[nodiscard]] ActiveNativeSessionDriveResult
    drive_active_native_session(std::uint32_t step_limit = 64, bool deuteros_fire_held = false, bool deuteros_right_held = false);
    // Audio is mixed within the same owner as the recovered VM and is
    // therefore revoked at title handoff/reset. SDL receives only a transient
    // float buffer; it never borrows the opening sound bank or its PCM bytes.
    [[nodiscard]] std::optional<std::vector<float>>
    render_deuteros_amiga_opening_audio(std::size_t frames);
    [[nodiscard]] std::optional<DeuterosAmigaNativeAudioCheckpoint>
    deuteros_amiga_native_audio_checkpoint() const;
    [[nodiscard]] std::optional<std::vector<float>>
    render_deuteros_amiga_native_audio(std::size_t frames);
    [[nodiscard]] MillenniumDosPcSpeakerWriteResult
    observe_millennium_dos_pc_speaker_write(std::uint64_t generation,
        std::uint64_t sequence, std::uint16_t instruction_address,
        std::uint16_t port, std::uint8_t value);
    [[nodiscard]] std::optional<MillenniumDosPcSpeakerCheckpoint>
    millennium_dos_pc_speaker_checkpoint() const;
    [[nodiscard]] std::optional<std::vector<float>>
    render_millennium_dos_pc_speaker_audio(std::size_t frames);
    [[nodiscard]] bool millennium_dos_sibm_sample_playback_active() const;
    [[nodiscard]] std::optional<std::vector<float>>
    render_millennium_dos_sibm_sample_audio(std::size_t frames);
    // Query only: checkpoints never tick or retain a frame outside the active
    // recovered opening session.
    [[nodiscard]] std::optional<DeuterosAmigaOpeningCheckpoint>
    deuteros_amiga_opening_checkpoint() const;
    // These safe copies are the only presentation/title-stage observations
    // SDL should consume. Both are revoked automatically when the session
    // kind changes, admission fails, or the coordinator resets.
    [[nodiscard]] std::optional<DeuterosAmigaOpeningPresentationSnapshot>
    deuteros_amiga_opening_presentation() const;
    [[nodiscard]] std::optional<DeuterosAmigaTitleStageBoundarySnapshot>
    deuteros_amiga_title_stage_boundary() const;
    [[nodiscard]] std::optional<DeuterosAmigaTitleDependencyChainCheckpoint>
    deuteros_amiga_title_dependency_chain_checkpoint() const;
    [[nodiscard]] std::optional<DeuterosAmigaTitleExecCompatibilityCheckpoint>
    deuteros_amiga_title_exec_compatibility_checkpoint() const;
    [[nodiscard]] std::optional<DeuterosAmigaBootstrapFrameSnapshot>
    deuteros_amiga_bootstrap_frame() const;
    [[nodiscard]] DeuterosAmigaMainStageFrame
        deuteros_amiga_main_stage_frame() const;
    [[nodiscard]] std::optional<DeuterosAmigaTitleProgramEntrySnapshot>
    deuteros_amiga_title_program_entry() const;
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    advance_deuteros_amiga_title_program_entry();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_local_prefix();
    [[nodiscard]] DeuterosAmigaTitleExecCompatibilityAdvanceResult
    advance_deuteros_amiga_title_exec_compatibility();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    advance_deuteros_amiga_title_graphics_eon_compatibility();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    advance_deuteros_amiga_post_exec_graphics_eon_compatibility();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    advance_deuteros_amiga_title_startup_eon_compatibility();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    advance_deuteros_amiga_find_task_eon_compatibility();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    advance_deuteros_amiga_add_port_eon_compatibility();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    advance_deuteros_amiga_trackdisk_eon_open_device();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    advance_deuteros_amiga_title_load_eon_media(bool advance_owned_selector = true);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    register_deuteros_amiga_title_interrupt();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_exec_return(DeuterosAmigaObservedExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_open_library_return(DeuterosAmigaObservedOpenLibraryReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_open_library_local_path();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_display_base(DeuterosAmigaObservedDisplayBaseRead);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_custom_chip_write(DeuterosAmigaObservedCustomChipWrite);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_callback_exec_return(DeuterosAmigaObservedCallbackExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_service_setup_exec_return(DeuterosAmigaObservedServiceSetupExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_second_service_exec_return(DeuterosAmigaObservedServiceSetupExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_third_service_exec_return(DeuterosAmigaObservedServiceSetupExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_fourth_service_exec_return(DeuterosAmigaObservedServiceSetupExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_fifth_service_exec_return(DeuterosAmigaObservedServiceSetupExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_controller_pointer_seed();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_service_batch_graphics_return(DeuterosAmigaObservedGraphicsVectorReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_service_batch_runtime_word(DeuterosAmigaObservedServiceWordRead);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_graphics_service_first_return(DeuterosAmigaObservedGraphicsVectorReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_graphics_service_second_return(DeuterosAmigaObservedGraphicsVectorReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_graphics_service_third_return(DeuterosAmigaObservedGraphicsVectorReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_first_graphics_return(DeuterosAmigaObservedGraphicsVectorReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_copy_words(DeuterosAmigaObservedTailCopyWords);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_selection_words(DeuterosAmigaObservedTailSelectionWords);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_second_graphics_return(DeuterosAmigaObservedGraphicsVectorReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_repeated_selection_words(DeuterosAmigaObservedTailSelectionWords);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_repeated_graphics_return(DeuterosAmigaObservedGraphicsVectorReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_repeated_wrapper_graphics_return(DeuterosAmigaObservedGraphicsVectorReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_source_table(DeuterosAmigaObservedTailSourceTable);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_exec_return(DeuterosAmigaObservedTailExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_load_service_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_load_doio_return(DeuterosAmigaObservedTitleLoadDoIoReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_load_doio_status(DeuterosAmigaObservedTitleLoadDoIoStatus);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_load_selector(DeuterosAmigaObservedLoadSelector);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_load_copy_chunk(DeuterosAmigaObservedLoadCopyChunk);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_load_dispatch_table_base(DeuterosAmigaObservedLoadDispatchTableBase);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_load_dispatch_table_word(DeuterosAmigaObservedLoadDispatchTableWord);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_opcode(DeuterosAmigaObservedTitleCommandOpcode);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_operand_byte(DeuterosAmigaObservedTitleCommandOperandByte);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_pointer_long(DeuterosAmigaObservedTitleCommandPointerLong);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_eight_pointer(DeuterosAmigaObservedTitleCommandEightPointer);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_eight_mode(DeuterosAmigaObservedTitleCommandEightMode);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_eight_scale(DeuterosAmigaObservedTitleCommandEightScale);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_call_return(DeuterosAmigaObservedTitleCommandCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_planar_write(DeuterosAmigaObservedTitleCommandPlanarWrite);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_planar_variant_write(DeuterosAmigaObservedTitleCommandPlanarVariantWrite);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_command_negative_service(DeuterosAmigaObservedTitleCommandNegativeService);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_pointer_route(DeuterosAmigaObservedTitlePostCommandPointerRoute);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_graphics_return(DeuterosAmigaObservedGraphicsVectorReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_first_dispatch();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_first_dispatch_header(DeuterosAmigaObservedTitleFirstDispatchHeader);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_first_dispatch_packet();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_first_dispatch_decode();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_first_dispatch_caller_tail();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_first_dispatch_destination_words(DeuterosAmigaObservedTitleFirstDispatchDestinationWords);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_second_dispatch();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_second_dispatch_decode();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_second_dispatch_destination_words(DeuterosAmigaObservedTitleSecondDispatchDestinationWords);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_service_route_prefix();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_service_first_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_service_second_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_service_third_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_nested_words(DeuterosAmigaObservedTitlePostCommandNestedWords);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_nested_call_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_nested_loop();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_continuation_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_pointer_chain(DeuterosAmigaObservedTitlePostCommandPointerChain);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_dispatch_destination(DeuterosAmigaObservedTitlePostCommandDispatchDestination);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_selected_stream();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_descriptor_call_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_command_descriptor_loop();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_descriptor_byte(DeuterosAmigaObservedTitlePostCommandDescriptorByte);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_command_adjusted_dispatch_destination(DeuterosAmigaObservedTitlePostCommandAdjustedDispatchDestination);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_caller_pointer(DeuterosAmigaObservedTitlePostAdjustedCallerPointer);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_object_gate(DeuterosAmigaObservedTitlePostAdjustedObjectGate);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_first_helper_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_second_helper_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_rts_frame(DeuterosAmigaObservedTitlePostAdjustedRtsFrame);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_repeated_nested_words(DeuterosAmigaObservedTitlePostCommandNestedWords);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_repeated_nested_call_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_adjusted_repeated_nested_loop();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_post_adjusted_caller_indirect();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_initializer_eon_prefix();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_caller_indirect_return(DeuterosAmigaObservedTitlePostAdjustedIndirectReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_caller_37180_return(DeuterosAmigaObservedTitlePostAdjusted37180Return);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_mode_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_222c0_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_timer_state(DeuterosAmigaObservedTitlePostAdjustedTimerState);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_4069a_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_join_byte(DeuterosAmigaObservedTitlePostAdjustedJoinByte);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_1f9a4_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_1fe88_return(DeuterosAmigaObservedTitlePostAdjusted1fe88Return);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_final_gate(DeuterosAmigaObservedTitlePostAdjustedFinalGate);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    observe_deuteros_amiga_captured_title_selector_passage(std::uint64_t sequence,
        std::uint32_t incoming_d0,
        std::array<DeuterosAmigaObservedTitleSelectorHelperReturn,2> returns);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult
    observe_deuteros_amiga_captured_title_selector_dispatch(
        DeuterosAmigaObservedTitleSelectorDispatchRead primary,
        std::optional<DeuterosAmigaObservedTitleSelectorDispatchRead> secondary = std::nullopt);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_input_return(DeuterosAmigaObservedTitlePostAdjustedInputReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_post_adjusted_repeated_input_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_copy(DeuterosAmigaObservedTitleTailCopy);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_tail_subroutine();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_initial_service_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_exec_return(DeuterosAmigaObservedTitleTailExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_compare_longs(DeuterosAmigaObservedTitleTailCompareLongs);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_title_tail_controller_long(DeuterosAmigaObservedTitleTailControllerLong);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_title_profile_two_bootstrap();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_reentry_d0(DeuterosAmigaObservedMainStageReentryD0);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_first_exec_return(DeuterosAmigaObservedMainStageExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_second_exec_return(DeuterosAmigaObservedMainStageExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_first_local_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_pointer_service_return(DeuterosAmigaObservedMainStagePointerServiceReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_audio_setup(DeuterosAmigaObservedMainStageAudioSetup);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_main_stage_20994_exec_entry();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_2099e_exec_return(DeuterosAmigaObservedMainStageExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_209ca_exec_return(DeuterosAmigaObservedMainStageExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_209f0_exec_return(DeuterosAmigaObservedMainStageExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_cia_a_bit_set(DeuterosAmigaObservedMainStageCiaABitSet);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_resource_load(DeuterosAmigaObservedMainStageResourceLoad);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_eon_resource_load(std::uint8_t retry_port_value);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_eon_initial_loop_service_return();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult execute_deuteros_amiga_main_stage_first_load_rgb4();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_loop_service_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_main_stage_loop_prepare_body();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_view_wait(DeuterosAmigaObservedViewWait);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_command_palette();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult execute_deuteros_amiga_fade_rgb4();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_fade_buffers();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_outer_counter(DeuterosAmigaObservedOuterCounter);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_outer_service(DeuterosAmigaObservedLoopRequestService);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult begin_deuteros_amiga_disk_transition(AmigaDiskKind selected_disk);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult select_deuteros_amiga_inserted_disk(AmigaDiskKind selected_disk);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_disk_transition_palette_return(DeuterosAmigaObservedDiskTransitionPaletteReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_disk_transition_input(DeuterosAmigaObservedDiskTransitionInput);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_outer_input(DeuterosAmigaObservedOuterInput);
    [[nodiscard]] DeuterosAmigaInputDeviceEonResult observe_deuteros_amiga_sdl_input_event(
        const DeuterosAmigaInputDeviceEonHostEvent& event);
    [[nodiscard]] DeuterosAmigaResponseQueueEonResult
    observe_deuteros_amiga_response_queue_call(
        const DeuterosAmigaResponseQueueCallEvidence& call);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_command_palette_return(DeuterosAmigaObservedMainStageExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_view_selection();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_eon_display_pulse(
        std::uint64_t generation, std::uint64_t tick);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_frame_buffer(DeuterosAmigaObservedFrameBuffer);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_main_stage_scheduler_pass();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult advance_deuteros_amiga_main_stage_record_loop();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_loop_request_service(DeuterosAmigaObservedLoopRequestService);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_optional_resource_cia(DeuterosAmigaObservedOptionalResourceCia);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_loop_graphics_return(DeuterosAmigaObservedMainStageExecReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult execute_deuteros_amiga_main_stage_load_rgb4();
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_loop_prepare_return(DeuterosAmigaObservedLocalCallReturn);
    [[nodiscard]] DeuterosAmigaTitleDependencyObservationResult observe_deuteros_amiga_main_stage_loop_scheduler_return(DeuterosAmigaObservedLocalCallReturn);


    // Active-session transition for a complete, already validated v4/v5
    // trace. The owned result is metadata only and grants no host capability.
    [[nodiscard]] DeuterosAmigaTitleDisplayTraceAdmission
    admit_active_deuteros_amiga_title_display_trace(const ReferenceTrace& trace);
    [[nodiscard]] std::optional<DeuterosAmigaTitleDisplayTraceCheckpoint>
    deuteros_amiga_title_display_trace_checkpoint() const;
    [[nodiscard]] std::optional<DeuterosAmigaTitlePlanarPatchSnapshot>
    deuteros_amiga_title_planar_patch() const;
    [[nodiscard]] std::optional<DeuterosAmigaTitlePlanarSurfaceSnapshot>
    deuteros_amiga_title_planar_surface() const;
    [[nodiscard]] std::optional<DeuterosAmigaTitlePlanarSurfaceSnapshot>
    deuteros_amiga_localized_initializer_title_surface(
        std::string_view language, const Translator& translator) const;
    [[nodiscard]] std::optional<DeuterosAmigaTitlePlanarSurfaceSnapshot>
    deuteros_amiga_localized_language_prompt_surface(
        std::string_view language, const Translator& translator) const;
    // The bootstrap checkpoint reports source facts. Only an explicit XBIOS
    // observation can advance its conditional post-trap source boundary.
    [[nodiscard]] std::optional<DeuterosAtariBootstrapCheckpoint>
    deuteros_atari_bootstrap_checkpoint() const;
    [[nodiscard]] bool observe_deuteros_atari_state1_xbios(DeuterosAtariXbiosObservation observation);
    [[nodiscard]] std::optional<DeuterosAtariBootstrapPresentationSnapshot>
    deuteros_atari_bootstrap_presentation() const;
    [[nodiscard]] bool begin_deuteros_atari_native();
    [[nodiscard]] bool observe_deuteros_atari_mouse_buttons(bool left, bool right);
    [[nodiscard]] bool observe_deuteros_atari_key(unsigned make_code);
    [[nodiscard]] bool observe_deuteros_atari_console_key(unsigned ascii);
    [[nodiscard]] bool observe_deuteros_atari_mouse_position(std::uint16_t x,std::uint16_t y);
    [[nodiscard]] bool select_deuteros_atari_disk2();
    [[nodiscard]] std::optional<DeuterosAtariNativeRuntimeSnapshot> deuteros_atari_native_snapshot() const;
    [[nodiscard]] std::optional<MillenniumAmigaBootstrapPresentationSnapshot>
    millennium_amiga_bootstrap_presentation() const;
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_bootstrap_relocator_overread(MillenniumAmigaBootstrapRelocatorObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_bootstrap_relocator_terminal_jump(MillenniumAmigaBootstrapRelocatorObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_bootstrap_setup_call_return(MillenniumAmigaBootstrapRelocatorObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_bootstrap_first_read_return(MillenniumAmigaBootstrapRelocatorObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_first_stage_entry(MillenniumAmigaFirstStageEntryObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_first_stage_illegal_handler(MillenniumAmigaFirstStageIllegalHandlerObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_second_illegal_handler(MillenniumAmigaSecondIllegalHandlerObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_first_trace_handler(MillenniumAmigaFirstTraceHandlerObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_trace_branch_chain(MillenniumAmigaTraceBranchChainRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_trace_register_prefix(MillenniumAmigaTraceRegisterPrefixRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_bus_error_prefix(MillenniumAmigaBusErrorRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_custom_chip_exec_prefix(MillenniumAmigaCustomChipExecRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_exec_transition(MillenniumAmigaExecTransitionRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_open_graphics(MillenniumAmigaOpenGraphicsRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_allocation(MillenniumAmigaAllocationRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_initialization(MillenniumAmigaGraphicsInitializationRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_view_services(MillenniumAmigaViewServiceRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_interrupt_control(MillenniumAmigaInterruptControlRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_viewport_setup(MillenniumAmigaViewportRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_viewport_return(MillenniumAmigaViewportReturnRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_viewport_io_return(MillenniumAmigaViewportIoReturnRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_next_call(MillenniumAmigaNextCallRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_next_callee(MillenniumAmigaNextCalleeRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_nested_call(MillenniumAmigaNestedCallRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_nested_init(MillenniumAmigaNestedInitRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_audio_init(MillenniumAmigaAudioInitRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_nested_return(MillenniumAmigaNestedReturnRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_table_gate(MillenniumAmigaTableGateRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_table_row(MillenniumAmigaTableRowRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_table_loop(MillenniumAmigaTableLoopRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_table_finish(MillenniumAmigaTableFinishRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_table_return(MillenniumAmigaTableReturnRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_display_select(MillenniumAmigaDisplaySelectRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_display_init(MillenniumAmigaDisplayInitRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_display_pointer(MillenniumAmigaDisplayPointerRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_display_mode(MillenniumAmigaDisplayModeRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_display_row(MillenniumAmigaDisplayRowRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_display_loop(MillenniumAmigaDisplayLoopRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_display_finish(MillenniumAmigaDisplayFinishRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_display_return(MillenniumAmigaDisplayReturnRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_interrupt_server(MillenniumAmigaInterruptServerRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_interrupt_return(MillenniumAmigaInterruptReturnRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_unpack(MillenniumAmigaGraphicsUnpackRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_packets(MillenniumAmigaGraphicsPacketsRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_next_packets(MillenniumAmigaGraphicsNextPacketsRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_word_packets(MillenniumAmigaGraphicsWordPacketsRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_row_packet(MillenniumAmigaGraphicsRowPacketRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_literal_packet(MillenniumAmigaGraphicsLiteralPacketRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_second_row_packet(MillenniumAmigaGraphicsSecondRowPacketRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_third_row_packets(MillenniumAmigaGraphicsThirdRowPacketsRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_fourth_row_packets(MillenniumAmigaGraphicsFourthRowPacketsRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_fifth_sixth_rows(MillenniumAmigaGraphicsFifthSixthRowsRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_long_repeat(MillenniumAmigaGraphicsLongRepeatRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_graphics_full_unpack(MillenniumAmigaGraphicsFullUnpackRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_palette_transition(MillenniumAmigaPaletteTransitionRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_palette_service_return(MillenniumAmigaPaletteServiceReturnRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_palette_final_call(MillenniumAmigaPaletteFinalCallRuntimeObservation);
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorObservationResult observe_millennium_amiga_palette_wait_interrupt(MillenniumAmigaPaletteWaitInterruptRuntimeObservation);
    [[nodiscard]] std::optional<MillenniumAmigaBootstrapRelocatorCheckpoint> millennium_amiga_bootstrap_relocator_checkpoint() const;

    [[nodiscard]] std::optional<MillenniumAtariBootstrapPresentationSnapshot>
    millennium_atari_bootstrap_presentation() const;
    [[nodiscard]] MillenniumAtariConfigConsumerResult
    observe_millennium_atari_status_register(MillenniumAtariStatusRegisterObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_entry_jump(
        MillenniumAtariPostConfigEntryJumpObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_status_register(
        MillenniumAtariStatusRegisterObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_xbios_26_return(
        MillenniumAtariPostConfigXbiosReturnObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_xbios_result(
        MillenniumAtariPostConfigXbiosResultObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_line_a_return(
        MillenniumAtariPostConfigLineAObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_local_call(
        MillenniumAtariPostConfigLocalCallObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_crawcin_branch(
        MillenniumAtariPostConfigCrawcinBranchObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult submit_millennium_atari_sdl_key(std::uint16_t);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_gemdos_fopen(
        MillenniumAtariPostConfigFopenObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_gemdos_fopen_return(
        MillenniumAtariPostConfigFopenReturnObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_post_config_gemdos_fcreate(
        MillenniumAtariPostConfigFcreateObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult
    observe_millennium_atari_post_config_gemdos_fcreate_return(
        MillenniumAtariPostConfigFcreateReturnObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult
    observe_millennium_atari_xbios_selector_two(MillenniumAtariXbiosSelectorTwoObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_xbios_selector_three(MillenniumAtariXbiosSelectorThreeObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_xbios_selector_four(MillenniumAtariXbiosSelectorFourObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_line_a(MillenniumAtariLineAObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_xbios_selector_21(MillenniumAtariXbiosSelector21Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_xbios_selector_6(MillenniumAtariXbiosSelector6Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_bchg_2b55a(MillenniumAtariBchgObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_jsr_2b55a();
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_bsr_2b59a();
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_d0_indexed_byte(MillenniumAtariD0IndexedByteObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_a1_setup();
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_d0_indexed_word(MillenniumAtariD0IndexedWordObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_a0_indexed_word(MillenniumAtariA0IndexedWordObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_loop_iteration_setup();
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_loop_epilogue();
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_movem_frame(MillenniumAtariMovemFrameObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_jsr_2aa68();
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_xbios_selector_38(MillenniumAtariXbiosSelector38Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_jsr_2aa0c();
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_gemdos_selector_61(MillenniumAtariGemdosSelector61Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_jsr_2a5c2();
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_gemdos_selector_63(MillenniumAtariGemdosSelector63Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_gemdos_selector_62(MillenniumAtariGemdosSelector62Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_fread_prefix(MillenniumAtariFreadPrefixObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_jsr_2b2be();
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_source_byte(MillenniumAtariGameInitSourceByteObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_zero_pair(MillenniumAtariGameInitZeroPairObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_game_init_zero_counter_branch();
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_replicated_byte(MillenniumAtariGameInitReplicatedByteObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_swapped_pair(MillenniumAtariGameInitSwappedPairObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_extended_run(MillenniumAtariGameInitExtendedRunObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_game_init_return();
    [[nodiscard]] MillenniumAtariConfigConsumerResult execute_millennium_atari_game_init_palette_copy_prefix();
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_palette_words(MillenniumAtariGameInitPaletteWordsObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_palette_xbios_selector_6(MillenniumAtariGameInitPaletteXbios6Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_palette_recurrence(MillenniumAtariGameInitPaletteRecurrenceObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_palette_rts(MillenniumAtariGameInitPaletteRtsObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_second_config_fopen(MillenniumAtariGemdosSelector61Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_second_config_fread(MillenniumAtariGemdosSelector63Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_second_config_fclose(MillenniumAtariGemdosSelector62Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_second_config_rts(MillenniumAtariGameInitSecondConfigRtsObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_second_config_xbios_38(MillenniumAtariXbiosSelector38Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_config_final_rts(MillenniumAtariGameInitSecondConfigRtsObservation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_post_config_fopen(MillenniumAtariGemdosSelector61Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_post_config_fread(MillenniumAtariGemdosSelector63Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_post_config_fclose(MillenniumAtariGemdosSelector62Observation);
    [[nodiscard]] MillenniumAtariConfigConsumerResult observe_millennium_atari_game_init_post_config_rts(MillenniumAtariGameInitSecondConfigRtsObservation);
    // This is a transient, trace-gated exception for the proven GX suffix.
    // It does not acquire or publish a game runtime. Its result privately
    // owns the exact transient parser bytes required by its span-based
    // session; no bytes cross its public API. Every other trace remains
    // diagnostics-only.
    [[nodiscard]] MillenniumDosGxStartupTraceAdmission
    admit_millennium_dos_gx_startup_reference_trace(const ReferenceTrace& trace) const;
    // A transient, hash-checked replay of the finite title-to-game handoff.
    // It returns only a native terminal EXEC boundary and never publishes a
    // runtime or child process.
    [[nodiscard]] MillenniumDosTitleHandoffTraceAdmission
    admit_millennium_dos_title_handoff_reference_trace(const ReferenceTrace& trace) const;
    // Active-session transition: unlike the diagnostics-only helper above,
    // this requires the exact English DOS adapter to have independently
    // reached its title-handoff boundary before it owns the admitted suffix.
    [[nodiscard]] MillenniumDosGxActiveTraceAdmission
    admit_active_millennium_dos_gx_startup_reference_trace(const ReferenceTrace& trace);
    [[nodiscard]] std::optional<MillenniumDosGxStartupCheckpoint>
    millennium_dos_gx_startup_checkpoint() const;
    [[nodiscard]] MillenniumDosPostOverlayObservationResult
    observe_millennium_dos_post_overlay_private_interrupt_return(
        MillenniumDosPostOverlayPrivateInterruptReturnObservation observation);
    [[nodiscard]] MillenniumDosPostOverlayObservationResult
    observe_millennium_dos_post_overlay_call_return(
        MillenniumDosPostOverlayCallReturnObservation observation);
    [[nodiscard]] MillenniumDosPostOverlayObservationResult
    observe_millennium_dos_post_overlay_al(MillenniumDosPostOverlayAlObservation observation);
    [[nodiscard]] MillenniumDosPostOverlayObservationResult
    observe_millennium_dos_post_overlay_runtime_byte(
        MillenniumDosPostOverlayRuntimeByteObservation observation);
    [[nodiscard]] std::optional<MillenniumDosPostOverlayLoopCheckpoint>
    millennium_dos_post_overlay_loop_checkpoint() const;
    [[nodiscard]] MillenniumDosPostOverlayObservationResult complete_millennium_dos_handler(MillenniumDosHandlerCompletionObservation);
    [[nodiscard]] std::optional<MillenniumDosHandlerCompletionCheckpoint> millennium_dos_handler_completion_checkpoint() const;
    [[nodiscard]] MillenniumDosTenthFunctionObservationResult
    observe_millennium_dos_tenth_function_dispatch(
        MillenniumDosTenthFunctionDispatchObservation observation);
    [[nodiscard]] MillenniumDosTenthFunctionObservationResult
    observe_millennium_dos_tenth_function_word(MillenniumDosTenthFunctionWordObservation observation);
    [[nodiscard]] MillenniumDosTenthFunctionObservationResult
    observe_millennium_dos_tenth_function_byte(MillenniumDosTenthFunctionByteObservation observation);
    [[nodiscard]] MillenniumDosTenthFunctionObservationResult
    observe_millennium_dos_tenth_function_call_return(
        MillenniumDosTenthFunctionCallReturnObservation observation);
    [[nodiscard]] MillenniumDosTenthFunctionObservationResult
    observe_millennium_dos_tenth_function_zero_flag(
        MillenniumDosTenthFunctionZeroFlagObservation observation);
    [[nodiscard]] MillenniumDosTenthFunctionObservationResult
    observe_millennium_dos_tenth_function_bl(MillenniumDosTenthFunctionBlObservation observation);
    [[nodiscard]] std::optional<MillenniumDosTenthFunctionCheckpoint>
    millennium_dos_tenth_function_checkpoint() const;
    [[nodiscard]] MillenniumDosSeventhFunctionObservationResult
    observe_millennium_dos_seventh_function_dispatch(MillenniumDosSeventhFunctionDispatchObservation observation);
    [[nodiscard]] MillenniumDosSeventhFunctionObservationResult
    observe_millennium_dos_seventh_function_word(MillenniumDosSeventhFunctionWordObservation observation);
    [[nodiscard]] MillenniumDosSeventhFunctionObservationResult
    observe_millennium_dos_seventh_function_byte(MillenniumDosSeventhFunctionByteObservation observation);
    [[nodiscard]] MillenniumDosSeventhFunctionObservationResult
    observe_millennium_dos_seventh_function_call_return(MillenniumDosSeventhFunctionCallReturnObservation observation);
    [[nodiscard]] MillenniumDosSeventhFunctionObservationResult
    observe_millennium_dos_seventh_function_returned_bx(MillenniumDosSeventhFunctionReturnedBxObservation observation);
    [[nodiscard]] std::optional<MillenniumDosSeventhFunctionCheckpoint>
    millennium_dos_seventh_function_checkpoint() const;
    [[nodiscard]] MillenniumDosSixthFunctionObservationResult
    observe_millennium_dos_sixth_function_dispatch(MillenniumDosSixthFunctionDispatchObservation observation);
    [[nodiscard]] MillenniumDosSixthFunctionObservationResult
    observe_millennium_dos_sixth_function_word(MillenniumDosSixthFunctionWordObservation observation);
    [[nodiscard]] MillenniumDosSixthFunctionObservationResult
    observe_millennium_dos_sixth_function_byte(MillenniumDosSixthFunctionByteObservation observation);
    [[nodiscard]] MillenniumDosSixthFunctionObservationResult
    observe_millennium_dos_sixth_function_call_return(MillenniumDosSixthFunctionCallReturnObservation observation);
    [[nodiscard]] MillenniumDosSixthFunctionObservationResult
    observe_millennium_dos_sixth_function_bl(MillenniumDosSixthFunctionBlObservation observation);
    [[nodiscard]] MillenniumDosSixthFunctionObservationResult
    observe_millennium_dos_sixth_function_al(MillenniumDosSixthFunctionAlObservation observation);
    [[nodiscard]] MillenniumDosSixthFunctionObservationResult begin_millennium_dos_sixth_function_restoration();
    [[nodiscard]] MillenniumDosSixthFunctionObservationResult begin_millennium_dos_sixth_function_caller_helper_prefix();
    [[nodiscard]] std::optional<MillenniumDosSixthFunctionCheckpoint>
    millennium_dos_sixth_function_checkpoint() const;
    [[nodiscard]] MillenniumDosEighthFunctionObservationResult
    observe_millennium_dos_eighth_function_dispatch(MillenniumDosEighthFunctionDispatchObservation observation);
    [[nodiscard]] MillenniumDosEighthFunctionObservationResult
    observe_millennium_dos_eighth_function_call_return(MillenniumDosEighthFunctionCallReturnObservation observation);
    [[nodiscard]] MillenniumDosEighthFunctionObservationResult
    observe_millennium_dos_eighth_function_bl(MillenniumDosEighthFunctionBlObservation observation);
    [[nodiscard]] std::optional<MillenniumDosEighthFunctionCheckpoint>
    millennium_dos_eighth_function_checkpoint() const;
    [[nodiscard]] MillenniumDosNinthFunctionObservationResult observe_millennium_dos_ninth_function_dispatch(MillenniumDosNinthFunctionDispatchObservation);
    [[nodiscard]] MillenniumDosNinthFunctionObservationResult observe_millennium_dos_ninth_function_word(MillenniumDosNinthFunctionWordObservation);
    [[nodiscard]] MillenniumDosNinthFunctionObservationResult observe_millennium_dos_ninth_function_byte(MillenniumDosNinthFunctionByteObservation);
    [[nodiscard]] MillenniumDosNinthFunctionObservationResult observe_millennium_dos_ninth_function_call_return(MillenniumDosNinthFunctionCallReturnObservation);
    [[nodiscard]] std::optional<MillenniumDosNinthFunctionCheckpoint> millennium_dos_ninth_function_checkpoint() const;
    [[nodiscard]] MillenniumDosNinthHandoffObservationResult observe_millennium_dos_ninth_handoff_entry(MillenniumDosNinthHandoffEntryObservation);[[nodiscard]] MillenniumDosNinthHandoffObservationResult observe_millennium_dos_ninth_handoff_byte(MillenniumDosNinthHandoffByteObservation);[[nodiscard]] MillenniumDosNinthHandoffObservationResult observe_millennium_dos_ninth_handoff_word(MillenniumDosNinthHandoffWordObservation);[[nodiscard]] MillenniumDosNinthHandoffObservationResult observe_millennium_dos_ninth_handoff_call_return(MillenniumDosNinthHandoffCallReturnObservation);[[nodiscard]] MillenniumDosNinthHandoffObservationResult observe_millennium_dos_ninth_handoff_zero_flag(MillenniumDosNinthHandoffZeroFlagObservation);[[nodiscard]] MillenniumDosNinthHandoffObservationResult observe_millennium_dos_ninth_handoff_bl(MillenniumDosNinthHandoffBlObservation);[[nodiscard]] std::optional<MillenniumDosNinthHandoffCheckpoint> millennium_dos_ninth_handoff_checkpoint()const;
    [[nodiscard]] MillenniumDosFourthFunctionObservationResult observe_millennium_dos_fourth_function_dispatch(MillenniumDosFourthFunctionDispatchObservation);
    [[nodiscard]] MillenniumDosFourthFunctionObservationResult observe_millennium_dos_fourth_function_word(MillenniumDosFourthFunctionWordObservation);
    [[nodiscard]] MillenniumDosFourthFunctionObservationResult observe_millennium_dos_fourth_function_call_return(MillenniumDosFourthFunctionCallReturnObservation);
    [[nodiscard]] std::optional<MillenniumDosFourthFunctionCheckpoint> millennium_dos_fourth_function_checkpoint() const;
    [[nodiscard]] MillenniumDosFifthFunctionObservationResult observe_millennium_dos_fifth_function_dispatch(MillenniumDosFifthFunctionDispatchObservation); [[nodiscard]] MillenniumDosFifthFunctionObservationResult observe_millennium_dos_fifth_function_call_return(MillenniumDosFifthFunctionCallReturnObservation); [[nodiscard]] std::optional<MillenniumDosFifthFunctionCheckpoint> millennium_dos_fifth_function_checkpoint()const;
    [[nodiscard]] MillenniumDosThirdFunctionObservationResult observe_millennium_dos_third_function_dispatch(MillenniumDosThirdFunctionDispatchObservation);
    [[nodiscard]] MillenniumDosThirdFunctionObservationResult observe_millennium_dos_third_function_word(MillenniumDosThirdFunctionWordObservation);
    [[nodiscard]] MillenniumDosThirdFunctionObservationResult observe_millennium_dos_third_function_call_return(MillenniumDosThirdFunctionCallReturnObservation);
    [[nodiscard]] MillenniumDosThirdFunctionObservationResult observe_millennium_dos_third_function_bl(MillenniumDosThirdFunctionBlObservation);
    [[nodiscard]] std::optional<MillenniumDosThirdFunctionCheckpoint> millennium_dos_third_function_checkpoint() const;
    [[nodiscard]] MillenniumDosFirstFunctionObservationResult observe_millennium_dos_first_function_dispatch(MillenniumDosFirstFunctionDispatchObservation);
    [[nodiscard]] MillenniumDosFirstFunctionObservationResult observe_millennium_dos_first_function_call_return(MillenniumDosFirstFunctionCallReturnObservation);
    [[nodiscard]] MillenniumDosFirstFunctionObservationResult observe_millennium_dos_first_function_bl(MillenniumDosFirstFunctionBlObservation);
    [[nodiscard]] std::optional<MillenniumDosFirstFunctionCheckpoint> millennium_dos_first_function_checkpoint() const;
    [[nodiscard]] MillenniumDosSecondFunctionObservationResult observe_millennium_dos_second_function_dispatch(MillenniumDosSecondFunctionDispatchObservation);
    [[nodiscard]] MillenniumDosSecondFunctionObservationResult observe_millennium_dos_second_function_runtime_byte(MillenniumDosSecondFunctionRuntimeByteObservation);
    [[nodiscard]] MillenniumDosSecondFunctionObservationResult observe_millennium_dos_second_function_call_return(MillenniumDosSecondFunctionCallReturnObservation);
    [[nodiscard]] MillenniumDosSecondFunctionObservationResult observe_millennium_dos_second_function_bl(MillenniumDosSecondFunctionBlObservation);
    [[nodiscard]] std::optional<MillenniumDosSecondFunctionCheckpoint> millennium_dos_second_function_checkpoint() const;
    [[nodiscard]] MillenniumDosSecondFunctionCallbackObservationResult observe_millennium_dos_second_function_callback_entry(MillenniumDosSecondFunctionCallbackEntryObservation);
    [[nodiscard]] MillenniumDosSecondFunctionCallbackObservationResult observe_millennium_dos_second_function_callback_runtime_byte(MillenniumDosSecondFunctionCallbackRuntimeByteObservation);
    [[nodiscard]] MillenniumDosSecondFunctionCallbackObservationResult observe_millennium_dos_second_function_callback_runtime_word(MillenniumDosSecondFunctionCallbackRuntimeWordObservation);
    [[nodiscard]] MillenniumDosSecondFunctionCallbackObservationResult observe_millennium_dos_second_function_callback_call_return(MillenniumDosSecondFunctionCallbackCallReturnObservation);
    [[nodiscard]] MillenniumDosSecondFunctionCallbackObservationResult observe_millennium_dos_second_function_callback_bl(MillenniumDosSecondFunctionCallbackBlObservation);
    [[nodiscard]] MillenniumDosSecondFunctionCallbackObservationResult observe_millennium_dos_second_function_callback_jump_entry(MillenniumDosSecondFunctionCallbackJumpEntryObservation);
    [[nodiscard]] MillenniumDosSecondFunctionCallbackObservationResult observe_millennium_dos_second_function_callback_external_return(MillenniumDosSecondFunctionCallbackExternalReturnObservation);
    [[nodiscard]] std::optional<MillenniumDosSecondFunctionCallbackCheckpoint> millennium_dos_second_function_callback_checkpoint() const;
    [[nodiscard]] std::optional<NativeRuntimeMemoryCheckpoint> native_runtime_memory_checkpoint() const;
    // Read-only diagnostic projection at the idle DOS map boundary. This does
    // not execute DOS file I/O or establish that a resumable save is available.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> project_millennium_dos_save_bytes() const;
    [[nodiscard]] std::optional<std::vector<std::optional<std::uint8_t>>>
        inspect_millennium_dos_save_bytes() const;
    [[nodiscard]] std::optional<std::vector<NativeRuntimeMemoryCell>> native_runtime_display_cells() const;
    [[nodiscard]] std::optional<std::size_t> native_runtime_memory_revision() const;
    [[nodiscard]] std::optional<std::size_t> native_runtime_display_revision() const;
    [[nodiscard]] std::optional<NativeRuntimeMemoryDiagnostics> native_runtime_memory_diagnostics() const;
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_byte(MillenniumDosBdfByteObservation);[[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_word(MillenniumDosBdfWordObservation);[[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_far_byte(MillenniumDosBdfFarByteObservation);[[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_poll_return(MillenniumDosBdfPollReturnObservation);[[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_mapping_return(MillenniumDosBdfMappingReturnObservation);[[nodiscard]]std::optional<MillenniumDosBdfCheckpoint>millennium_dos_bdf_checkpoint()const;
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_external_return(MillenniumDosBdfExternalReturnObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_terminal_jump(MillenniumDosBdfTerminalJumpObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_mode_two_byte(MillenniumDosBdfByteObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_mode_two_word(MillenniumDosBdfWordObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_mode_two_far_word(MillenniumDosBdfModeTwoFarWordObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_mode_two_far_byte(MillenniumDosBdfModeTwoFarByteObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_mode_two_external_return(MillenniumDosBdfExternalReturnObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_other_mode_byte(MillenniumDosBdfByteObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_other_mode_word(MillenniumDosBdfWordObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_other_mode_external_return(MillenniumDosBdfExternalReturnObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_other_mode_far_word(MillenniumDosBdfModeTwoFarWordObservation);
    [[nodiscard]] MillenniumDosBdfObservationResult observe_millennium_dos_bdf_other_mode_far_byte(MillenniumDosBdfModeTwoFarByteObservation);
    [[nodiscard]] MillenniumDosSharedHelperObservationResult observe_millennium_dos_shared_helper_entry(MillenniumDosSharedHelperEntryObservation);
    [[nodiscard]] MillenniumDosSharedHelperObservationResult observe_millennium_dos_shared_helper_word(MillenniumDosSharedHelperWordObservation);
    [[nodiscard]] MillenniumDosSharedHelperObservationResult observe_millennium_dos_shared_helper_far_word(MillenniumDosSharedHelperFarWordObservation);
    [[nodiscard]] MillenniumDosSharedHelperObservationResult observe_millennium_dos_shared_helper_call_return(MillenniumDosSharedHelperCallReturnObservation);
    [[nodiscard]] MillenniumDosSharedHelperObservationResult observe_millennium_dos_shared_helper_external_return(MillenniumDosSharedHelperExternalReturnObservation);
    [[nodiscard]] std::optional<MillenniumDosSharedHelperCheckpoint> millennium_dos_shared_helper_checkpoint()const;
    [[nodiscard]] MillenniumDosSharedHelperObservationResult observe_millennium_dos_special_action_helper_entry(MillenniumDosSpecialActionHelperEntryObservation);
    [[nodiscard]] MillenniumDosSharedHelperObservationResult observe_millennium_dos_special_action_external_return(MillenniumDosSharedHelperExternalReturnObservation);
    [[nodiscard]] MillenniumDosGxAdapterObservationResult observe_millennium_dos_second_special_action_adapter_entry(MillenniumDosGxAdapterEntryObservation);
    [[nodiscard]] MillenniumDosGxAdapterObservationResult observe_millennium_dos_gx_adapter_segment(MillenniumDosGxAdapterWordObservation);
    [[nodiscard]] MillenniumDosGxAdapterObservationResult observe_millennium_dos_gx_adapter_transfer(MillenniumDosGxAdapterTransferObservation);
    [[nodiscard]] MillenniumDosGxAdapterObservationResult observe_millennium_dos_gx_adapter_overlay_return(MillenniumDosGxAdapterReturnObservation);
    [[nodiscard]] MillenniumDosGxAdapterObservationResult observe_millennium_dos_gx_adapter_return(MillenniumDosGxAdapterReturnObservation);
    [[nodiscard]] MillenniumDosGxAdapterObservationResult observe_millennium_dos_second_special_action_return(MillenniumDosGxAdapterReturnObservation);
    [[nodiscard]] std::optional<MillenniumDosGxAdapterCheckpoint> millennium_dos_gx_adapter_checkpoint() const;
    [[nodiscard]] std::optional<MillenniumDosOwnedFunctionDiagnostics>
    millennium_dos_owned_function_diagnostics() const;

private:
    [[nodiscard]] std::optional<std::uint32_t> advance_deuteros_shuttle_response(
        std::uint32_t entry, NativeRuntimeMemory& memory);
    [[nodiscard]] std::optional<DeuterosAmigaTitlePlanarSurfaceSnapshot>
    deuteros_amiga_localized_initializer_title_surface_base(
        std::string_view language, const Translator& translator) const;
    [[nodiscard]] ActiveNativeSessionDriveResult drive_active_native_session_once(
        std::uint32_t step_limit, bool deuteros_fire_held, bool deuteros_right_held);
    void observe_owned_millennium_startup_private_return(
        const MillenniumDosNativePrivateInterruptReturnObservation& observation);
    void advance_deuteros_amiga_title_planar_candidate();
    [[nodiscard]] MillenniumDosSoundDriverLoadObservationResult
    begin_millennium_dos_sound_driver_load(std::uint64_t sequence,
        std::uint16_t code_segment,
        MillenniumDosSoundDriverCodeSegmentProvenance provenance);
    [[nodiscard]] bool advance_millennium_dos_title_local_continuation(
        std::string& error);
    [[nodiscard]] bool start_millennium_dos_title_eon_compatibility(
        std::string& error);
    // Central exact-media gate for the recovered title successor. Future
    // sound-driver ownership may call this only after it has advanced the
    // same owned title session to handed_off; it is intentionally not a
    // public bypass around the missing driver ABI.
    [[nodiscard]] bool prepare_millennium_dos_title_to_game_after_handoff();
    std::optional<ResolvedLaunchRequest> active_;
    // Monotonic token prevents a scenario request from an earlier acquisition
    // being accepted after reset/relaunch, including same-release relaunches.
    std::uint64_t runtime_generation_counter_ = 0;
    std::uint64_t active_runtime_generation_ = 0;
    std::uint64_t millennium_dos_int1c_last_delivery_ = 0;
    bool millennium_dos_int1c_bios_owned_ = false;
    // The exact archive/direct-media admission backing for this generation.
    // It is published only after every adapter succeeds and is cleared after
    // all span-based sessions during reset/revocation.
    std::optional<VerifiedReleaseMedia> active_media_;
    std::optional<MillenniumDosRuntimeAssets> millennium_dos_;
    std::unique_ptr<MillenniumDosSoundSelectionSession> millennium_dos_sound_selection_;
    std::unique_ptr<MillenniumDosTitleSession> millennium_dos_title_;
    std::optional<MillenniumDosSoundDriverLoadSession> millennium_dos_sound_driver_load_;
    std::uint64_t millennium_dos_sound_driver_load_generation_=0;
    std::uint64_t millennium_dos_sound_driver_load_last_sequence_=0;
    MillenniumDosSoundDriverCodeSegmentProvenance
        millennium_dos_sound_driver_code_segment_provenance_=
            MillenniumDosSoundDriverCodeSegmentProvenance::external_observation;
    std::optional<MillenniumDosVideoDriverLoadSession> millennium_dos_video_driver_load_;
    std::uint64_t millennium_dos_video_driver_load_generation_ = 0;
    std::uint64_t millennium_dos_video_driver_load_last_sequence_ = 0;
    std::optional<MillenniumDosVideoFunctionZeroSession> millennium_dos_video_function_zero_;
    std::optional<MillenniumDosVideoFunctionZeroEonCompatibilityService>
        millennium_dos_video_function_zero_eon_compatibility_;
    std::optional<MillenniumDosVideoFunctionFourEonCheckpoint>
        millennium_dos_video_function_four_eon_compatibility_;
    std::optional<MillenniumDosVideoFunctionNineteenEonCheckpoint>
        millennium_dos_video_function_nineteen_eon_compatibility_;
    std::optional<MillenniumDosVirtualVgaEonPaletteCheckpoint>
        millennium_dos_virtual_vga_eon_palette_;
    std::optional<MillenniumDosTitleMemoryEonCheckpoint>
        millennium_dos_title_memory_eon_compatibility_;
    std::optional<MillenniumDosTitleFileEonCheckpoint>
        millennium_dos_title_file_eon_compatibility_;
    std::optional<MillenniumDosTitleLibraryReadEonCheckpoint>
        millennium_dos_title_library_read_eon_compatibility_;
    std::optional<MillenniumDosVirtualVgaEonPaletteBlockCheckpoint>
        millennium_dos_virtual_vga_eon_palette_block_;
    std::optional<MillenniumDosTitleDosVectorZeroEonCheckpoint>
        millennium_dos_title_dos_vector_zero_eon_compatibility_;
    std::optional<MillenniumDosTitleVirtualDosVectorPolicyEonCheckpoint>
        millennium_dos_title_virtual_dos_vector_policy_eon_;
    std::optional<MillenniumDosTitleInt15EonNoCassetteResult>
        millennium_dos_title_int15_eon_no_cassette_;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService>
        millennium_dos_virtual_vga_eon_compatibility_;
    std::optional<MillenniumDosF4LabelPresentation> millennium_dos_research_presentation_;
    std::optional<MillenniumDosF4LabelPresentation> millennium_dos_console_mode_presentation_;
    std::optional<MillenniumDosColonyListCursor> millennium_dos_colony_list_;
    std::optional<MillenniumDosHomeOrderTextCursor> millennium_dos_home_order_text_;
    std::optional<MillenniumDosHomeOrderTextCursor> millennium_dos_target_order_text_;
    std::optional<MillenniumDosHomeOrderInlineCursor> millennium_dos_home_order_inline_;
    std::optional<MillenniumDosHomeOrderInlineCursor> millennium_dos_target_order_inline_;
    std::optional<MillenniumDosHomeOrderCallerFrame> millennium_dos_home_order_caller_frame_;
    std::optional<MillenniumDosTargetOrderCallerFrame> millennium_dos_target_order_caller_frame_;
    std::optional<MillenniumDosF4LabelPresentation> millennium_dos_home_order_object_presentation_;
    std::shared_ptr<MillenniumDosResearchDebitAnimation> millennium_dos_research_debit_animation_;
    struct MillenniumDosResearchSavedScreen {
        std::uint64_t generation = 0;
        std::uint16_t segment = 0, offset = 0;
        std::string sha256;
        bool research_object = false;
    };
    std::optional<MillenniumDosResearchSavedScreen> millennium_dos_research_saved_screen_;
    std::optional<std::uint64_t> millennium_dos_industry_input_released_generation_;
    std::optional<MillenniumDosF4LabelPresentation> millennium_dos_bulletin_records_;
    MillenniumDosPostGxMcgaDacPolicy millennium_dos_post_gx_mcga_dac_policy_;
    std::optional<MillenniumDosPostGxMcgaInterruptFrame> millennium_dos_post_gx_mcga_interrupt_frame_;
    std::optional<MillenniumDosPostGxMcgaStartupCallerFrame> millennium_dos_post_gx_mcga_startup_frame_;
    std::optional<std::uint16_t> millennium_dos_post_gx_mcga_startup_return_;
    std::uint64_t millennium_dos_video_function_zero_generation_ = 0;
    std::uint64_t millennium_dos_video_function_zero_last_sequence_ = 0;
    std::optional<MillenniumDosCompatibilityRunner> millennium_dos_compatibility_runner_;
    std::optional<MillenniumDosTitleExecEntrySession> millennium_dos_title_exec_entry_;
    std::optional<MillenniumDosTitleChildCompatibilityService>
        millennium_dos_title_child_compatibility_;
    std::optional<MillenniumDosTitleComCompatibilityService>
        millennium_dos_title_com_compatibility_;
    std::optional<MillenniumDosVideoDriverEonCompatibilityService>
        millennium_dos_video_driver_eon_compatibility_;
    std::optional<MillenniumDosTitleInitializationSession>
        millennium_dos_title_initialization_;
    std::optional<MillenniumDosTitleKeyboardEonCompatibilityService>
        millennium_dos_title_keyboard_eon_compatibility_;
    std::optional<MillenniumDosTitleToGameSession> millennium_dos_title_to_game_;
    std::optional<MillenniumDosGameComCompatibilityCheckpoint>
        millennium_dos_game_com_compatibility_;
    std::optional<MillenniumDosGameFunctionFourEonCheckpoint>
        millennium_dos_game_function_four_eon_compatibility_;
    std::uint64_t millennium_dos_title_to_game_generation_ = 0;
    std::uint64_t millennium_dos_title_to_game_last_sequence_ = 0;
    std::optional<MillenniumDosGxStartupTraceAdmission> millennium_dos_gx_startup_;
    std::optional<MillenniumDosNativeProcessAdmission> millennium_dos_native_process_;
    std::optional<MillenniumDosMapTargetStack> millennium_dos_map_target_stack_;
    // This span-based session is destroyed before its preceding admission,
    // whose exact verified game buffer is its sole backing owner.
    std::optional<MillenniumDosPostOverlayLoopSession> millennium_dos_post_overlay_loop_;
    std::optional<MillenniumDosHandlerCompletionCheckpoint> millennium_dos_handler_completion_;
    std::optional<MillenniumDosSeventhFunctionSession> millennium_dos_seventh_function_;
    std::optional<MillenniumDosSixthFunctionSession> millennium_dos_sixth_function_;
    std::optional<MillenniumDosEighthFunctionSession> millennium_dos_eighth_function_;
    std::optional<MillenniumDosNinthFunctionSession> millennium_dos_ninth_function_;
    std::optional<MillenniumDosNinthFunctionHandoffSession> millennium_dos_ninth_handoff_;
    std::optional<MillenniumDosFourthFunctionSession> millennium_dos_fourth_function_;
    std::optional<MillenniumDosFifthFunctionSession> millennium_dos_fifth_function_;
    std::optional<MillenniumDosThirdFunctionSession> millennium_dos_third_function_;
    std::optional<MillenniumDosFirstFunctionSession> millennium_dos_first_function_;
    std::optional<MillenniumDosSecondFunctionSession> millennium_dos_second_function_;
    std::optional<MillenniumDosSecondFunctionCallbackSession> millennium_dos_second_function_callback_;
    std::optional<MillenniumDosExternalTransferAdmission> millennium_dos_second_function_callback_transfer_;
    std::optional<MillenniumDosBdfServiceSession> millennium_dos_bdf_service_;
    std::optional<MillenniumDosExternalTransferAdmission> millennium_dos_bdf_terminal_transfer_;
    std::optional<MillenniumDosBdfModeTwoSession> millennium_dos_bdf_mode_two_;
    std::optional<MillenniumDosBdfOtherModeSession> millennium_dos_bdf_other_mode_;
    std::optional<MillenniumDosSharedHelperSession> millennium_dos_shared_helper_;
    std::optional<MillenniumDosSharedHelperEntryObservation> millennium_dos_shared_helper_entry_;
    std::optional<MillenniumDosSharedHelperExternalReturnObservation> millennium_dos_shared_helper_return_;
    std::optional<MillenniumDosGameSession> millennium_dos_special_action_;
    std::optional<MillenniumDosSharedHelperExternalReturnObservation> millennium_dos_special_action_return_;
    std::optional<MillenniumDosGxOverlayAdapterSession> millennium_dos_gx_adapter_;
    std::optional<MillenniumDosGxAdapterEntryObservation> millennium_dos_gx_adapter_entry_;
    std::optional<MillenniumDosGxAdapterWordObservation> millennium_dos_gx_adapter_segment_;
    std::optional<MillenniumDosGxAdapterTransferObservation> millennium_dos_gx_adapter_transfer_;
    std::optional<MillenniumDosGxAdapterReturnObservation> millennium_dos_gx_overlay_return_;
    std::optional<MillenniumDosGxAdapterReturnObservation> millennium_dos_gx_adapter_return_;
    std::optional<MillenniumDosGxAdapterReturnObservation> millennium_dos_second_special_action_return_;
    std::optional<NativeRuntimeMemory> native_runtime_memory_;
    // BIOS keyboard bytes delivered to the DOS console after the game loop starts.
    bool millennium_dos_console_enabled_ = false;
    std::optional<MillenniumDosMouseState> millennium_dos_mouse_state_;
    MillenniumDosLogicalPointer millennium_dos_pointer_;
    bool millennium_dos_file_error_input_released_ = false;
    bool millennium_dos_file_error_input_completed_ = false;
    MillenniumDosEonSlotStore millennium_dos_eon_slots_;
    std::vector<std::uint8_t> millennium_dos_console_bytes_;
    MillenniumDosPcSpeaker millennium_dos_pc_speaker_;
    std::optional<MillenniumDosPcSpeakerCheckpoint> millennium_dos_pc_speaker_checkpoint_;
    std::optional<MillenniumDosSibmSamplePlayback> millennium_dos_sibm_sample_playback_;
    std::optional<MillenniumDosTenthFunctionSession> millennium_dos_tenth_function_;
    std::unique_ptr<MillenniumAmigaBootstrapSession> millennium_amiga_;
    std::optional<MillenniumAmigaBootstrapRelocatorSession> millennium_amiga_relocator_;
    std::uint64_t millennium_amiga_relocator_generation_ = 0;
    std::optional<std::uint64_t> millennium_amiga_relocator_overread_sequence_;
    std::optional<std::uint64_t> millennium_amiga_relocator_terminal_sequence_;
    std::optional<std::uint64_t> millennium_amiga_setup_return_sequence_;
    std::optional<std::uint64_t> millennium_amiga_first_read_return_sequence_;
    std::optional<std::uint64_t> millennium_amiga_first_stage_entry_sequence_;
    std::optional<std::uint64_t> millennium_amiga_first_stage_illegal_sequence_;
    std::optional<std::uint64_t> millennium_amiga_second_illegal_sequence_;
    std::optional<std::uint64_t> millennium_amiga_first_trace_sequence_;
    std::optional<std::uint64_t> millennium_amiga_trace_branch_chain_sequence_;
    std::optional<std::uint64_t> millennium_amiga_trace_register_prefix_sequence_;
    std::optional<std::uint64_t> millennium_amiga_bus_error_prefix_sequence_;
    std::optional<std::uint64_t> millennium_amiga_custom_chip_exec_prefix_sequence_;
    std::optional<std::uint64_t> millennium_amiga_exec_transition_sequence_;
    std::optional<std::uint64_t> millennium_amiga_open_graphics_sequence_;
    std::optional<std::uint64_t> millennium_amiga_allocation_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_initialization_sequence_;
    std::optional<std::uint64_t> millennium_amiga_view_service_sequence_;
    std::optional<std::uint64_t> millennium_amiga_interrupt_control_sequence_;
    std::optional<std::uint64_t> millennium_amiga_viewport_setup_sequence_;
    std::optional<std::uint64_t> millennium_amiga_viewport_return_sequence_;
    std::optional<std::uint64_t> millennium_amiga_viewport_io_return_sequence_;
    std::optional<std::uint64_t> millennium_amiga_next_call_sequence_;
    std::optional<std::uint64_t> millennium_amiga_next_callee_sequence_;
    std::optional<std::uint64_t> millennium_amiga_nested_call_sequence_;
    std::optional<std::uint64_t> millennium_amiga_nested_init_sequence_;
    std::optional<std::uint64_t> millennium_amiga_audio_init_sequence_;
    std::optional<std::uint64_t> millennium_amiga_nested_return_sequence_;
    std::optional<std::uint64_t> millennium_amiga_table_gate_sequence_;
    std::optional<std::uint64_t> millennium_amiga_table_row_sequence_;
    std::optional<std::uint64_t> millennium_amiga_table_loop_sequence_;
    std::optional<std::uint64_t> millennium_amiga_table_finish_sequence_;
    std::optional<std::uint64_t> millennium_amiga_table_return_sequence_;
    std::optional<std::uint64_t> millennium_amiga_display_select_sequence_;
    std::optional<std::uint64_t> millennium_amiga_display_init_sequence_;
    std::optional<std::uint64_t> millennium_amiga_display_pointer_sequence_;
    std::optional<std::uint64_t> millennium_amiga_display_mode_sequence_;
    std::optional<std::uint64_t> millennium_amiga_display_row_sequence_;
    std::optional<std::uint64_t> millennium_amiga_display_loop_sequence_;
    std::optional<std::uint64_t> millennium_amiga_display_finish_sequence_;
    std::optional<std::uint64_t> millennium_amiga_display_return_sequence_;
    std::optional<std::uint64_t> millennium_amiga_interrupt_server_sequence_;
    std::optional<std::uint64_t> millennium_amiga_interrupt_return_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_unpack_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_packets_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_next_packets_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_word_packets_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_row_packet_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_literal_packet_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_second_row_packet_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_third_row_packets_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_fourth_row_packets_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_fifth_sixth_rows_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_long_repeat_sequence_;
    std::optional<std::uint64_t> millennium_amiga_graphics_full_unpack_sequence_;
    std::optional<std::uint64_t> millennium_amiga_palette_transition_sequence_;
    std::optional<std::uint64_t> millennium_amiga_palette_service_return_sequence_;
    std::optional<std::uint64_t> millennium_amiga_palette_final_call_sequence_;
    std::optional<std::uint64_t> millennium_amiga_palette_wait_interrupt_sequence_;
    std::unique_ptr<MillenniumAtariBootstrapSession> millennium_atari_;
    std::optional<MillenniumAtariConfigConsumerSession> millennium_atari_config_consumer_;
    std::optional<MillenniumAtariPostConfigEntrySession> millennium_atari_post_config_entry_;
    std::unique_ptr<DeuterosAmigaOpening> deuteros_amiga_;
    std::optional<DeuterosAmigaBootstrapFrameSnapshot> deuteros_amiga_bootstrap_frame_;
    std::uint64_t deuteros_amiga_bootstrap_frame_generation_ = 0;
    std::optional<std::array<std::uint16_t,16>> deuteros_amiga_main_stage_palette_;
    std::optional<DeuterosAmigaMainStageFrameSnapshot> deuteros_amiga_pending_main_stage_frame_;
    std::optional<DeuterosAmigaSchedulerViewPrefixEon> deuteros_amiga_scheduler_view_prefix_;
    std::optional<DeuterosAmigaLoadViewReceipt> deuteros_amiga_load_view_receipt_;
    std::array<std::optional<DeuterosAmigaViewportPaletteEon>,2> deuteros_amiga_viewport_palettes_;
    DeuterosAmigaMainStageFrame deuteros_amiga_main_stage_frame_;
    std::uint64_t deuteros_amiga_main_stage_frame_generation_ = 0;
    std::optional<DeuterosAmigaTitleProgramEntrySnapshot> deuteros_amiga_title_program_entry_;
    std::optional<DeuterosAmigaExecCompatibilityService>
        deuteros_amiga_exec_compatibility_;
    std::optional<DeuterosAmigaGraphicsEonCompatibilityService>
        deuteros_amiga_graphics_eon_compatibility_;
    std::optional<DeuterosAmigaPostExecGraphicsEonCompatibilityService>
        deuteros_amiga_post_exec_graphics_eon_compatibility_;
    std::optional<DeuterosAmigaTitleStartupEonCompatibilityService>
        deuteros_amiga_title_startup_eon_compatibility_;
    std::optional<NativeRuntimeMemory> deuteros_amiga_title_initializer_eon_memory_;
    std::optional<NativeRuntimeMemory> deuteros_amiga_language_prompt_prefix_memory_;
    std::optional<DeuterosAmigaLanguagePromptEonCheckpoint> deuteros_amiga_language_prompt_eon_;
    std::optional<DeuterosAmigaLanguageInputEonCheckpoint> deuteros_amiga_language_input_eon_;
    std::optional<DeuterosAmigaPostLanguageDispatchEonCheckpoint> deuteros_amiga_post_language_dispatch_eon_;
    std::optional<DeuterosAmigaTitleWorkspaceEonCheckpoint> deuteros_amiga_title_workspace_eon_;
    std::optional<DeuterosAmigaTitleWorkspaceLoadEonCheckpoint> deuteros_amiga_title_workspace_load_eon_;
    std::optional<DeuterosAmigaPostWorkspaceEonCheckpoint> deuteros_amiga_post_workspace_eon_;
    std::optional<DeuterosAmigaFirstDescriptorEonCheckpoint> deuteros_amiga_first_descriptor_eon_;
    std::optional<DeuterosAmigaFirstDescriptorDecodeEonCheckpoint> deuteros_amiga_first_descriptor_decode_eon_;
    std::optional<DeuterosAmigaFirstDescriptorEonCheckpoint> deuteros_amiga_second_descriptor_eon_;
    std::optional<DeuterosAmigaDescriptorStreamEonCheckpoint> deuteros_amiga_second_descriptor_decode_eon_;
    std::optional<DeuterosAmigaPostDescriptorsEonCheckpoint> deuteros_amiga_post_descriptors_eon_;
    std::optional<DeuterosAmigaPostInitializerCommandEonCheckpoint> deuteros_amiga_post_initializer_command_eon_;
    std::optional<DeuterosAmigaCompressedTitleTextEonCheckpoint> deuteros_amiga_compressed_title_text_eon_;
    std::optional<DeuterosAmigaPostTitleTextEonCheckpoint> deuteros_amiga_post_title_text_eon_;
    std::optional<DeuterosAmigaTitlePlanarHelperEonCheckpoint> deuteros_amiga_title_planar_helper_eon_;
    std::optional<DeuterosAmigaTitlePlanarLoopEonCheckpoint> deuteros_amiga_title_planar_loop_eon_;
    std::optional<DeuterosAmigaPostPlanarSelectorEonCheckpoint> deuteros_amiga_post_planar_selector_eon_;
    std::optional<DeuterosAmigaPostPlanarDescriptorEonCheckpoint> deuteros_amiga_post_planar_descriptor_eon_;
    std::optional<DeuterosAmigaPostDescriptorFirstCopyEonCheckpoint> deuteros_amiga_post_descriptor_first_copy_eon_;
    std::optional<DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint> deuteros_amiga_post_descriptor_copy_loop_eon_;
    std::optional<DeuterosAmigaPostCopyDescriptorEonCheckpoint> deuteros_amiga_post_copy_descriptor_eon_;
    std::optional<DeuterosAmigaPostCopyReturnEonCheckpoint> deuteros_amiga_post_copy_return_eon_;
    std::optional<DeuterosAmigaRepeatedTitlePassEonCheckpoint> deuteros_amiga_repeated_title_pass_eon_;
    std::optional<DeuterosAmigaRepeatedInitializerEonCheckpoint> deuteros_amiga_repeated_initializer_eon_;
    std::optional<DeuterosAmigaNestedInitializerPassEonCheckpoint> deuteros_amiga_nested_initializer_pass_eon_;
    std::optional<DeuterosAmigaNestedPaletteEonCheckpoint> deuteros_amiga_nested_palette_eon_;
    std::optional<DeuterosAmigaNestedTitleDescriptorEonCheckpoint> deuteros_amiga_nested_title_descriptor_eon_;
    std::optional<DeuterosAmigaNestedTitleReturnEonCheckpoint> deuteros_amiga_nested_title_return_eon_;
    std::optional<DeuterosAmigaNestedTitleRecordsEonCheckpoint> deuteros_amiga_nested_title_records_eon_;
    std::optional<DeuterosAmigaNestedTitleUpdateEonCheckpoint> deuteros_amiga_nested_title_update_eon_;
    std::optional<DeuterosAmigaNestedTitleStateEonCheckpoint> deuteros_amiga_nested_title_state_eon_;
    std::optional<DeuterosAmigaNestedTitleCallbackEonCheckpoint> deuteros_amiga_nested_title_callback_eon_;
    std::optional<DeuterosAmigaCallbackSelectorEonCheckpoint> deuteros_amiga_callback_selector_eon_;
    std::optional<DeuterosAmigaCallbackCopyPassEonCheckpoint> deuteros_amiga_callback_copy_pass_eon_;
    std::optional<DeuterosAmigaCallbackCursorEonCheckpoint> deuteros_amiga_callback_cursor_eon_;
    std::optional<DeuterosAmigaCallbackNumericEonCheckpoint> deuteros_amiga_callback_numeric_eon_;
    std::optional<DeuterosAmigaCallbackNumericRenderEonCheckpoint> deuteros_amiga_callback_numeric_render_eon_;
    std::optional<DeuterosAmigaCallbackSeparatorEonCheckpoint> deuteros_amiga_callback_separator_eon_;
    std::optional<DeuterosAmigaCallbackSecondFieldEonCheckpoint> deuteros_amiga_callback_second_field_eon_;
    std::optional<DeuterosAmigaCallbackSecondRenderEonCheckpoint> deuteros_amiga_callback_second_render_eon_;
    std::optional<DeuterosAmigaCallbackThirdFieldEonCheckpoint> deuteros_amiga_callback_third_field_eon_;
    std::optional<DeuterosAmigaCallbackOuterReturnEonCheckpoint> deuteros_amiga_callback_outer_return_eon_;
    std::optional<DeuterosAmigaCallbackOuterShiftEonCheckpoint> deuteros_amiga_callback_outer_shift_eon_;
    std::optional<DeuterosAmigaCallbackGuardEonCheckpoint> deuteros_amiga_callback_guard_eon_;
    std::optional<DeuterosAmigaCallbackGuardValueEonCheckpoint> deuteros_amiga_callback_guard_value_eon_;
    std::optional<DeuterosAmigaCallbackPalettePrefixEonCheckpoint> deuteros_amiga_callback_palette_prefix_eon_;
    std::optional<DeuterosAmigaCallbackPaletteGenerateEonCheckpoint> deuteros_amiga_callback_palette_generate_eon_;
    std::optional<DeuterosAmigaCallbackRecordInitEonCheckpoint> deuteros_amiga_callback_record_init_eon_;
    std::optional<DeuterosAmigaCallbackGroupsEonCheckpoint> deuteros_amiga_callback_groups_eon_;
    std::optional<DeuterosAmigaCallbackModeBranchEonCheckpoint> deuteros_amiga_callback_mode_branch_eon_;
    std::optional<DeuterosAmigaCallbackModeDispatchEonCheckpoint> deuteros_amiga_callback_mode_dispatch_eon_;
    std::optional<DeuterosAmigaCallbackModeTextPrefixEonCheckpoint> deuteros_amiga_callback_mode_text_prefix_eon_;
    std::optional<DeuterosAmigaCallbackModeTextRenderEonCheckpoint> deuteros_amiga_callback_mode_text_render_eon_;
    std::optional<DeuterosAmigaCallbackPostTextInputEonCheckpoint> deuteros_amiga_callback_post_text_input_eon_;
    std::optional<DeuterosAmigaCallbackPostTextDispatchEonCheckpoint> deuteros_amiga_callback_post_text_dispatch_eon_;
    std::optional<DeuterosAmigaCallbackSelectorReturnEonCheckpoint> deuteros_amiga_callback_selector_return_eon_;
    std::optional<DeuterosAmigaCallbackButtonPrefixEonCheckpoint> deuteros_amiga_callback_button_prefix_eon_;
    std::optional<DeuterosAmigaCallbackActionEntryEonCheckpoint> deuteros_amiga_callback_action_entry_eon_;
    std::optional<DeuterosAmigaCallbackActionPlanarEonCheckpoint> deuteros_amiga_callback_action_planar_eon_;
    std::optional<DeuterosAmigaActionButtonEonCheckpoint> deuteros_amiga_callback_action_wait_eon_;
    std::optional<DeuterosAmigaActionResumeEonCheckpoint> deuteros_amiga_callback_action_resume_eon_;
    std::optional<DeuterosAmigaActionReturnEonCheckpoint> deuteros_amiga_callback_action_return_eon_;
    std::optional<DeuterosAmigaActionPackedTextEonCheckpoint> deuteros_amiga_callback_action_packed_text_eon_;
    std::optional<DeuterosAmigaActionLabelEonCheckpoint> deuteros_amiga_callback_action_label_eon_;
    std::optional<DeuterosAmigaActionInputReturnEonCheckpoint> deuteros_amiga_callback_action_input_return_eon_;
    std::optional<DeuterosAmigaHoverHighlightEonCheckpoint> deuteros_amiga_callback_hover_highlight_eon_;
    std::optional<DeuterosAmigaHoverTextEonCheckpoint> deuteros_amiga_callback_hover_text_eon_;
    bool deuteros_amiga_callback_palette_waiting_for_pulse_ = false;
    std::optional<DeuterosAmigaTitleDiskIdentityEonCheckpoint> deuteros_amiga_title_disk_identity_eon_;
    std::optional<DeuterosAmigaTitleInitializerEonCheckpoint>
        deuteros_amiga_title_initializer_eon_checkpoint_;
    std::optional<DeuterosAmigaTitlePlanarCommandEonCheckpoint>
        deuteros_amiga_title_planar_candidate_;
    std::optional<DeuterosAmigaTitlePlanarRunEonCheckpoint> deuteros_amiga_title_planar_run_;
    std::optional<DeuterosAmigaEarthCityPlanarEonResult> deuteros_amiga_earth_city_planar_;
    std::optional<DeuterosShuttlePlanetTextEon> deuteros_amiga_shuttle_planet_text_;
    std::optional<DeuterosShuttleModeReturnEon> deuteros_amiga_shuttle_input_mode_;
    std::optional<DeuterosShuttleInputReturnEon> deuteros_amiga_shuttle_input_return_;
    std::optional<DeuterosShuttleResponseStepEon> deuteros_amiga_shuttle_response_;
    std::optional<DeuterosShuttlePlanetTextEon> deuteros_amiga_shuttle_name_text_;
    std::optional<DeuterosShuttleFuelEon> deuteros_amiga_shuttle_fuel_text_;
    bool deuteros_amiga_shuttle_craft_rendered_ = false;
    std::uint64_t deuteros_amiga_shuttle_planet_generation_ = 0;
    std::optional<DeuterosAmigaEarthCityPostPlanarEonResult> deuteros_amiga_earth_city_post_planar_;
    std::optional<DeuterosAmigaEarthCityAfterCopyEonResult> deuteros_amiga_earth_city_after_copy_;
    std::optional<DeuterosAmigaEarthCityAfterDescriptorEonResult> deuteros_amiga_earth_city_after_descriptor_;
    std::optional<DeuterosAmigaEarthCityAfterUpdateEonResult> deuteros_amiga_earth_city_after_update_;
    std::optional<DeuterosAmigaEarthCityCallbackSelectorEonResult> deuteros_amiga_earth_city_callback_selector_;
    std::optional<DeuterosAmigaEarthCityCallbackReturnEonResult> deuteros_amiga_earth_city_callback_return_;
    std::optional<DeuterosAmigaEarthCityInputGateEonResult> deuteros_amiga_earth_city_input_gate_;
    std::optional<DeuterosAmigaEarthCityDispatchEonResult> deuteros_amiga_earth_city_dispatch_;
    std::optional<DeuterosAmigaEarthCityHoverEonResult> deuteros_amiga_earth_city_hover_;
    std::optional<DeuterosAmigaEarthCityClickEonResult> deuteros_amiga_earth_city_click_;
    std::optional<DeuterosAmigaEarthCityReleasedSelectorEonResult> deuteros_amiga_earth_city_released_selector_;
    std::optional<DeuterosAmigaResearchClickEon> deuteros_amiga_research_click_;
    std::optional<DeuterosAmigaResearchEntryEon> deuteros_amiga_research_entry_;
    std::optional<DeuterosAmigaResearchPaletteEon> deuteros_amiga_research_palette_;
    std::optional<DeuterosAmigaResearchFirstViewEon> deuteros_amiga_research_first_view_;
    std::optional<DeuterosAmigaResearchSecondViewEon> deuteros_amiga_research_second_view_;
    std::optional<DeuterosAmigaResearchThirdViewEon> deuteros_amiga_research_third_view_;
    std::optional<DeuterosAmigaResearchFourthViewEon> deuteros_amiga_research_fourth_view_;
    std::optional<DeuterosAmigaResearchBufferBlitEon> deuteros_amiga_research_buffer_blit_;
    std::optional<DeuterosAmigaResearchStatusPrefixEon> deuteros_amiga_research_status_prefix_;
    std::optional<DeuterosAmigaResearchStatusRenderEon> deuteros_amiga_research_status_render_;
    std::optional<DeuterosAmigaResearchStatusReturnEon> deuteros_amiga_research_status_return_;
    std::optional<DeuterosAmigaResearchStatusBlitEon> deuteros_amiga_research_status_blit_;
    std::optional<DeuterosAmigaResearchStatusMarkerEon> deuteros_amiga_research_status_marker_;
    std::optional<DeuterosAmigaResearchStatusZeroReturnEon> deuteros_amiga_research_status_zero_return_;
    std::optional<DeuterosResearchStatusNoneEon> deuteros_amiga_research_status_none_;
    std::optional<DeuterosResearchNamedTeamStatusEon> deuteros_amiga_research_named_team_status_;
    std::optional<DeuterosResearchCompletedTextProjectionEon> deuteros_amiga_research_completed_text_;
    std::optional<DeuterosResearchAfterNoneEon> deuteros_amiga_research_after_none_;
    std::optional<DeuterosResearchAfterNoneMarkerEon> deuteros_amiga_research_after_none_marker_;
    std::optional<DeuterosResearchMarkerTextEon> deuteros_amiga_research_marker_first_text_, deuteros_amiga_research_marker_second_text_;
    std::optional<DeuterosResearchMarkerProgressEon> deuteros_amiga_research_marker_progress_;
    std::optional<DeuterosResearchMarkerSuffixTextEon> deuteros_amiga_research_marker_suffix_text_;
    std::optional<DeuterosAmigaResearchActionReturnEon> deuteros_amiga_research_action_return_;
    std::optional<DeuterosAmigaResearchChangedDisplayEon> deuteros_amiga_research_changed_display_;
    std::optional<DeuterosAmigaResearchInputWaitEon> deuteros_amiga_research_input_wait_;
    std::optional<DeuterosAmigaResearchSelectorEon> deuteros_amiga_research_selector_;
    std::optional<DeuterosAmigaResearchAlternateDispatchEon> deuteros_amiga_research_alternate_dispatch_;
    std::optional<DeuterosAmigaResearchHoverLoopEon> deuteros_amiga_research_hover_loop_;
    std::optional<DeuterosAmigaResearchHoverClickEon> deuteros_amiga_research_hover_click_;
    std::optional<DeuterosAmigaResearchDescriptorMotionEon> deuteros_amiga_research_descriptor_motion_;
    std::optional<DeuterosResearchDescriptorTextEon> deuteros_amiga_research_descriptor_title_;
    std::optional<DeuterosResearchDescriptorServiceEon> deuteros_amiga_research_descriptor_service_;
    std::optional<DeuterosResearchDescriptorStatusTailEon> deuteros_amiga_research_descriptor_tail_;
    std::optional<DeuterosAmigaResearchStatusPrefixEon> deuteros_amiga_research_after_none_restart_prefix_;
    std::optional<DeuterosAmigaNewsBulletinsActionEonResult> deuteros_amiga_news_bulletins_action_;
    std::optional<DeuterosAmigaNewsBulletinsDrawEonResult> deuteros_amiga_news_bulletins_draw_;
    std::optional<DeuterosAmigaNewsBulletinsPanelEonResult> deuteros_amiga_news_bulletins_panel_;
    std::optional<DeuterosAmigaNewsBulletinsPaletteEonResult> deuteros_amiga_news_bulletins_palette_;
    std::optional<DeuterosAmigaNewsBulletinsSelectorEonResult> deuteros_amiga_news_bulletins_selector_;
    std::optional<DeuterosAmigaPostPlanarDescriptorEonResult> deuteros_amiga_news_bulletins_descriptor_;
    std::optional<DeuterosAmigaPostDescriptorCopyLoopEonResult> deuteros_amiga_news_bulletins_copy_loop_;
    std::optional<DeuterosAmigaPostCopyDescriptorEonResult> deuteros_amiga_news_bulletins_post_copy_;
    std::optional<DeuterosAmigaNewsBulletinsReturnEonResult> deuteros_amiga_news_bulletins_return_;
    std::optional<DeuterosAmigaNewsBulletinsPanelUpdateEonResult> deuteros_amiga_news_bulletins_panel_update_;
    std::optional<DeuterosAmigaNewsBulletinsPanelDrawEonResult> deuteros_amiga_news_bulletins_panel_draw_;
    std::optional<DeuterosAmigaNewsBulletinsReportSourceEonResult> deuteros_amiga_news_bulletins_report_source_;
    std::optional<DeuterosAmigaNewsReportCopyEonEvidence> deuteros_amiga_news_report_copy_;
    std::optional<DeuterosAmigaNewsPostPanelEonResult> deuteros_amiga_news_post_panel_;
    std::optional<DeuterosAmigaNewsBulletinsReportRenderEonResult> deuteros_amiga_news_bulletins_report_render_;
    std::optional<DeuterosAmigaNewsPostReportEonResult> deuteros_amiga_news_post_report_;
    std::optional<DeuterosAmigaNewsPostPlanarEonResult> deuteros_amiga_news_post_planar_;
    std::optional<DeuterosAmigaNewsPostPlanarLoopEonResult> deuteros_amiga_news_post_planar_loop_;
    std::optional<DeuterosAmigaNewsPostPlanarTerminatorEonResult> deuteros_amiga_news_post_planar_terminator_;
    std::optional<DeuterosAmigaNewsPostClearSetupEonResult> deuteros_amiga_news_post_clear_setup_;
    std::optional<DeuterosAmigaNewsBltBitMapEonResult> deuteros_amiga_news_blt_bitmap_;
    std::optional<DeuterosAmigaNewsWaitBlitEonResult> deuteros_amiga_news_wait_blit_;
    std::optional<DeuterosAmigaNewsWaitReturnEonResult> deuteros_amiga_news_wait_return_;
    std::optional<DeuterosAmigaNewsWaitModeEonResult> deuteros_amiga_news_wait_mode_;
    std::optional<DeuterosAmigaActionReturnEonResult> deuteros_amiga_news_wait_stream_;
    std::optional<DeuterosAmigaNewsWaitInputEonResult> deuteros_amiga_news_wait_input_;
    std::optional<DeuterosAmigaActionPackedTextEonResult> deuteros_amiga_news_wait_packed_;
    std::optional<DeuterosAmigaActionLabelEonResult> deuteros_amiga_news_wait_label_;
    std::optional<DeuterosAmigaNewsWaitDispatchEonResult> deuteros_amiga_news_wait_dispatch_;
    std::optional<DeuterosAmigaNewsWaitSelectorEonResult> deuteros_amiga_news_wait_selector_;
    std::optional<DeuterosAmigaNewsWaitActionReturnEonResult> deuteros_amiga_news_wait_action_return_;
    std::optional<DeuterosAmigaNewsActionWaitEonResult> deuteros_amiga_news_action_wait_;
    std::optional<DeuterosAmigaTrainingEntryEonResult> deuteros_amiga_training_entry_;
    std::optional<DeuterosAmigaProductionEntryPrefixEon> deuteros_amiga_production_entry_;
    std::optional<DeuterosAmigaModeSixPanelEon> deuteros_amiga_mode_six_panel_;
    std::optional<DeuterosAmigaModeSixBayHitEon> deuteros_amiga_mode_six_bay_hit_;
    std::optional<DeuterosAmigaModeSixBayHighlightEon> deuteros_amiga_mode_six_bay_highlight_;
    std::optional<DeuterosAmigaBaySelectionEon> deuteros_amiga_mode_six_bay_selection_;
    std::optional<DeuterosAmigaProductionNativeHitEon> deuteros_amiga_production_native_hit_;
    std::optional<DeuterosAmigaProductionDeselectHighlightEon> deuteros_amiga_production_deselect_highlight_;
    std::optional<DeuterosAmigaProductionDeselectEon> deuteros_amiga_production_deselect_;
    std::optional<DeuterosAmigaProductionPaletteEonResult> deuteros_amiga_production_palette_;
    std::optional<DeuterosAmigaProductionFirstViewEon> deuteros_amiga_production_first_view_;
    std::optional<DeuterosAmigaProductionSecondViewEon> deuteros_amiga_production_second_view_;
    std::optional<DeuterosAmigaProductionThirdViewEon> deuteros_amiga_production_third_view_;
    std::optional<DeuterosAmigaProductionStatusPrefixEon> deuteros_amiga_production_status_prefix_;
    std::optional<DeuterosAmigaProductionStatusRenderEon> deuteros_amiga_production_status_render_;
    std::optional<DeuterosAmigaProductionStatusReturnEon> deuteros_amiga_production_status_return_;
    std::optional<DeuterosAmigaProductionStatusFieldEon> deuteros_amiga_production_status_field_;
    std::optional<DeuterosAmigaProductionStatusControlEon> deuteros_amiga_production_status_control_;
    std::optional<DeuterosAmigaProductionStatusGlyphEon> deuteros_amiga_production_status_glyph_;
    std::optional<DeuterosAmigaProductionStatusSpacingEon> deuteros_amiga_production_status_spacing_;
    std::optional<DeuterosAmigaProductionStatusPositionReturnEon> deuteros_amiga_production_status_position_return_;
    std::optional<DeuterosAmigaProductionStatusNextFieldEon> deuteros_amiga_production_status_next_field_;
    std::optional<DeuterosAmigaProductionStatusKnownTextEon> deuteros_amiga_production_status_known_text_;
    std::optional<DeuterosAmigaProductionStatusLayoutEon> deuteros_amiga_production_status_layout_;
    std::optional<DeuterosAmigaProductionStatusLayoutGraphicsEon> deuteros_amiga_production_status_layout_graphics_;
    std::optional<DeuterosAmigaProductionStatusLayoutReturnEon> deuteros_amiga_production_status_layout_return_;
    std::optional<DeuterosAmigaTrainingPaletteEonResult> deuteros_amiga_training_palette_;
    std::optional<DeuterosAmigaTrainingViewEonResult> deuteros_amiga_training_view_;
    std::optional<DeuterosAmigaTrainingOffscreenEonResult> deuteros_amiga_training_offscreen_;
    std::optional<DeuterosAmigaTrainingConditionalEonResult> deuteros_amiga_training_conditional_;
    std::optional<DeuterosAmigaTrainingBlitEonResult> deuteros_amiga_training_blit_;
    std::optional<DeuterosAmigaTrainingReturnEonResult> deuteros_amiga_training_return_;
    std::optional<DeuterosAmigaTrainingControlTextEonResult> deuteros_amiga_training_control_text_;
    std::optional<DeuterosAmigaTrainingNumbersEonResult> deuteros_amiga_training_numbers_;
    std::optional<DeuterosAmigaTrainingCompleteEonResult> deuteros_amiga_training_complete_;
    std::optional<DeuterosAmigaTrainingModeReturnEonResult> deuteros_amiga_training_mode_return_;
    std::optional<DeuterosAmigaChangedModeStreamEonResult> deuteros_amiga_training_changed_mode_stream_;
    std::optional<DeuterosAmigaTrainingPackedTextEonResult> deuteros_amiga_training_packed_text_;
    std::optional<DeuterosAmigaPackedLabelEonResult> deuteros_amiga_training_packed_label_;
    std::optional<DeuterosAmigaActionInputReturnEonCheckpoint> deuteros_amiga_training_input_wait_;
    std::optional<DeuterosAmigaTrainingNoChangeReturn> deuteros_amiga_training_no_change_return_;
    std::optional<DeuterosAmigaTrainingNoChangeMode> deuteros_amiga_training_no_change_mode_;
    std::optional<DeuterosAmigaTrainingAdjustmentResumeEonResult> deuteros_amiga_training_adjustment_resume_;
    std::optional<DeuterosAmigaTrainingAdjustmentReleaseEonResult> deuteros_amiga_training_adjustment_release_;
    std::optional<DeuterosAmigaTrainingAdjustmentChangedModeEonResult> deuteros_amiga_training_adjustment_changed_mode_;
    std::optional<DeuterosAmigaTrainingGraphicsReturnEonResult> deuteros_amiga_training_graphics_return_;
    std::optional<DeuterosAmigaTrainingControlSelectionEonResult> deuteros_amiga_training_control_selection_;
    std::optional<DeuterosAmigaTrainingControlHighlightEonResult> deuteros_amiga_training_control_highlight_;
    std::optional<DeuterosAmigaTrainingControlDispatchEonResult> deuteros_amiga_training_control_dispatch_;
    std::optional<DeuterosAmigaTrainingSlotSixEonResult> deuteros_amiga_training_slot_six_;
    std::optional<DeuterosAmigaTrainingSlotSixPaletteEonResult> deuteros_amiga_training_slot_six_palette_;
    std::optional<DeuterosAmigaTrainingSlotSixReturnEonResult> deuteros_amiga_training_slot_six_return_;
    std::optional<DeuterosAmigaTrainingAdjustmentEonResult> deuteros_amiga_training_adjustment_;
    std::optional<DeuterosAmigaTrainingAdjustmentRedrawEonResult> deuteros_amiga_training_adjustment_redraw_;
    std::optional<DeuterosAmigaTrainingHeldRepeatSession> deuteros_amiga_training_held_session_;
    std::optional<DeuterosAmigaTrainingHeldRepeatEonResult> deuteros_amiga_training_held_repeat_;
    std::optional<DeuterosAmigaInputDeviceEonCompatibilityService>
        deuteros_amiga_input_device_eon_compatibility_;
    std::optional<DeuterosAmigaInputSelectionEonCompatibilityService>
        deuteros_amiga_input_selection_eon_compatibility_;
    std::optional<DeuterosAmigaTitleActionDispatchProfile>
        deuteros_amiga_title_action_dispatch_profile_;
    std::optional<DeuterosAmigaTitleHitSelectionEonCompatibilityService>
        deuteros_amiga_title_hit_selection_eon_compatibility_;
    std::optional<DeuterosAmigaResponseQueueEonCompatibilityService>
        deuteros_amiga_response_queue_eon_compatibility_;
    std::optional<DeuterosAmigaFindTaskEonCompatibilityService>
        deuteros_amiga_find_task_eon_compatibility_;
    std::optional<DeuterosAmigaAddPortEonCompatibilityService>
        deuteros_amiga_add_port_eon_compatibility_;
    std::optional<DeuterosAmigaTrackdiskEonCompatibilityService>
        deuteros_amiga_trackdisk_eon_compatibility_;
    std::optional<DeuterosAmigaTrackdiskEonCheckpoint>
        deuteros_amiga_trackdisk_eon_checkpoint_;
    std::optional<std::vector<std::uint8_t>> deuteros_amiga_title_load_prefetch_;
    std::uint32_t deuteros_amiga_main_trackdisk_request_ = 0;
    std::optional<DeuterosAmigaOwnedDiskTransitionPlan> deuteros_amiga_disk_transition_;
    std::optional<AmigaDiskKind> deuteros_amiga_inserted_disk_;
    std::optional<AmigaDiskKind> deuteros_amiga_research_inserted_disk_;
    std::optional<DeuterosResearchDiskPromptSessionEon> deuteros_amiga_research_disk_prompt_;
    std::optional<DeuterosResearchDiskLoadEon> deuteros_amiga_research_disk_match_;
    std::optional<DeuterosAmigaTitleServiceSetupLocalPlan> deuteros_amiga_title_service_setup_plan_;
    std::optional<DeuterosAmigaTitleSecondServiceLocalPlan> deuteros_amiga_title_second_service_plan_;
    std::optional<DeuterosAmigaTitleThirdServiceLocalPlan> deuteros_amiga_title_third_service_plan_;
    std::optional<DeuterosAmigaTitleFourthServiceLocalPlan> deuteros_amiga_title_fourth_service_plan_;
    std::optional<DeuterosAmigaTitleFifthServiceLocalPlan> deuteros_amiga_title_fifth_service_plan_;
    bool deuteros_amiga_title_eon_service_word_read_ = false;
    std::optional<DeuterosAmigaMainStageAudioSetupPlan>
        deuteros_amiga_main_stage_audio_setup_plan_;
    std::optional<BoundedMemoryTransferSession> deuteros_amiga_title_load_copy_;
    std::uint64_t deuteros_amiga_title_load_copy_generation_ = 0;
    std::uint64_t deuteros_amiga_title_command_generation_ = 0;
    std::optional<std::uint32_t> deuteros_amiga_title_planar_base_;
    std::uint64_t deuteros_amiga_title_planar_generation_ = 0;
    std::optional<DeuterosAmigaTitlePlanarSurface> deuteros_amiga_title_planar_surface_;
    struct DeuterosTitleSurfaceCache {
        std::uint64_t generation = 0;
        std::uint32_t display_base = 0;
        std::size_t memory_revision = 0;
        std::uint64_t memory_checksum = 0;
        std::array<RgbColor, 16> palette{};
        DeuterosAmigaTitlePlanarSurfaceSnapshot surface;
    };
    mutable std::optional<DeuterosTitleSurfaceCache> deuteros_title_surface_cache_;
    mutable std::optional<DeuterosAmigaTitlePlanarSurfaceSnapshot> deuteros_localized_live_title_surface_;
    mutable std::string deuteros_localized_live_title_language_;
    mutable std::uint32_t deuteros_localized_live_title_position_ = 0;
    mutable std::uint64_t deuteros_localized_live_title_checksum_ = 0;
    mutable std::string deuteros_localized_live_title_palette_;
    mutable std::optional<DeuterosAmigaTitlePlanarSurfaceSnapshot> deuteros_localized_title_surface_;
    mutable std::string deuteros_localized_title_language_;
    mutable std::optional<DeuterosAmigaTitlePlanarSurfaceSnapshot> deuteros_localized_prompt_surface_;
    mutable std::string deuteros_localized_prompt_language_;
    std::unique_ptr<DeuterosAmigaPaulaMixer> deuteros_amiga_paula_;
    std::optional<DeuterosAmigaNativeAudioCheckpoint> deuteros_amiga_native_audio_checkpoint_;
    std::unique_ptr<DeuterosAmigaNativeAudioMixer> deuteros_amiga_native_audio_mixer_;
    std::uint64_t deuteros_amiga_native_audio_generation_=0;
    DeuterosClockPaulaRegisters deuteros_clock_paula_registers_;
    std::uint64_t deuteros_amiga_interrupt_worker_last_sequence_ = 0;
    std::uint64_t deuteros_amiga_vblank_registration_generation_ = 0;
    // Distinct from the main-stage server at $2086a. Its handler remains
    // pending until the title interrupt callback is modeled.
    std::uint64_t deuteros_amiga_title_interrupt_generation_ = 0;
    // $204aa is independently registered by the empty-bitmap recovery path.
    std::uint64_t deuteros_amiga_recovery_interrupt_generation_ = 0;
    std::uint64_t deuteros_amiga_input_removed_generation_ = 0;
    std::uint64_t deuteros_amiga_vblank_tick_count_ = 0;
    std::optional<std::uint16_t> deuteros_amiga_vblank_color14_;
    std::uint64_t deuteros_amiga_display_pulse_tick_ = 0;
    std::uint64_t deuteros_amiga_vblank_pending_service_generation_ = 0;
    std::optional<DeuterosAmigaTitleDisplayTraceSession>
        deuteros_amiga_title_display_trace_;
    bool deuteros_amiga_opening_input_held_ = false;
    std::unique_ptr<DeuterosAtariBootstrapSession> deuteros_atari_;
    DeuterosAtariNativeRuntime deuteros_atari_native_;
    std::optional<RuntimeSessionSnapshot> session_snapshot_;
    ReleaseRuntimeAdmission admission_ = ReleaseRuntimeAdmission::unselected;
    ReleaseRuntimeRejection rejection_ = ReleaseRuntimeRejection::none;
    std::string rejection_detail_;
};

// The one common final launch gate for CLI and card-menu candidates. It
// resolves a menu/CLI DTO through scanner-produced identities and only then
// acquires the platform adapter. An absent or stale candidate clears any
// prior runtime just like a rejected archive/parser boundary.
struct RuntimeLaunchAdmission {
    ReleaseRuntimeAdmission admission = ReleaseRuntimeAdmission::unselected;
    // This result describes the attempted candidate even when the coordinator
    // was reset before acquisition. It lets CLI and card UI report the same
    // safe cause without retaining a stale runtime or any media detail.
    ReleaseRuntimeRejection rejection = ReleaseRuntimeRejection::none;
    [[nodiscard]] bool accepted() const {
        return admission == ReleaseRuntimeAdmission::active
            && rejection == ReleaseRuntimeRejection::none;
    }
};

[[nodiscard]] RuntimeLaunchAdmission admit_runtime_launch(
    ReleaseRuntimeCoordinator& coordinator, const std::optional<LaunchRequest>& candidate,
    const std::vector<ReleaseArchive>& releases);

[[nodiscard]] std::unique_ptr<DeuterosAmigaOpening> load_deuteros_amiga_runtime(
    const ReleaseArchive& release);
[[nodiscard]] std::unique_ptr<DeuterosAmigaOpening> load_deuteros_amiga_runtime(
    const VerifiedReleaseMedia& media);
[[nodiscard]] std::unique_ptr<DeuterosAtariBootstrapSession> load_deuteros_atari_runtime(
    const ReleaseArchive& release);
[[nodiscard]] std::unique_ptr<DeuterosAtariBootstrapSession> load_deuteros_atari_runtime(
    const VerifiedReleaseMedia& media);
[[nodiscard]] std::unique_ptr<MillenniumAmigaBootstrapSession> load_millennium_amiga_runtime(
    const ReleaseArchive& release);
[[nodiscard]] std::unique_ptr<MillenniumAmigaBootstrapSession> load_millennium_amiga_runtime(
    const VerifiedReleaseMedia& media);
[[nodiscard]] std::unique_ptr<MillenniumAtariBootstrapSession> load_millennium_atari_runtime(
    const ReleaseArchive& release);
[[nodiscard]] std::unique_ptr<MillenniumAtariBootstrapSession> load_millennium_atari_runtime(
    const VerifiedReleaseMedia& media);
[[nodiscard]] std::optional<MillenniumDosRuntimeAssets> load_millennium_dos_runtime(
    const ReleaseArchive& release);
[[nodiscard]] std::optional<MillenniumDosRuntimeAssets> load_millennium_dos_runtime(
    const VerifiedReleaseMedia& media);

} // namespace eon

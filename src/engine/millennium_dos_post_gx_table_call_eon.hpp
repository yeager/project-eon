#pragma once

#include "engine/millennium_dos_f4_list_navigation.hpp"

#include "engine/millennium_dos_post_gx_local_return_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_caller_return_eon.hpp"
#include "engine/millennium_dos_f4_list_drawing.hpp"
#include <array>
#include <limits>
#include <optional>

namespace eon {

struct MillenniumDosPostGxTableCallCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, ax = 0, ds = 0, si = 0, bx = 0, cx = 0, saved_ds = 0;
    std::uint16_t next_call = 0x6184, next_target = 0x613c;
    std::uint8_t status_animation_phase = 0;
    bool status_update_dispatch = false;
    bool status_update_selector_one = false;
    bool eon_owned = true, original_execution_observed = false;
    // The incoming AX is overwritten by LODSW before the table helper uses it.
    bool ax_known = true;
};

struct MillenniumDosStatusAnimationCallResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxTableCallCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosPostGxSequenceCheckpoint;
[[nodiscard]] MillenniumDosStatusAnimationCallResult prepare_millennium_dos_status_animation(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);

struct MillenniumDosPostGxTableCallResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxTableCallCheckpoint checkpoint;
};

// Resolves only the local call setup. The helper is not executed and no
// historical stack address is inferred from the saved DS value.
class MillenniumDosPostGxTableCallEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxTableCallResult execute_mcga(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxMcgaStartupCallerFrame& frame,
        const MillenniumDosPostGxEgaReturnCheckpoint& comparison,
        const MillenniumDosPostGxMcgaInterruptReturn& returned,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxTableCallResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxLocalReturnCheckpoint& previous,
        const NativeRuntimeMemory& memory);
};

struct MillenniumDosPostGxTablePrefixCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, si = 0, bx = 0, cx = 0, ax = 0, remaining = 0;
    std::optional<std::uint16_t> dx;
    std::uint8_t status_animation_phase = 0;
    std::uint16_t next_call = 0x6167, next_target = 0x3f6a;
    bool eon_owned = true, original_execution_observed = false;
};

struct MillenniumDosPostGxTablePrefixResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxTablePrefixCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Executes the first table entry up to the drawing call.
[[nodiscard]] MillenniumDosPostGxTablePrefixResult execute_millennium_dos_post_gx_table_prefix(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTableCallCheckpoint& previous,
    const NativeRuntimeMemory& memory);

struct MillenniumDosPostGxDrawingPrefixCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, ax = 0, bx = 0, cx = 0;
    std::uint8_t direction = 0;
    std::uint16_t next_instruction = 0x3fc0;
    bool eon_owned = true, original_execution_observed = false;
};

struct MillenniumDosPostGxDrawingPrefixResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxDrawingPrefixCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

[[nodiscard]] MillenniumDosPostGxDrawingPrefixResult execute_millennium_dos_post_gx_drawing_prefix(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTablePrefixCheckpoint& previous,
    const NativeRuntimeMemory& memory);

struct MillenniumDosPostGxDrawingReturnResult {
    bool accepted = false;
    std::string error;
    std::uint16_t ax = 0;
    NativeRuntimeEffectBatch effects;
};

[[nodiscard]] MillenniumDosPostGxDrawingReturnResult execute_millennium_dos_post_gx_drawing_return(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTablePrefixCheckpoint& table,
    const MillenniumDosPostGxDrawingPrefixCheckpoint& drawing, const NativeRuntimeMemory& memory);

struct MillenniumDosPostGxTableLoopCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, si = 0, bx = 0, iterations = 0, ax = 0;
    std::uint16_t next_instruction = 0xd3ab, next_target = 0x799c;
    bool eon_owned = true, original_execution_observed = false;
};

[[nodiscard]] bool validate_millennium_dos_post_gx_table_return(
    std::span<const std::uint8_t> game, std::uint16_t segment, const NativeRuntimeMemory& memory);

enum class MillenniumDosStatusCallsite : std::uint8_t { none, main_loop, map_loop };
enum class MillenniumDosStatusAnimationStage : std::uint8_t {
    none, sound_pending, sound_returned, rectangle_pending, rectangle_returned,
    controls_pending, controls_returned, number_pending, number_returned,
    stream_pending, stream_returned, marker_pending, marker_returned,
    background_pending, background_returned, foreground_pending, foreground_returned,
    position_pending, position_returned, progress_pending, progress_returned, table_pending, table_returned,
    table_timer_returned
};

struct MillenniumDosPostGxSequenceCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, si = 0, ax = 0;
    std::uint16_t next_instruction = 0, next_target = 0;
    std::uint8_t remaining = 0;
    bool eon_owned = true, original_execution_observed = false;
    std::uint16_t helper_segment = 0, helper_offset = 0;
    std::uint16_t industry_panel_saved_bx = 0, industry_panel_saved_word = 0;
    std::uint16_t cx = 0, dx = 0;
    std::optional<std::uint16_t> target_order_cursor_destination;
    std::optional<std::uint16_t> target_order_cursor_saved_si;
    bool target_order_map_resume = false;
    bool target_order_map_alias = false;
    std::uint16_t special_cursor = 0;
    std::uint16_t special_text_index = 0, special_text_remaining = 0;
    std::uint16_t special_text_segment = 0, special_text_offset = 0;
    std::uint8_t special_text_phase = 0;
    std::uint16_t status_destination = 0, status_video_segment = 0;
    std::uint8_t status_pixel_shift = 0;
    bool status_input_stream = false;
    bool console_toggle_stream = false;
    bool status_action_video = false;
    bool status_action_return = false;
    bool status_update_dispatch = false;
    MillenniumDosStatusCallsite status_callsite = MillenniumDosStatusCallsite::none;
    // The word pushed at $a3d7 belongs to this invocation until $a3f2.
    // A pending service is distinct from its acknowledged return.
    MillenniumDosStatusAnimationStage status_animation_stage = MillenniumDosStatusAnimationStage::none;
    std::uint16_t status_animation_saved_increment = 0;
    bool calendar_display_active = false;
    bool status_update_selector_one = false;
    std::uint8_t research_timer_phase = 0;
    std::uint16_t research_timer_saved_da20 = 0, research_timer_project = 0, research_timer_slot = 0;
    std::uint8_t map_hover_phase = 0;
    std::uint8_t command_icon_phase = 0;
    std::uint8_t base_occupied_phase = 0;
    std::uint16_t command_icon_object = 0, command_icon_selector = 0;
    std::uint8_t status_panel_init_phase = 0;
    std::uint8_t status_panel_init_level = 0;
    std::uint16_t status_panel_init_bx = 0;
    std::uint8_t status_sprite_restore_phase = 0;
    std::uint8_t file_slot_redraw_phase = 0;
    bool file_slot_redraw_load = false;
    std::uint16_t status_sprite_restore_si = 0;
    std::uint8_t stream_call_depth = 0;
    std::array<std::uint32_t, 8> stream_return_frames{};
    bool map_navigation = false;
    bool map_high_navigation = false;
    bool map_function_eight = false;
    bool map_function_nine = false;
    bool map_function_ten = false;
    bool map_function_four = false;
    bool map_research_list = false;
    bool map_research_panel = false;
    bool secondary_list_active = false;
    bool secondary_special_active = false;
    bool secondary_special_wait_released = false;
    bool secondary_assignment_warning_active = false;
    bool secondary_assignment_return_active = false;
    std::uint16_t secondary_assignment_saved_dx = 0;
    std::uint16_t secondary_assignment_message = 0;
    std::uint8_t research_list_selection_phase = 0;
    bool map_function_five = false;
    bool map_analysis_panel = false;
    bool map_energy_panel = false;
    bool map_planet_panel = false;
    bool map_resource_panel = false;
    std::uint8_t resource_phase = 0, resource_row = 0, resource_stage = 0, resource_format = 0;
    std::uint8_t resource_foreground = 0;
    std::uint8_t resource_status_index = 0, resource_status_drawn = 0, resource_status_foreground = 0;
    std::vector<std::uint8_t> resource_status_background;
    std::uint16_t resource_glyph = 0;
    std::array<std::uint16_t, 15> resource_drawn{};
    std::array<std::vector<std::uint8_t>, 15> resource_background{};
    std::uint8_t energy_status_selector_phase = 0;
    std::uint8_t planet_text_phase = 0, planet_label = 0, planet_glyph = 0;
    std::array<std::uint8_t, 5> planet_drawn{};
    std::array<std::vector<std::uint8_t>, 5> planet_background;
    std::array<std::uint8_t, 2> planet_indexed_drawn{};
    std::uint8_t planet_life_index = 0;
    std::array<std::vector<std::uint8_t>, 2> planet_indexed_background;
    std::vector<std::uint8_t> planet_indexed_second_background;
    std::uint8_t planet_decimal_field = 0;
    std::uint8_t energy_phase = 0, energy_repeat = 0;
    std::array<std::uint8_t, 14> energy_drawn{};
    std::array<std::vector<std::uint8_t>, 14> energy_background;
    std::uint8_t energy_number_stage = 0, energy_number_row = 0, energy_number_glyph = 0;
    std::uint8_t energy_number_format = 0, energy_number_detail = 0;
    std::array<std::uint16_t, 2> energy_number_values{};
    std::array<std::uint8_t, 3> energy_number_text_drawn{};
    std::array<std::vector<std::uint8_t>, 3> energy_number_background;
    std::uint8_t analysis_phase = 0, analysis_value = 0;
    bool analysis_short = false, analysis_research = false;
    std::array<std::uint16_t, 2> analysis_indices{}, analysis_offsets{}, analysis_drawn{};
    std::array<std::uint8_t, 2> analysis_color{
        std::numeric_limits<std::uint8_t>::max(), std::numeric_limits<std::uint8_t>::max()};
    std::array<std::vector<std::uint8_t>, 2> analysis_background;
    bool f5_bulletin_heading = false;
    bool f5_bulletin_prompt = false;
    std::uint8_t f5_bulletin_wait_phase = 0;
    std::uint8_t busy_bulletin_wait_phase = 0;
    std::uint8_t bulletin_record_row = 0, bulletin_record_phase = 0;
    bool f5_inner_active = false;
    std::uint8_t f5_inner_selector = 0;
    std::uint16_t f5_inner_saved_segment = 0, f5_inner_saved_offset = 0;
    bool busy_bulletin_active = false;
    std::uint16_t f5_saved_segment = 0, f5_saved_offset = 0;
    MillenniumDosF4DrawCursor f4_draw;
    bool f4_navigation_active = false;
    MillenniumDosF4NavigationDraw f4_navigation_draw;
    std::uint16_t f4_saved_segment = 0, f4_saved_offset = 0;
    std::uint64_t research_secondary_saved_generation = 0;
    std::uint16_t research_secondary_saved_segment = 0, research_secondary_saved_offset = 0;
    std::string research_secondary_saved_sha256;
    std::uint8_t completed_draw_phase = 0;
    std::uint16_t completed_draw_index = 0, completed_draw_target = 0;
    std::uint16_t completed_draw_argument = 0, completed_draw_return = 0;
    std::uint8_t f4_cancel_phase = 0;
    std::uint8_t f4_text_call = 0, f4_text_line = 0;
    std::uint16_t f4_text_bank = 0, f4_text_offset = 0;
    std::array<std::uint16_t, 4> f4_text_offsets{}, f4_text_indices{}, f4_text_drawn{};
    std::uint16_t map_pixel_count = 0;
    std::uint16_t map_object_stream_si = 0;
    bool target_list_active = false;
};

struct MillenniumDosPostGxSequenceResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};
[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_f4_drawing(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult finish_millennium_dos_status_sprite_restore(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
struct MillenniumDosPostGxMcgaCopy;
[[nodiscard]] MillenniumDosPostGxSequenceResult resume_millennium_dos_post_gx_mcga_sprite(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxMcgaCopy& copy, const NativeRuntimeMemory& memory);

struct MillenniumDosMcgaStatusGeometry {
    std::uint16_t destination = 0, video_segment = 0;
};

// The mode-1 branch of $540f uses a linear 320-byte row stride.
[[nodiscard]] std::optional<MillenniumDosMcgaStatusGeometry> millennium_dos_mcga_status_geometry(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);

// Logical DOS mouse function 3 state supplied by the host.
struct MillenniumDosMouseState {
    std::uint16_t x = 0, y = 0, buttons = 0;
};
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_research_list_poll(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse,
    std::optional<bool> keyboard_left = std::nullopt);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_f4_list_poll(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse,
    std::optional<bool> keyboard_left = std::nullopt);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_map_local_navigation(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt);
struct MillenniumDosVirtualVgaEonCheckpoint;
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_map_low_command(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver,
    std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga);
[[nodiscard]] MillenniumDosPostGxSequenceResult draw_millennium_dos_map_object(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver,
    std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga);

struct MillenniumDosPostGxFinalVideoReturnCheckpoint;
[[nodiscard]] MillenniumDosPostGxSequenceResult resume_millennium_dos_mcga_analysis(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint& returned, const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult begin_millennium_dos_status_panel_initialization(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_status_panel_geometry(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult finish_millennium_dos_status_panel_caller(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_status_panel_poll(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt);
[[nodiscard]] MillenniumDosPostGxSequenceResult return_millennium_dos_status_panel(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult finish_millennium_dos_status_action(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt);
[[nodiscard]] MillenniumDosPostGxSequenceResult return_millennium_dos_status_action(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_panel_decoration(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver,
    std::uint16_t driver_segment);
struct MillenniumDosVirtualVgaEonCheckpoint;
[[nodiscard]] MillenniumDosPostGxSequenceResult render_millennium_dos_panel_rectangle(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> video_driver,
    std::uint16_t video_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_panel_decoration_stream(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult finish_millennium_dos_first_status_panel(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint& video,
    const NativeRuntimeMemory& memory);

struct MillenniumDosVirtualVgaEonCheckpoint;
[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_status_setup(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> sound_driver,
    std::uint16_t sound_segment, std::span<const std::uint8_t> video_driver,
    std::uint16_t video_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga);
[[nodiscard]] MillenniumDosPostGxSequenceResult render_millennium_dos_status(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_status_input(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, bool eon_mouse_present);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_mouse_bounds(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);

struct MillenniumDosCursorResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};
[[nodiscard]] MillenniumDosCursorResult draw_millennium_dos_status_cursor(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::optional<MillenniumDosMouseState> mouse = std::nullopt);
[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_status_video_request(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult begin_millennium_dos_map_right_action(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_map_right_sound(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_map_right_reset(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_status_video_retrace(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> ega_driver,
    std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga);
class MillenniumDosSibmSamplePlayback;
[[nodiscard]] MillenniumDosPostGxSequenceResult return_millennium_dos_status_sound_request(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> sibm_driver,
    std::uint16_t driver_segment, const MillenniumDosSibmSamplePlayback* completed_playback = nullptr);
[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_status_action_video(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_first_status_panel(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_mouse_poll(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt);
[[nodiscard]] MillenniumDosPostGxSequenceResult dispatch_millennium_dos_game_state(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_map_input_idle(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt);
[[nodiscard]] MillenniumDosPostGxSequenceResult finish_millennium_dos_map_f10_sound(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver, std::uint16_t driver_segment);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_status_update_idle(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult finish_millennium_dos_status_selector_one(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
// Resume $86e2 after both $87d4/$8846 events have been serviced. The
// caller supplies the word saved by $86db before entering $87d4.
[[nodiscard]] MillenniumDosPostGxSequenceResult finish_millennium_dos_status_selector_one_after_events(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::uint16_t saved_da20);
// $b290 enters the object scan when the allocation count is nonzero.
[[nodiscard]] MillenniumDosPostGxSequenceResult finish_millennium_dos_status_before_object_scan(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::uint16_t saved_da20);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_console_poll(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::optional<std::uint8_t> console_byte);

struct MillenniumDosPostGxEgaCopyCheckpoint;
[[nodiscard]] MillenniumDosPostGxSequenceResult resume_millennium_dos_post_gx_sprite(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxEgaCopyCheckpoint& copy, const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_local_layout(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_post_gx_layout_special(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_special_sprite(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult transform_millennium_dos_post_gx_special_sprite(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_special_text(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult enter_millennium_dos_post_gx_special_text(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult finish_millennium_dos_post_gx_special_layout(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);
[[nodiscard]] MillenniumDosPostGxSequenceResult resume_millennium_dos_post_gx_caller(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);

[[nodiscard]] MillenniumDosPostGxSequenceResult execute_millennium_dos_post_gx_sequence(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxTableLoopCheckpoint& previous,
    const NativeRuntimeMemory& memory);

struct MillenniumDosPostGxEgaReturnCheckpoint;
struct MillenniumDosPostGxFinalVideoReturnCheckpoint;
[[nodiscard]] MillenniumDosPostGxSequenceResult resume_millennium_dos_post_gx_sequence(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* changed_video = nullptr);

[[nodiscard]] MillenniumDosPostGxSequenceResult next_millennium_dos_post_gx_stream(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);

[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_stream_helper(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);

struct MillenniumDosVirtualVgaEonCheckpoint;
// Continue a verified command through the stream helper.
[[nodiscard]] MillenniumDosPostGxSequenceResult advance_millennium_dos_post_gx_stream(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver,
    std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint* vga);

[[nodiscard]] MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_sprite_postlude(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory);

} // namespace eon

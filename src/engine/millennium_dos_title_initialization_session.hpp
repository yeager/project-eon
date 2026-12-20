#pragma once

#include "data/millennium_dos_video_driver.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_four_eon_compatibility.hpp"
#include "engine/millennium_dos_ega_unaligned_copy_session.hpp"
#include "engine/millennium_dos_ega_unaligned_entry_session.hpp"
#include "engine/millennium_dos_video_function_nineteen_eon_compatibility.hpp"
#include "engine/millennium_dos_title_mcga_function_nineteen_eon.hpp"
#include "engine/millennium_dos_video_function_six_mcga_register_setup_session.hpp"
#include "engine/millennium_dos_video_function_six_mcga_helper_session.hpp"
#include "engine/millennium_dos_video_function_six_mcga_caller_session.hpp"
#include "engine/millennium_dos_video_function_13_interrupt_session.hpp"
#include "engine/millennium_dos_title_int15_eon_no_cassette_service.hpp"
#include "engine/millennium_dos_title_virtual_dos_vector_policy_eon.hpp"
#include "engine/millennium_dos_title_memory_eon_compatibility.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <cstddef>
#include <span>
#include <optional>
#include <utility>
#include <string>
#include <string_view>
#include <vector>

namespace eon {

class NativeRuntimeMemory;
struct MillenniumDosTitleLibraryReadEonCheckpoint;

enum class MillenniumDosTitleInitializationState {
    awaiting_entry,
    private_interrupt_result_boundary,
    selected_local_call_boundary,
    selected_callee_private_interrupt_result_boundary,
    selected_followup_call_boundary,
    bios_palette_interrupt_boundary,
    title_main_allocation_call_boundary,
    dos_resize_result_boundary,
    dos_large_allocation_result_boundary,
    dos_free_result_boundary,
    dos_first_buffer_allocation_result_boundary,
    dos_second_buffer_allocation_result_boundary,
    dos_file_open_result_boundary,
    dos_file_seek_result_boundary,
    dos_file_close_result_boundary,
    dos_file_sized_allocation_result_boundary,
    dos_single_paragraph_allocation_result_boundary,
    dos_scratch_allocation_result_boundary,
    dos_scratch_free_result_boundary,
    dos_library_open_result_boundary,
    dos_library_read_result_boundary,
    dos_library_close_result_boundary,
    library_relocation_complete,
    library_palette_copy_boundary,
    library_palette_bios_interrupt_boundary,
    post_library_setup_call_boundary,
    dos_get_vector_zero_result_boundary,
    dos_set_vector_zero_result_boundary,
    dos_get_vector_four_result_boundary,
    dos_set_vector_four_result_boundary,
    bios_int15_first_result_boundary,
    bios_int15_second_result_boundary,
    post_library_next_setup_call_boundary,
    post_library_followup_call_boundary,
    timer_vector_far_read_boundary,
    post_vector_hook_call_boundary,
    video_vector_far_read_boundary,
    post_video_hook_mode_call_boundary,
    post_video_setup_call_boundary,
    post_video_graphics_call_boundary,
    post_video_private_interrupt_result_boundary,
    post_video_followup_call_boundary,
    graphics_descriptor_far_read_boundary,
    graphics_record_word_read_boundary,
    graphics_record_second_word_read_boundary,
    graphics_record_third_word_read_boundary,
    graphics_record_byte_read_boundary,
    graphics_record_second_byte_read_boundary,
    graphics_record_payload_codec_boundary,
    graphics_record_payload_decoded_boundary,
    graphics_record_private_interrupt_result_boundary,
    post_descriptor_private_interrupt_result_boundary,
    post_descriptor_first_loop_far_read_boundary,
    post_descriptor_first_loop_record_word_read_boundary,
    post_descriptor_first_loop_second_word_read_boundary,
    post_descriptor_first_loop_third_word_read_boundary,
    post_descriptor_first_loop_byte_read_boundary,
    post_descriptor_first_loop_second_byte_read_boundary,
    post_descriptor_first_loop_encoded_payload_byte_boundary,
    post_descriptor_first_loop_encoded_stream_byte_boundary,
    post_descriptor_first_loop_encoded_escape_word_boundary,
    post_descriptor_first_loop_encoded_mode_two_word_boundary,
    post_descriptor_first_loop_encoded_mode_two_escape_word_boundary,
    post_descriptor_first_loop_encoded_mode_two_second_escape_word_boundary,
    post_descriptor_first_loop_encoded_xlat_byte_boundary,
    post_descriptor_first_loop_encoded_high_nibble_byte_boundary,
    post_descriptor_first_loop_encoded_high_escape_word_boundary,
    post_descriptor_first_loop_encoded_high_mode_two_word_boundary,
    post_descriptor_first_loop_encoded_high_mode_two_escape_word_boundary,
    post_descriptor_first_loop_encoded_high_mode_two_second_escape_word_boundary,
    post_descriptor_first_loop_encoded_high_xlat_byte_boundary,
    post_descriptor_first_loop_encoded_record_complete,
    post_descriptor_first_loop_mode_one_header_byte_boundary,
    descriptor_mode_one_translation_boundary,
    descriptor_mode_one_return_boundary,
    post_descriptor_first_loop_other_header_byte_boundary,
    post_descriptor_first_loop_mode_two_header_byte_boundary,
    post_descriptor_first_loop_mode_two_header_second_byte_boundary,
    post_descriptor_first_loop_mode_two_header_word_boundary,
    post_descriptor_first_loop_mode_two_source_byte_boundary,
    post_descriptor_first_loop_mode_two_first_lookup_byte_boundary,
    post_descriptor_first_loop_mode_two_second_source_byte_boundary,
    post_descriptor_first_loop_mode_two_second_lookup_byte_boundary,
    post_descriptor_first_loop_mode_four_header_byte_boundary,
    post_descriptor_first_loop_mode_four_header_second_byte_boundary,
    post_descriptor_first_loop_mode_four_header_word_boundary,
    post_descriptor_first_loop_mode_four_body_boundary,
    post_descriptor_first_loop_mode_four_returned,
    post_descriptor_first_loop_mode_two_returned,
    post_descriptor_loop_return_boundary,
    descriptor_loop_complete_boundary,
    descriptor_loop_wait_private_interrupt_boundary,
    descriptor_loop_outer_wait_complete_boundary,
    descriptor_loop_loading_string_boundary,
    descriptor_loop_loading_string_terminator_boundary,
    descriptor_loop_loading_string_complete_boundary,
    descriptor_loop_keyboard_vector_restored_boundary,
    descriptor_loop_mouse_reset_boundary,
    descriptor_loop_mouse_reset_complete_boundary,
    descriptor_loop_exit_stub_boundary,
    descriptor_loop_exit_vector_restore_boundary,
    descriptor_loop_exit_dos_interrupt_boundary,
    descriptor_loop_draw_helper_boundary,
    descriptor_loop_draw_source_boundary,
    descriptor_loop_function_six_call_boundary,
    post_descriptor_next_loop_far_read_boundary,
    post_descriptor_next_loop_record_word_read_boundary,
    post_descriptor_next_loop_payload_byte_boundary,
    post_descriptor_next_loop_stream_byte_boundary,
    post_descriptor_second_loop_far_read_boundary,
    post_descriptor_second_loop_record_word_read_boundary,
    post_descriptor_second_loop_second_word_read_boundary,
    post_descriptor_second_loop_third_word_read_boundary,
    post_descriptor_second_loop_byte_read_boundary,
    post_descriptor_second_loop_second_byte_read_boundary,
    post_descriptor_second_loop_local_return_boundary,
    post_descriptor_second_loop_decoded_record_boundary,
    dos_file_failure_boundary,
    allocation_failure_boundary,
};

enum class MillenniumDosTitleInitializationEffectWidth { byte, word };

struct MillenniumDosTitlePrivateInterruptResultObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    std::uint16_t ax = 0;
    std::uint16_t flags = 0;
    // Function $001a is admitted with the raw ten-byte request record that
    // occupies CS:$0fdf..$0fe8. Other private-ABI observations leave this
    // provenance empty.
    std::uint16_t record_segment = 0;
    std::uint16_t record_offset = 0;
    std::vector<std::uint8_t> record_bytes;
};

enum class MillenniumDosTitleEgaRetraceEonProvenance : std::uint8_t {
    host_display_tick,
    original_vga_observation,
};

// Eon-owned timing result for the English EGA title's function-$0013 wait.
// The tick identifies the host scheduler event; its status reads are not
// observations of original VGA hardware.
struct MillenniumDosTitleEgaRetraceEonResult {
    std::uint64_t generation = 0;
    std::uint64_t host_vblank_tick = 0;
    MillenniumDosTitleEgaRetraceEonProvenance provenance =
        MillenniumDosTitleEgaRetraceEonProvenance::host_display_tick;
    MillenniumDosVideoFunction13InterruptOutcome interrupt;
};

struct MillenniumDosTitleMcgaDrawPrefix {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::uint32_t outer_pass = 0;
    std::uint16_t selector_address = 0, buffer_offset = 0;
    std::uint8_t selector = 0;
    std::uint16_t row_first_word = 0, row_second_word = 0;
    std::uint16_t width = 0, height = 0;
    bool loading_glyph = false;
};

struct MillenniumDosTitleMcgaLoopTail {
    std::uint16_t saved_si = 0, saved_cx = 0, next_si = 0, next_cx = 0;
    std::uint16_t call_sp = 0, next_sp = 0, next_ip = 0;
};

enum class MillenniumDosTitleEgaSelectorByteProvenance : std::uint8_t {
    eon_com_psp,
    eon_loaded_com_image,
};

struct MillenniumDosTitleEgaDrawCallerCheckpoint {
    std::uint64_t generation = 0;
    std::uint64_t host_vblank_tick = 0;
    std::uint16_t timer_counter = 0;
    std::uint16_t selector_state_before = 0;
    std::uint16_t selector_address = 0;
    std::uint8_t selector_byte = 0;
    MillenniumDosTitleEgaSelectorByteProvenance selector_provenance =
        MillenniumDosTitleEgaSelectorByteProvenance::eon_loaded_com_image;
    std::uint8_t selected_index = 0;
    std::uint16_t selected_buffer_offset = 0;
    std::uint16_t table_word_zero = 0;
    std::uint16_t table_word_two = 0;
    std::uint16_t descriptor_height = 0;
    std::uint16_t descriptor_width = 0;
    std::uint16_t next_instruction_address = 0x174a;
    std::uint16_t required_source_segment = 0;
    std::uint16_t required_source_offset = 0;
    bool selected_table_words_available = false;
    bool descriptor_dimensions_available = false;
    std::uint16_t call_address = 0x1764;
    std::uint16_t wrapper_address = 0x0122;
    std::uint16_t interrupt_address = 0x0127;
    std::uint16_t function = 0x0006;
    // Derived only for Eon's hash-admitted COM contract. The stack bytes
    // themselves remain outside NativeRuntimeMemory.
    std::uint16_t eon_call_stack_segment = 0;
    std::uint16_t eon_call_stack_pointer = 0;
    std::uint16_t eon_dispatch_stack_pointer = 0;
    std::uint16_t eon_dispatcher_entry = 0;
    std::uint16_t eon_function_six_table_entry = 0;
    std::uint16_t eon_function_six_handler = 0;
    std::uint16_t eon_function_six_handler_initial_sp = 0;
    std::uint16_t eon_function_six_next_instruction = 0x08a6;
    std::uint16_t eon_function_six_descriptor_x = 0;
    std::uint16_t eon_function_six_descriptor_width = 0;
    std::uint16_t eon_function_six_clipped_width = 0;
    std::uint8_t eon_function_six_attribute = 0;
    std::uint16_t eon_function_six_flags_push = 0;
    std::uint16_t eon_function_six_port_value = 0;
    bool eon_function_six_prefix_completed = false;
    bool eon_function_six_port_write_executed = false;
    std::uint16_t eon_function_six_code_segment = 0;
    bool eon_function_six_prepare_completed = false;
    bool eon_function_six_address_helper_completed = false;
    std::uint16_t eon_function_six_source_segment = 0;
    std::uint16_t eon_function_six_source_offset = 0;
    std::uint16_t eon_function_six_source_width = 0;
    std::uint16_t eon_function_six_source_width_groups = 0;
    std::uint16_t eon_function_six_source_height = 0;
    std::uint16_t eon_function_six_row_offset = 0;
    std::uint16_t eon_function_six_stride = 0;
    std::uint16_t eon_function_six_source_plane_stride = 0;
    std::uint16_t eon_function_six_lookup_ax = 0;
    std::uint16_t eon_function_six_lookup_initial_ax = 0;
    std::uint16_t eon_function_six_lookup_bx = 0;
    std::uint16_t eon_function_six_lookup_initial_dx = 0;
    std::uint16_t eon_function_six_lookup_dx = 0;
    std::uint16_t eon_function_six_lookup_table_offset = 0;
    std::uint16_t eon_function_six_lookup_final_sp = 0;
    std::uint16_t eon_function_six_lookup_di = 0;
    std::uint16_t eon_function_six_alignment_di = 0;
    std::uint16_t eon_function_six_alignment_next_instruction = 0;
    std::uint16_t eon_function_six_destination_segment = 0;
    std::uint16_t eon_function_six_destination_offset = 0;
    std::uint16_t eon_function_six_destination_row_advance = 0;
    std::uint16_t eon_function_six_source_row_advance = 0;
    std::uint16_t eon_function_six_setup_stack_pointer = 0;
    std::uint16_t eon_function_six_setup_stack_pointer_before_popf = 0;
    std::uint16_t eon_function_six_setup_saved_flags = 0;
    std::uint16_t eon_function_six_setup_next_instruction = 0;
    std::uint8_t eon_function_six_setup_driver_branch_byte = 0;
    std::uint8_t eon_function_six_first_mask = 0;
    std::uint8_t eon_function_six_second_mask = 0;
    std::uint16_t eon_function_six_copy_byte_count = 0;
    std::uint16_t eon_function_six_copy_height = 0;
    std::uint32_t eon_function_six_plane_write_count = 0;
    std::uint32_t eon_function_six_unknown_masked_write_count = 0;
    std::string eon_function_six_plane_write_sha256 = {};
    bool eon_function_six_planar_copy_completed = false;
    std::optional<MillenniumDosEgaUnalignedCopyOutcome>
        eon_function_six_unaligned_first_xchg = {};
    std::optional<MillenniumDosEgaUnalignedCopyOutcome>
        eon_function_six_unaligned_second_xchg = {};
    std::optional<MillenniumDosEgaUnalignedCopyOutcome>
        eon_function_six_unaligned_trailing_edge_xchg = {};
    std::vector<MillenniumDosEgaUnalignedCopyOutcome>
    eon_function_six_unaligned_repeated_xchgs = {};
    std::vector<std::uint8_t> eon_function_six_unaligned_repeated_plane_masks = {};
    std::vector<std::uint16_t> eon_function_six_unaligned_repeated_row_indices = {};
    std::uint16_t eon_function_six_unaligned_completed_row_count = 0;
    std::uint8_t eon_function_six_unaligned_completed_plane_count = 0;
    std::optional<MillenniumDosEgaUnalignedEntryOutcome>
        eon_function_six_unaligned_entry = {};
    std::uint16_t eon_function_six_unaligned_full_byte_xchg_count = 0;
    std::uint16_t eon_function_six_unaligned_remaining_bx = 0;
    bool eon_function_six_lookup_dx_known = false;
    bool eon_function_six_lookup_completed = false;
    bool eon_function_six_lookup_carry = false;
    bool eon_function_six_alignment_completed = false;
    bool eon_function_six_aligned_setup_completed = false;
    bool eon_function_six_setup_popf_completed = false;
    bool eon_function_six_setup_driver_branch_byte_read = false;
    bool eon_function_six_setup_cleanup_path = false;
    bool eon_draw_loop_tail_completed = false;
    bool eon_draw_loop_return_chain_completed = false;
    std::uint16_t eon_draw_loop_shadow_stack_segment = 0;
    std::uint16_t eon_draw_loop_sp_at_handler_ret = 0;
    std::uint16_t eon_draw_loop_sp_at_dispatch_iret = 0;
    std::uint16_t eon_draw_loop_sp_at_wrapper_ret = 0;
    std::uint16_t eon_draw_loop_sp_at_helper_ret = 0;
    std::uint16_t eon_draw_loop_sp_at_loop_tail = 0;
    std::uint16_t eon_draw_loop_saved_si_address = 0;
    std::uint16_t eon_draw_loop_saved_bx_address = 0;
    std::uint16_t eon_draw_loop_saved_cx_address = 0;
    std::uint16_t eon_draw_loop_saved_si = 0;
    std::uint16_t eon_draw_loop_saved_bx = 0;
    std::uint16_t eon_draw_loop_saved_cx = 0;
    std::uint16_t eon_draw_loop_next_si = 0;
    std::uint16_t eon_draw_loop_next_bx = 0;
    std::uint16_t eon_draw_loop_next_cx = 0;
    std::uint16_t eon_draw_loop_next_sp = 0;
    std::uint16_t eon_draw_loop_next_instruction = 0;
    std::uint16_t eon_draw_loop_iteration = 0;
    std::uint16_t eon_draw_loop_row_index = 0;
    std::uint16_t eon_draw_loop_outer_pass = 0;
    bool function_six_executed = false;
    bool loading_string_glyph = false;
    std::uint8_t loading_string_glyph_index = 0;
    std::uint8_t loading_string_character = 0;
    std::uint8_t loading_string_selector = 0;
};

struct MillenniumDosTitleSelectedCalleeResultObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t wrapper_return_address = 0;
    std::uint16_t selected_callee_return_address = 0;
    std::uint16_t ax = 0;
    std::uint16_t flags = 0;
};

struct MillenniumDosTitleBiosInterruptBoundary {
    std::uint16_t selected_followup_call_address = 0;
    std::uint16_t selected_followup_call_target = 0;
    std::uint16_t interrupt_address = 0;
    std::uint8_t interrupt = 0;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t cx = 0;
    std::uint16_t dx_known_mask = 0;
    std::uint16_t dx_known_value = 0;
    std::uint16_t source_address = 0;
    bool result_observed = false;
};

struct MillenniumDosTitleBiosResultObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    std::uint16_t ax = 0;
    std::uint16_t flags = 0;
};

struct MillenniumDosTitleBiosResultRecord {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    std::uint16_t ax = 0;
    std::uint16_t flags = 0;
    bool native_compatibility_result = false;
};

enum class MillenniumDosTitlePaletteWriteKind {
    ega_palette_register,
    dac_color_register,
};

struct MillenniumDosTitlePaletteWrite {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t source_address = 0;
    std::uint16_t register_index = 0;
    MillenniumDosTitlePaletteWriteKind kind{};
    std::uint8_t value = 0;
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
    constexpr bool operator==(const MillenniumDosTitlePaletteWrite&) const = default;
};

struct MillenniumDosTitleDosResultObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    bool carry = false;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t flags = 0;
};

struct MillenniumDosTitleDosResultRecord {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    bool carry = false;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t flags = 0;
};

struct MillenniumDosTitleDosFileResultObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    bool carry = false;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t cx = 0;
    std::uint16_t dx = 0;
    std::uint16_t flags = 0;
};

struct MillenniumDosTitleDosFileResultRecord {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    bool carry = false;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t cx = 0;
    std::uint16_t dx = 0;
    std::uint16_t flags = 0;
};

struct MillenniumDosTitleDosVectorResultObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t es = 0;
    std::uint16_t flags = 0;
};

struct MillenniumDosTitleDosVectorResultRecord {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t es = 0;
    std::uint16_t flags = 0;
};

struct MillenniumDosTitleSetupBiosResultObservation {
    std::uint64_t sequence = 0;
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t flags = 0;
};

struct MillenniumDosTitleSetupBiosBoundary {
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    std::uint8_t interrupt = 0;
    std::uint16_t ax_known_mask = 0;
    std::uint16_t ax_known_value = 0;
    std::uint16_t bx_known_mask = 0;
    std::uint16_t bx_known_value = 0;
    bool result_observed = false;
};

struct MillenniumDosTitleFarReadBoundary {
    std::uint16_t instruction_address = 0;
    std::uint16_t source_segment = 0;
    std::uint16_t source_offset = 0;
    std::uint16_t word_count = 0;
    std::uint16_t destination_segment = 0;
    std::uint16_t destination_offset = 0;
};

struct MillenniumDosTitleFarWordsObservation {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    std::uint16_t source_segment = 0;
    std::uint16_t source_offset = 0;
    std::uint16_t first_word = 0;
    std::uint16_t second_word = 0;
};
struct MillenniumDosTitleFarWordObservation {
    std::uint64_t sequence=0;
    std::uint16_t instruction_address=0;
    std::uint16_t source_segment=0;
    std::uint16_t source_offset=0;
    std::uint16_t word=0;
};
struct MillenniumDosTitleFarByteBoundary {
    std::uint16_t instruction_address=0;
    std::uint16_t source_segment=0;
    std::uint16_t source_offset=0;
    std::uint16_t destination_offset=0;
};
struct MillenniumDosTitleFarByteObservation {
    std::uint64_t sequence=0;
    std::uint16_t instruction_address=0;
    std::uint16_t source_segment=0;
    std::uint16_t source_offset=0;
    std::uint8_t byte=0;
};

struct MillenniumDosTitleModeTwoDriveRequest {
    std::uint64_t first_sequence = 0;
    std::size_t maximum_observations = 0;
};

struct MillenniumDosTitleModeTwoDriveResult {
    bool accepted = false;
    bool returned = false;
    std::size_t observation_count = 0;
    std::string error;
    bool stopped_at_boundary = false;
};

// A deliberately narrow owned-media continuation for the second descriptor's
// byte and word decoder.  This is not a DOS address-space resolver: it only
// admits the canonical relocated TITLE.LIB view established by the verified
// descriptor pair.
struct MillenniumDosTitleDescriptorStreamDriveRequest {
    std::uint64_t first_sequence = 0;
    std::size_t maximum_observations = 0;
};

struct MillenniumDosTitleDescriptorStreamDriveResult {
    bool accepted = false;
    bool stopped_at_boundary = false;
    std::size_t observation_count = 0;
    std::string error;
};

struct MillenniumDosTitleDosBoundary {
    std::uint16_t interrupt_address = 0;
    std::uint16_t return_address = 0;
    std::uint8_t interrupt = 0;
    std::uint8_t service = 0;
    std::uint16_t ax_known_mask = 0;
    std::uint16_t ax_known_value = 0;
    std::uint16_t bx = 0;
    std::uint16_t segment = 0;
    std::uint16_t dx = 0;
    bool result_observed = false;
    std::uint16_t cx = 0;
    std::uint16_t source_address = 0;
    std::uint16_t source_size = 0;
};

struct MillenniumDosTitleInitializationMemoryEffect {
    std::uint16_t instruction_address = 0;
    std::uint16_t offset = 0;
    MillenniumDosTitleInitializationEffectWidth width =
        MillenniumDosTitleInitializationEffectWidth::byte;
    std::uint16_t value = 0;
    std::uint16_t segment = 0;
    bool explicit_segment = false;
};

struct MillenniumDosTitleInitializationRegisterEffect {
    std::uint16_t instruction_address = 0;
    std::string_view register_name;
    std::uint16_t value = 0;
};

struct MillenniumDosTitlePrivateInterruptBoundary {
    std::uint16_t call_address = 0;
    std::uint16_t wrapper_address = 0;
    std::uint16_t interrupt_address = 0;
    std::uint8_t interrupt = 0;
    std::uint16_t function = 0;
    std::uint16_t record_segment = 0;
    std::uint16_t record_offset = 0;
    bool result_observed = false;
    bool stack_storage_modeled = false;
};

struct MillenniumDosTitleInitializationCheckpoint {
    MillenniumDosTitleInitializationState state =
        MillenniumDosTitleInitializationState::awaiting_entry;
    std::uint64_t last_sequence = 0;
    std::uint16_t child_code_segment = 0;
    std::vector<MillenniumDosTitleInitializationRegisterEffect> register_effects;
    std::vector<MillenniumDosTitleInitializationMemoryEffect> memory_effects;
    MillenniumDosTitlePrivateInterruptBoundary boundary;
    std::uint16_t observed_ax = 0;
    std::uint16_t observed_flags = 0;
    std::uint8_t selected_mode = 0;
    std::uint16_t selected_call_address = 0;
    std::uint16_t selected_call_target = 0;
    MillenniumDosTitlePrivateInterruptBoundary selected_callee_boundary;
    std::uint16_t selected_callee_observed_ax = 0;
    std::uint16_t selected_callee_observed_flags = 0;
    std::uint16_t selected_followup_call_address = 0;
    std::uint16_t selected_followup_call_target = 0;
    MillenniumDosTitleBiosInterruptBoundary bios_boundary;
    std::vector<MillenniumDosTitleBiosResultRecord> bios_results;
    std::vector<MillenniumDosTitlePaletteWrite> palette_writes;
    std::uint16_t title_main_call_address = 0;
    std::uint16_t title_main_call_target = 0;
    MillenniumDosTitleDosBoundary dos_boundary;
    std::vector<MillenniumDosTitleDosResultRecord> dos_results;
    std::vector<MillenniumDosTitleDosFileResultRecord> dos_file_results;
    std::vector<MillenniumDosTitleDosVectorResultRecord> dos_vector_results;
    MillenniumDosTitleSetupBiosBoundary setup_bios_boundary;
    std::vector<MillenniumDosTitleSetupBiosResultObservation> setup_bios_results;
    std::vector<MillenniumDosTitleInt15EonNoCassetteResult>
        eon_setup_bios_policy_results;
    MillenniumDosTitleFarReadBoundary far_read_boundary;
    std::vector<MillenniumDosTitleFarWordsObservation> far_word_observations;
    std::vector<MillenniumDosTitleFarWordObservation> far_single_word_observations;
    MillenniumDosTitleFarByteBoundary far_byte_boundary;
    std::vector<MillenniumDosTitleFarByteObservation> far_byte_observations;
    std::vector<std::uint64_t> eon_owned_far_read_sequences;
    std::uint16_t failure_address = 0;
    std::uint16_t continuation_address = 0;
    std::uint16_t post_video_observed_ax = 0;
    std::uint16_t post_video_observed_flags = 0;
    std::uint16_t graphics_record_observed_ax = 0;
    std::uint16_t graphics_record_observed_flags = 0;
    std::uint16_t post_descriptor_observed_ax = 0;
    std::uint16_t post_descriptor_observed_flags = 0;
    std::vector<std::uint8_t> post_descriptor_observed_record;
    std::uint32_t title_library_cursor = 0;
    std::uint16_t title_library_segment = 0;
    std::uint16_t title_library_first_read_count = 0;
    std::uint16_t title_library_read_count = 0;
    bool eon_timer_vector_policy_applied = false;
    bool eon_keyboard_vector_policy_applied = false;
    bool eon_keyboard_vector_restore_completed = false;
    bool eon_title_exit_code_initialized = false;
    std::optional<std::uint16_t> eon_title_cleanup_stack_pointer;
    bool eon_mouse_reset_completed = false;
    std::optional<std::uint16_t> eon_mouse_reset_ax;
    std::optional<std::uint16_t> eon_mouse_reset_button_count;
    bool eon_title_exit_timer_vector_restored = false;
    std::optional<std::uint16_t> eon_title_exit_dos_interrupt_ax;
    std::optional<std::uint16_t> eon_private_int91_ax;
    std::optional<std::uint16_t> eon_private_int91_flags;
    std::optional<std::uint64_t> eon_private_int91_generation;
    std::optional<MillenniumDosVideoFunctionNineteenEonCheckpoint>
        eon_post_video_function_nineteen;
    bool eon_p00_payload_decoded = false;
    std::uint16_t eon_p00_output_segment = 0;
    std::uint16_t eon_p00_output_offset = 0;
    std::uint32_t eon_p00_pixel_count = 0;
    std::string eon_p00_pixels_sha256;
    std::uint8_t descriptor_selected_mode = 0;
    unsigned descriptor_loop_iteration = 0;
    bool descriptor_loop_owned = false;
    bool eon_planar_output_present = false;
    std::uint16_t eon_planar_output_segment = 0;
    std::uint16_t eon_planar_output_offset = 0;
    std::uint16_t eon_planar_transform_width = 0;
    std::uint16_t eon_planar_transform_height = 0;
    std::uint16_t eon_planar_plane_stride = 0;
    std::uint32_t eon_planar_output_byte_count = 0;
    unsigned eon_planar_descriptor_iteration = 0;
    std::uint32_t eon_planar_lookup_file_offset = 0;
    std::string eon_planar_output_sha256;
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
    std::vector<EgaPlanarOutput> eon_planar_outputs;
    std::optional<MillenniumDosTitleEgaRetraceEonResult> eon_ega_retrace_result;
    std::optional<MillenniumDosTitleEgaDrawCallerCheckpoint> eon_ega_draw_caller;
    std::vector<MillenniumDosTitleEgaDrawCallerCheckpoint> eon_ega_draw_rows;
    std::vector<MillenniumDosTitleEgaDrawCallerCheckpoint> eon_ega_loading_glyphs;
    std::uint8_t eon_loading_string_next_glyph_index = 0;
    std::uint16_t eon_draw_outer_cx_initial = 0;
    std::uint16_t eon_draw_outer_cx_remaining = 0;
    std::uint16_t eon_draw_outer_pass_count = 0;
    bool eon_draw_outer_loop_completed = false;
    std::optional<MillenniumDosTitleMcgaFunctionNineteenResult> eon_mcga_function_nineteen;
    std::optional<MillenniumDosTitleEgaRetraceEonResult> eon_mcga_retrace_result;
    std::optional<MillenniumDosTitleMcgaDrawPrefix> eon_mcga_draw_prefix;
    std::optional<MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome> eon_mcga_dispatch_setup;
    std::optional<MillenniumDosVideoFunctionSixMcgaHelperOutcome> eon_mcga_helper;
    std::optional<MillenniumDosVideoFunctionSixMcgaCallerOutcome> eon_mcga_draw;
    std::uint64_t eon_mcga_draw_bytes = 0;
    std::optional<MillenniumDosTitleMcgaLoopTail> eon_mcga_loop_tail;
    std::uint32_t eon_mcga_completed_rows = 0;
    std::uint32_t eon_mcga_completed_passes = 0;
};

// Native execution of TITLES.EXE's deterministic $1b80 startup through the
// exact $0122 wrapper request. It records instruction-defined register state
// and stops before INT 91h can return. The wrapper's x86 stack storage is not
// synthesized because the narrow compatibility child allocation does not
// establish the original DOS process memory extent.
class MillenniumDosTitleInitializationSession {
public:
    MillenniumDosTitleInitializationSession(
        std::span<const std::uint8_t> titles_executable,
        std::uint16_t child_code_segment, std::uint64_t entry_sequence);

    void execute_exact_startup(std::uint64_t sequence,
        std::uint16_t entry_address, std::uint16_t call_address,
        std::uint16_t wrapper_address, std::uint8_t interrupt);
    // Record a separately provenance-tagged Eon virtual-VGA return. This does
    // not advance or satisfy the external-observation API; it lets the later
    // Eon no-cassette setup policy verify that its own bounded INT 91h path ran.
    void record_eon_virtual_vga_private_int91_return(std::uint64_t sequence,
        std::uint64_t expected_generation, MillenniumDosVideoDriverKind,
        const MillenniumDosVirtualVgaEonPrivateInt91Return&);
    void observe_private_interrupt_result(
        const MillenniumDosTitlePrivateInterruptResultObservation&);
    void execute_selected_callee_start(std::uint64_t sequence,
        std::uint16_t selected_call_address, std::uint16_t selected_call_target);
    void advance_eon_selected_function_four(std::uint64_t sequence,
        std::uint64_t expected_generation,
        const MillenniumDosVideoFunctionFourEonCheckpoint&);
    void advance_eon_post_video_function_nineteen(std::uint64_t sequence,
        const MillenniumDosVideoFunctionNineteenEonCheckpoint&);
    void advance_eon_post_video_mcga_function_nineteen(std::uint64_t sequence,
        const MillenniumDosTitleMcgaFunctionNineteenResult& result);
    [[nodiscard]] const auto& eon_mcga_function_nineteen() const noexcept {
        return eon_mcga_function_nineteen_;
    }
    [[nodiscard]] bool eon_ega_draw_ready() const noexcept {
        return eon_ega_draw_caller_ && eon_ega_draw_caller_->eon_function_six_planar_copy_completed;
    }
    [[nodiscard]] bool waiting_for_retrace() const noexcept {
        return state_ == MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary;
    }
    [[nodiscard]] MillenniumDosTitleInitializationState initialization_state() const noexcept { return state_; }
    [[nodiscard]] const auto& eon_mcga_draw_prefix() const noexcept { return eon_mcga_draw_prefix_; }
    void record_eon_title_buffer_segments(
        const MillenniumDosTitleMemoryEonCheckpoint&,
        std::span<const std::uint8_t> exact_title_executable);
    void record_eon_title_library_allocation(
        const MillenniumDosTitleLibraryReadEonCheckpoint&,
        std::span<const std::uint8_t> exact_title_library);
    void observe_selected_callee_private_interrupt_result(
        const MillenniumDosTitleSelectedCalleeResultObservation&);
    void execute_selected_followup_start(std::uint64_t sequence,
        std::uint16_t selected_followup_call_address,
        std::uint16_t selected_followup_call_target);
    void observe_bios_palette_result(
        const MillenniumDosTitleBiosResultObservation&,
        std::span<const std::uint8_t> titles_executable);
    void execute_native_palette_bios_service(
        std::span<const std::uint8_t> titles_executable);
    void execute_title_main_allocation_start(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target);
    void observe_dos_memory_result(
        const MillenniumDosTitleDosResultObservation&);
    void observe_dos_file_result(
        const MillenniumDosTitleDosFileResultObservation&,
        std::span<const std::uint8_t> title_library = {});
    void execute_post_relocation(std::uint64_t sequence,
        std::span<const std::uint8_t> title_library);
    void execute_post_library_setup(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target);
    void observe_dos_vector_result(
        const MillenniumDosTitleDosVectorResultObservation&);
    void observe_setup_bios_result(
        const MillenniumDosTitleSetupBiosResultObservation&);
    void execute_eon_setup_no_cassette_policy(std::uint64_t sequence,
        const MillenniumDosTitleInt15EonNoCassetteResult&,
        const MillenniumDosTitleVirtualDosVectorPolicyEonCheckpoint&);
    void execute_next_setup(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target);
    void execute_followup_setup(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target);
    // Install Eon's explicit null-prior-handler timer policy at the exact
    // hash-bound DOS vector read boundary. This remains separate from the
    // original-media far-word observation API.
    void execute_eon_timer_vector_policy(std::uint64_t sequence,
        std::span<const std::uint8_t> titles_executable,
        NativeRuntimeMemory& memory);
    // Install Eon's null-prior-handler INT 9 policy without claiming an
    // observed prior handler or invoking the original IRQ chain.
    void execute_eon_keyboard_vector_policy(std::uint64_t sequence,
        std::span<const std::uint8_t> titles_executable,
        NativeRuntimeMemory& memory);
    void observe_far_words(const MillenniumDosTitleFarWordsObservation&);
    void advance_eon_owned_graphics_far_read(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_title_library,
        const NativeRuntimeMemory& runtime_memory);
    void execute_eon_p00_payload_codec(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable,
        std::span<const std::uint8_t> exact_title_library,
        std::uint16_t owned_output_segment, std::uint16_t owned_library_segment,
        NativeRuntimeMemory& runtime_memory);
    bool descriptor_loop_can_drive() const;
    void advance_owned_descriptor_loop_caller(
        std::uint64_t sequence, const NativeRuntimeMemory& memory);
    void advance_eon_owned_ega_descriptor_retrace(std::uint64_t sequence,
        std::uint64_t expected_generation,
        const MillenniumDosTitleEgaRetraceEonResult&);
    void advance_eon_owned_mcga_descriptor_retrace(std::uint64_t sequence,
        std::uint64_t expected_generation, const MillenniumDosTitleEgaRetraceEonResult&);
    void advance_eon_owned_mcga_draw_prefix(std::uint64_t sequence,
        std::uint64_t expected_generation, std::span<const std::uint8_t> titles,
        NativeRuntimeMemory& memory);
    void advance_eon_owned_mcga_loading_glyph_prefix(std::uint64_t sequence,
        std::uint64_t generation, std::span<const std::uint8_t> titles,
        NativeRuntimeMemory& memory);
    void record_eon_mcga_dispatch_setup(const MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome&);
    void record_eon_mcga_helper(const MillenniumDosVideoFunctionSixMcgaHelperOutcome&);
    void record_eon_mcga_draw(const MillenniumDosVideoFunctionSixMcgaCallerOutcome&, std::uint64_t bytes);
    void advance_eon_owned_mcga_loop_tail(std::uint64_t sequence, std::uint64_t generation,
        std::span<const std::uint8_t> titles, std::span<const std::uint8_t> driver);
    void advance_eon_owned_ega_post_input_call(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable);
    void advance_eon_owned_mcga_post_input_call(std::uint64_t sequence,
        std::span<const std::uint8_t> titles);
    void advance_eon_owned_ega_loading_string_setup(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable, bool mcga = false);
    void advance_eon_owned_ega_draw_caller(std::uint64_t sequence,
        std::uint64_t expected_generation,
        std::span<const std::uint8_t> exact_titles_executable,
        std::span<const std::uint8_t> exact_ega_driver,
        std::uint16_t exact_ega_driver_segment,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_ega_draw_caller_iteration(std::uint64_t sequence,
        std::uint64_t expected_generation,
        std::span<const std::uint8_t> exact_titles_executable,
        std::span<const std::uint8_t> exact_ega_driver,
        std::uint16_t exact_ega_driver_segment,
        std::uint16_t row_si, std::uint16_t row_cx, unsigned row_index,
        NativeRuntimeMemory& runtime_memory,
        std::optional<unsigned> loading_string_glyph_index = std::nullopt);
    void advance_eon_owned_ega_loading_string_glyph_iteration(std::uint64_t sequence,
        std::uint64_t expected_generation,
        std::span<const std::uint8_t> exact_titles_executable,
        std::span<const std::uint8_t> exact_ega_driver,
        std::uint16_t exact_ega_driver_segment, unsigned glyph_index,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_ega_loading_string_terminator(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable,
        NativeRuntimeMemory& runtime_memory, bool mcga = false);
    void advance_eon_owned_ega_keyboard_vector_restore(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_title_mouse_reset_prefix(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_title_mouse_reset(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_title_exit_jump(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_title_exit_timer_vector_restore(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_title_exit_dos_register_setup(std::uint64_t sequence,
        std::span<const std::uint8_t> exact_titles_executable,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_ega_graphics_controller_write(std::uint64_t sequence,
        std::uint64_t expected_generation, std::uint16_t instruction_address,
        std::uint16_t port, std::uint16_t value);
    void advance_eon_owned_ega_function_six_address_setup(std::uint64_t sequence,
        std::uint64_t expected_generation, std::span<const std::uint8_t> exact_ega_driver,
        std::uint16_t exact_ega_driver_segment, NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_ega_planar_copy(std::uint64_t sequence,
        std::uint64_t expected_generation, std::span<const std::uint8_t> exact_ega_driver,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_ega_unaligned_first_xchg(std::uint64_t sequence,
        std::uint64_t expected_generation, std::span<const std::uint8_t> exact_ega_driver,
        MillenniumDosVirtualVgaEonCompatibilityService& virtual_vga,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_ega_unaligned_full_byte_xchg(std::uint64_t sequence,
        std::uint64_t expected_generation, std::span<const std::uint8_t> exact_ega_driver,
        MillenniumDosVirtualVgaEonCompatibilityService& virtual_vga,
        NativeRuntimeMemory& runtime_memory);
    void advance_eon_owned_ega_draw_loop_tail(std::uint64_t sequence,
        std::uint64_t expected_generation,
        std::span<const std::uint8_t> exact_titles_executable,
        std::span<const std::uint8_t> exact_ega_driver);
    MillenniumDosTitleModeTwoDriveResult drive_descriptor_loop_from_title_library(
        NativeRuntimeMemory&, std::span<const std::uint8_t>,
        MillenniumDosTitleModeTwoDriveRequest);
    void consume_next_descriptor_mode_two_header(std::uint64_t sequence,
        std::span<const std::uint8_t> title_library);
    void consume_next_descriptor_pair(std::uint64_t sequence,
        std::span<const std::uint8_t> title_library);
    void observe_far_word(const MillenniumDosTitleFarWordObservation&);
    void observe_far_byte(const MillenniumDosTitleFarByteObservation&);
    [[nodiscard]] MillenniumDosTitleModeTwoDriveResult drive_mode_two_from_owned_memory(
        NativeRuntimeMemory&, MillenniumDosTitleModeTwoDriveRequest);
    [[nodiscard]] MillenniumDosTitleDescriptorStreamDriveResult
    drive_next_descriptor_stream_from_title_library(
        std::span<const std::uint8_t>, MillenniumDosTitleDescriptorStreamDriveRequest);
    void execute_video_hook_setup(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target);
    void execute_post_video_mode_call(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target);
    void execute_post_video_setup(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target);
    void execute_post_video_graphics_call(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target);
    void execute_post_video_followup(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target,
        const NativeRuntimeMemory& runtime_memory);
    void execute_post_video_followup(std::uint64_t sequence,
        std::uint16_t call_address, std::uint16_t call_target);

    [[nodiscard]] MillenniumDosTitleInitializationCheckpoint checkpoint() const;

private:
    void complete_bios_palette_result(
        const MillenniumDosTitleBiosResultObservation&,
        std::span<const std::uint8_t> titles_executable,
        bool native_compatibility_result);

    void advance_encoded_record_complete();
    void advance_descriptor_mode_two_return();
    [[nodiscard]] std::optional<std::uint16_t> descriptor_cached_local_word(
        std::uint16_t address) const;
    [[nodiscard]] std::optional<std::uint16_t> descriptor_cached_local_effect(
        std::uint16_t address, bool require_zero_segment) const;
    MillenniumDosTitleInitializationState state_ =
        MillenniumDosTitleInitializationState::awaiting_entry;
    std::uint64_t last_sequence_ = 0;
    std::uint64_t last_eon_ega_retrace_tick_ = 0;
    std::uint64_t last_eon_mcga_retrace_tick_ = 0;
    std::optional<MillenniumDosTitleEgaRetraceEonResult> eon_ega_retrace_result_;
    std::optional<MillenniumDosTitleEgaRetraceEonResult> eon_mcga_retrace_result_;
    std::optional<MillenniumDosTitleMcgaDrawPrefix> eon_mcga_draw_prefix_;
    std::optional<MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome> eon_mcga_dispatch_setup_;
    std::optional<MillenniumDosVideoFunctionSixMcgaHelperOutcome> eon_mcga_helper_;
    std::optional<MillenniumDosVideoFunctionSixMcgaCallerOutcome> eon_mcga_draw_;
    std::uint64_t eon_mcga_draw_bytes_ = 0;
    std::optional<MillenniumDosTitleMcgaLoopTail> eon_mcga_loop_tail_;
    std::uint32_t eon_mcga_completed_rows_ = 0;
    std::uint32_t eon_mcga_completed_passes_ = 0;
    std::optional<MillenniumDosTitleEgaDrawCallerCheckpoint> eon_ega_draw_caller_;
    std::vector<MillenniumDosTitleEgaDrawCallerCheckpoint> eon_ega_draw_rows_;
    std::vector<MillenniumDosTitleEgaDrawCallerCheckpoint> eon_ega_loading_glyphs_;
    std::uint8_t eon_loading_string_next_glyph_index_ = 0;
    std::uint16_t eon_draw_outer_cx_initial_ = 0;
    std::uint16_t eon_draw_outer_cx_remaining_ = 0;
    std::uint16_t eon_draw_outer_pass_count_ = 0;
    bool eon_draw_outer_loop_completed_ = false;
    std::uint16_t eon_draw_outer_pass_base_ = 0;
    std::uint16_t eon_draw_outer_terminal_address_ = 0x1c28;
    std::uint16_t child_code_segment_ = 0;
    std::vector<MillenniumDosTitleInitializationRegisterEffect> effects_;
    std::vector<MillenniumDosTitleInitializationMemoryEffect> memory_effects_;
    MillenniumDosTitlePrivateInterruptBoundary boundary_;
    MillenniumDosTitlePrivateInterruptBoundary selected_callee_boundary_;
    std::uint16_t observed_ax_ = 0;
    std::uint16_t observed_flags_ = 0;
    std::uint8_t selected_mode_ = 0;
    std::uint16_t selected_call_address_ = 0;
    std::uint16_t selected_call_target_ = 0;
    std::uint16_t selected_callee_observed_ax_ = 0;
    std::uint16_t selected_callee_observed_flags_ = 0;
    std::uint16_t selected_followup_call_address_ = 0;
    std::uint16_t selected_followup_call_target_ = 0;
    bool post_video_repeat_ = false;
    bool second_descriptor_payload_ = false;
    unsigned descriptor_loop_iteration_ = 0;
    bool descriptor_loop_owned_ = false;
    bool descriptor_loop_driving_ = false;
    bool eon_planar_output_present_ = false;
    std::uint16_t eon_planar_output_segment_ = 0;
    std::uint16_t eon_planar_output_offset_ = 0;
    std::uint16_t eon_planar_transform_width_ = 0;
    std::uint16_t eon_planar_transform_height_ = 0;
    std::uint16_t eon_planar_plane_stride_ = 0;
    std::uint32_t eon_planar_output_byte_count_ = 0;
    unsigned eon_planar_descriptor_iteration_ = 0;
    std::uint32_t eon_planar_lookup_file_offset_ = 0;
    std::string eon_planar_output_sha256_;
    std::vector<MillenniumDosTitleInitializationCheckpoint::EgaPlanarOutput>
        eon_planar_outputs_;
    bool descriptor_loop_local_cache_enabled_ = false;
    std::array<std::optional<std::uint16_t>, 15> descriptor_loop_local_words_{};
    std::array<std::optional<std::uint16_t>, 15> descriptor_loop_local_effects_{};
    std::array<std::optional<std::uint16_t>, 15> descriptor_loop_local_zero_segment_effects_{};
    std::optional<std::pair<std::uint16_t,std::uint16_t>> admitted_loop_pair_;
    std::uint16_t descriptor_lookup_base_ = 0x0008;
    std::uint16_t descriptor_output_offset_ = 0x0170;
    std::uint16_t descriptor_output_segment_ = 0;
    MillenniumDosTitleBiosInterruptBoundary bios_boundary_;
    std::vector<MillenniumDosTitleBiosResultRecord> bios_results_;
    std::vector<MillenniumDosTitlePaletteWrite> palette_writes_;
    std::uint16_t title_main_call_address_ = 0;
    std::uint16_t title_main_call_target_ = 0;
    MillenniumDosTitleDosBoundary dos_boundary_;
    std::vector<MillenniumDosTitleDosResultRecord> dos_results_;
    std::vector<MillenniumDosTitleDosFileResultRecord> dos_file_results_;
    std::uint16_t dos_file_handle_ = 0;
    std::uint16_t dos_file_length_low_ = 0;
    std::uint16_t title_library_segment_ = 0;
    std::uint16_t title_library_paragraphs_ = 0;
    std::uint16_t title_library_handle_ = 0;
    std::uint32_t title_library_cursor_ = 0;
    std::uint8_t title_library_read_index_ = 0;
    std::uint16_t title_library_first_read_count_ = 0;
    std::uint16_t failure_address_ = 0;
    std::size_t mode_one_table_file_offset_ = 0;
    std::uint16_t mode_one_translation_offset_ = 0;
    std::uint16_t mode_one_translation_remaining_ = 0;
    std::uint16_t continuation_address_ = 0;
    std::vector<MillenniumDosTitleDosVectorResultRecord> dos_vector_results_;
    MillenniumDosTitleSetupBiosBoundary setup_bios_boundary_;
    std::vector<MillenniumDosTitleSetupBiosResultObservation> setup_bios_results_;
    std::vector<MillenniumDosTitleInt15EonNoCassetteResult>
        eon_setup_bios_policy_results_;
    MillenniumDosTitleFarReadBoundary far_read_boundary_;
    std::vector<MillenniumDosTitleFarWordsObservation> far_word_observations_;
    std::vector<MillenniumDosTitleFarWordObservation> far_single_word_observations_;
    MillenniumDosTitleFarByteBoundary far_byte_boundary_;
    std::vector<MillenniumDosTitleFarByteObservation> far_byte_observations_;
    std::vector<std::uint64_t> eon_owned_far_read_sequences_;
    std::optional<std::uint16_t> eon_descriptor_destination_segment_;
    std::uint16_t post_video_observed_ax_ = 0;
    std::uint16_t post_video_observed_flags_ = 0;
    std::uint16_t graphics_record_observed_ax_ = 0;
    std::uint16_t graphics_record_observed_flags_ = 0;
    std::uint16_t post_descriptor_observed_ax_ = 0;
    std::uint16_t post_descriptor_observed_flags_ = 0;
    std::vector<std::uint8_t> post_descriptor_observed_record_;
    bool eon_timer_vector_policy_applied_ = false;
    bool eon_keyboard_vector_policy_applied_ = false;
    bool eon_keyboard_vector_restore_completed_ = false;
    bool eon_title_exit_code_initialized_ = false;
    std::optional<std::uint16_t> eon_title_cleanup_stack_pointer_;
    bool eon_mouse_reset_completed_ = false;
    std::optional<std::uint16_t> eon_mouse_reset_ax_;
    std::optional<std::uint16_t> eon_mouse_reset_button_count_;
    bool eon_title_exit_timer_vector_restored_ = false;
    std::optional<std::uint16_t> eon_title_exit_dos_interrupt_ax_;
    bool eon_p00_payload_decoded_ = false;
    std::uint16_t eon_p00_output_segment_ = 0;
    std::uint16_t eon_p00_output_offset_ = 0;
    std::uint32_t eon_p00_pixel_count_ = 0;
    std::string eon_p00_pixels_sha256_;
    std::optional<MillenniumDosVirtualVgaEonPrivateInt91Return>
        eon_private_int91_return_;
    std::optional<std::uint64_t> eon_private_int91_return_sequence_;
    std::optional<MillenniumDosVideoFunctionNineteenEonCheckpoint>
        eon_post_video_function_nineteen_;
    std::optional<MillenniumDosTitleMcgaFunctionNineteenResult> eon_mcga_function_nineteen_;
};

} // namespace eon

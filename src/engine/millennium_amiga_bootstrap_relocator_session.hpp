#pragma once

#include "engine/millennium_amiga_boot_setup_prefix.hpp"
#include "engine/millennium_amiga_boot_motor_return.hpp"
#include "engine/millennium_amiga_boot_read.hpp"
#include "engine/millennium_amiga_boot_motor_off.hpp"
#include "engine/millennium_amiga_boot_stack.hpp"
#include "engine/millennium_amiga_boot_stage_snapshot.hpp"
#include "engine/millennium_amiga_boot_vector_install.hpp"
#include "engine/millennium_amiga_boot_illegal_handler.hpp"

#include "engine/millennium_amiga_viewport_setup_prefix.hpp"
#include "engine/millennium_amiga_viewport_return.hpp"
#include "engine/millennium_amiga_viewport_io_prefix.hpp"
#include "engine/millennium_amiga_viewport_io_return.hpp"
#include "engine/millennium_amiga_next_call_prefix.hpp"
#include "engine/millennium_amiga_next_callee_prefix.hpp"
#include "engine/millennium_amiga_nested_call_prefix.hpp"
#include "engine/millennium_amiga_nested_init_prefix.hpp"
#include "engine/millennium_amiga_audio_init_prefix.hpp"
#include "engine/millennium_amiga_nested_return_prefix.hpp"
#include "engine/millennium_amiga_table_gate_prefix.hpp"
#include "engine/millennium_amiga_table_row_prefix.hpp"
#include "engine/millennium_amiga_table_loop_prefix.hpp"
#include "engine/millennium_amiga_table_finish_prefix.hpp"
#include "engine/millennium_amiga_table_return_prefix.hpp"
#include "engine/millennium_amiga_display_select_prefix.hpp"
#include "engine/millennium_amiga_display_init_prefix.hpp"
#include "engine/millennium_amiga_display_pointer_prefix.hpp"
#include "engine/millennium_amiga_display_mode_prefix.hpp"
#include "engine/millennium_amiga_display_row_prefix.hpp"
#include "engine/millennium_amiga_display_loop_prefix.hpp"
#include "engine/millennium_amiga_display_finish_prefix.hpp"
#include "engine/millennium_amiga_display_return_prefix.hpp"
#include "engine/millennium_amiga_interrupt_server_prefix.hpp"
#include "engine/millennium_amiga_interrupt_return_prefix.hpp"
#include "engine/millennium_amiga_graphics_unpack_prefix.hpp"
#include "engine/millennium_amiga_graphics_unpack_packets.hpp"
#include "engine/millennium_amiga_graphics_unpack_next_packets.hpp"
#include "engine/millennium_amiga_graphics_unpack_word_packets.hpp"
#include "engine/millennium_amiga_graphics_unpack_row_packet.hpp"
#include "engine/millennium_amiga_graphics_unpack_literal_packet.hpp"
#include "engine/millennium_amiga_graphics_unpack_second_row_packet.hpp"
#include "engine/millennium_amiga_graphics_unpack_third_row_packets.hpp"
#include "engine/millennium_amiga_graphics_unpack_fourth_row_packets.hpp"
#include "engine/millennium_amiga_graphics_unpack_fifth_sixth_rows.hpp"
#include "engine/millennium_amiga_graphics_unpack_long_repeat.hpp"
#include "engine/millennium_amiga_graphics_unpack_full_adapter.hpp"
#include "engine/millennium_amiga_palette_transition_prefix.hpp"
#include "engine/millennium_amiga_palette_service_return.hpp"
#include "engine/millennium_amiga_palette_final_call.hpp"
#include "engine/millennium_amiga_palette_wait_interrupt.hpp"
#include "engine/millennium_amiga_palette_interrupt_display_prefix.hpp"
#include "engine/millennium_amiga_palette_channel_prefix.hpp"
#include "engine/millennium_amiga_palette_busy_prefix.hpp"
#include "engine/millennium_amiga_palette_command_prefix.hpp"
#include "engine/millennium_amiga_palette_control_prefix.hpp"
#include "engine/millennium_amiga_palette_next_command.hpp"
#include "engine/millennium_amiga_palette_control_chain.hpp"
#include "engine/millennium_amiga_palette_dispatch_prefix.hpp"
#include "engine/millennium_amiga_palette_channel_advance.hpp"
#include "engine/millennium_amiga_palette_second_commands.hpp"
#include "engine/millennium_amiga_palette_second_dispatch.hpp"
#include "engine/millennium_amiga_palette_positive_command.hpp"
#include "engine/millennium_amiga_palette_pointer_load.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

enum class MillenniumAmigaBootstrapRelocatorState {
    awaiting_overread_byte,
    awaiting_terminal_jump,
    awaiting_setup_call_return,
    awaiting_boot_setup_exec_base,
    awaiting_boot_first_read_call,
    awaiting_boot_motor_off,
    awaiting_boot_stack_pointer,
    awaiting_boot_vector_read,
    awaiting_boot_illegal_exception,
    awaiting_boot_second_illegal_exception,
    awaiting_first_read_return,
    awaiting_opaque_first_stage,
    awaiting_first_stage_illegal_exception,
    awaiting_second_first_stage_illegal_exception,
    awaiting_first_stage_trace_exception,
    awaiting_first_stage_decrypted_instruction,
    awaiting_first_stage_decrypted_memory_write,
    awaiting_first_stage_custom_chip_write,
    awaiting_first_stage_exec_service,
    awaiting_first_stage_setup_call,
    awaiting_first_stage_graphics_allocation,
    awaiting_first_stage_graphics_init,
    awaiting_first_stage_view_init,
    awaiting_first_stage_interrupt_control,
    observed_first_stage_interrupt_control,
    awaiting_first_stage_viewport_exec_service,
    first_stage_viewport_return_branch,
    awaiting_first_stage_viewport_color,
    awaiting_first_stage_viewport_io,
    first_stage_viewport_io_returned,
    awaiting_first_stage_next_callee,
    awaiting_first_stage_nested_callee,
    awaiting_first_stage_nested_target,
    first_stage_nested_init_complete,
    first_stage_audio_init_complete,
    first_stage_nested_return_complete,
    first_stage_table_gate_complete,
    first_stage_table_row_complete,
    first_stage_table_loop_complete,
    first_stage_table_finish_complete,
    first_stage_table_return_complete,
    first_stage_display_select_complete,
    first_stage_display_init_complete,
    first_stage_display_pointer_complete,
    first_stage_display_mode_complete,
    first_stage_display_row_complete,
    first_stage_display_loop_complete,
    first_stage_display_finish_complete,
    first_stage_display_return_complete,
    awaiting_first_stage_interrupt_server,
    first_stage_interrupt_return_complete,
    first_stage_graphics_unpack_complete,
    first_stage_graphics_unpack_packets_complete,
    first_stage_graphics_unpack_next_packets_complete,
    first_stage_graphics_unpack_word_packets_complete,
    first_stage_graphics_unpack_row_packet_complete,
    first_stage_graphics_unpack_literal_packet_complete,
    first_stage_graphics_unpack_second_row_packet_complete,
    first_stage_graphics_unpack_third_row_packets_complete,
    first_stage_graphics_unpack_fourth_row_packets_complete,
    first_stage_graphics_unpack_fifth_sixth_rows_complete,
    first_stage_graphics_unpack_long_repeat_complete,
    first_stage_graphics_unpack_full_complete,
    awaiting_first_stage_palette_service,
    awaiting_first_stage_second_palette_service,
    awaiting_first_stage_final_palette_service,
    awaiting_first_stage_palette_wait_interrupt_call,
    first_stage_palette_interrupt_display_prefix_complete,
    first_stage_palette_channel_prefix_complete,
    first_stage_palette_busy_prefix_complete,
    first_stage_palette_command_prefix_complete,
    first_stage_palette_control_prefix_complete,
    first_stage_palette_next_command_complete,
    first_stage_palette_control_chain_complete,
    first_stage_palette_dispatch_prefix_complete,
    first_stage_palette_channel_advance_complete,
    first_stage_palette_second_channel_setup_complete,
    first_stage_palette_second_commands_complete,
    first_stage_palette_second_dispatch_complete,
    first_stage_palette_positive_command_complete,
    first_stage_palette_pointer_load_complete,
    first_stage_palette_sample_prefix_complete,
};

struct MillenniumAmigaBootstrapRelocatorBoundary {
    std::uint32_t instruction_address = 0;
    std::uint32_t source_address = 0;
    std::uint32_t target_address = 0;
    constexpr bool operator==(const MillenniumAmigaBootstrapRelocatorBoundary&) const = default;
};

struct MillenniumAmigaBootstrapRelocationByteEffect {
    std::uint32_t instruction_address = 0;
    std::uint32_t source_address = 0;
    std::uint32_t destination_address = 0;
    std::uint8_t value = 0;
    constexpr bool operator==(const MillenniumAmigaBootstrapRelocationByteEffect&) const = default;
};

struct MillenniumAmigaBootstrapCustomChipEffect {
    std::uint32_t instruction_address = 0;
    std::uint32_t address = 0;
    std::uint16_t value = 0;
    constexpr bool operator==(const MillenniumAmigaBootstrapCustomChipEffect&) const = default;
};

struct MillenniumAmigaFirstStageRegisterObservation {
    std::uint32_t instruction_address = 0;
    std::array<std::uint32_t, 8> data{};
    std::array<std::uint32_t, 7> address{};
    std::uint32_t stack_pointer = 0;
    std::uint32_t exception_vector_10 = 0;
};

struct MillenniumAmigaFirstStageEntryExecution {
    std::uint32_t branch_target = 0;
    std::uint32_t snapshot_address = 0;
    std::array<std::uint32_t, 16> snapshot{};
    std::uint32_t transient_stack_address = 0;
    std::uint32_t original_a6 = 0;
    std::uint32_t installed_vector_address = 0;
    std::uint32_t installed_vector_value = 0;
    std::uint32_t resulting_d0 = 0;
    std::uint32_t resulting_a6 = 0;
    std::uint32_t resulting_stack_pointer = 0;
    std::uint32_t illegal_instruction_address = 0;
};

// Complete externally observed 68000 format-0 exception entry.  Eon does not
// synthesize the supervisor transition or exception frame.  The eight vector
// longs are the exact values read by MOVEM.L $8,D0-D7 after the handler has
// restored vector $10.
struct MillenniumAmigaFirstStageIllegalObservation {
    std::uint32_t handler_entry_address = 0;
    std::uint32_t exception_frame_address = 0;
    std::uint16_t saved_status_register = 0;
    std::uint32_t saved_program_counter = 0;
    std::array<std::uint32_t, 8> vector_longs{};
};

struct MillenniumAmigaFirstStageIllegalExecution {
    std::uint32_t exception_frame_address = 0;
    std::uint16_t saved_status_register = 0;
    std::uint32_t saved_program_counter = 0;
    std::uint32_t restored_vector_value = 0;
    std::uint32_t snapshot_address = 0;
    std::array<std::uint32_t, 8> snapshot{};
    std::uint32_t installed_vector_value = 0;
    std::uint32_t resulting_a0 = 0;
    std::uint32_t resulting_stack_pointer = 0;
    std::uint32_t illegal_instruction_address = 0;
};

struct MillenniumAmigaSecondIllegalObservation {
    std::uint32_t handler_entry_address = 0;
    std::uint32_t exception_frame_address = 0;
    std::uint16_t saved_status_register = 0;
    std::uint32_t saved_program_counter = 0;
};

struct MillenniumAmigaSecondIllegalExecution {
    std::uint32_t exception_frame_address = 0;
    std::uint16_t resulting_saved_status_register = 0;
    std::uint32_t resulting_saved_program_counter = 0;
    std::uint32_t temporary_stack_address = 0;
    std::array<std::uint32_t, 3> temporary_stack{};
    std::uint32_t vector_8_value = 0;
    std::uint32_t vector_9_value = 0;
    std::uint32_t cursor_address = 0;
    std::uint32_t cursor_value = 0;
    std::uint32_t saved_ciphertext_address = 0;
    std::uint32_t saved_ciphertext_value = 0;
    std::uint32_t transformed_address = 0;
    std::uint32_t transformed_value = 0;
    std::uint32_t resulting_stack_pointer = 0;
    std::uint32_t branch_target = 0;
    std::uint32_t trace_resume_address = 0;
};

// Complete externally observed format-0 trace exception entry. The live SR
// is distinct from the saved user frame and is therefore supplied explicitly;
// Eon does not synthesize the processor's exception transition.
struct MillenniumAmigaFirstTraceObservation {
    std::uint32_t handler_entry_address = 0;
    std::uint32_t exception_frame_address = 0;
    std::uint16_t handler_status_register = 0;
    std::uint16_t saved_status_register = 0;
    std::uint32_t saved_program_counter = 0;
};

struct MillenniumAmigaFirstTraceExecution {
    std::uint32_t exception_frame_address = 0;
    std::uint16_t resulting_handler_status_register = 0;
    std::uint16_t saved_status_register = 0;
    std::uint32_t saved_program_counter = 0;
    std::uint32_t temporary_stack_address = 0;
    std::array<std::uint32_t, 3> temporary_stack{};
    std::uint32_t restored_address = 0;
    std::uint32_t restored_value = 0;
    std::uint32_t cursor_address = 0;
    std::uint32_t cursor_value = 0;
    std::uint32_t saved_ciphertext_address = 0;
    std::uint32_t saved_ciphertext_value = 0;
    std::uint32_t key_source_address = 0;
    std::uint32_t key_source_value = 0;
    std::uint32_t xor_key = 0;
    std::uint32_t transformed_address = 0;
    std::uint32_t transformed_value = 0;
    std::uint32_t resulting_stack_pointer = 0;
};

struct MillenniumAmigaTraceBranchChainObservation {
    std::array<MillenniumAmigaFirstTraceObservation,10> exceptions{};
};
struct MillenniumAmigaTraceBranchChainExecution {
    std::uint32_t addx_instruction_address=0;
    std::uint32_t resulting_d2=0;
    std::uint16_t resulting_status_register=0;
    std::array<MillenniumAmigaFirstTraceExecution,10> decryptions{};
    std::uint32_t terminal_trace_program_counter=0;
};
struct MillenniumAmigaTraceRegisterPrefixObservation {
    std::array<MillenniumAmigaFirstTraceObservation,8> exceptions{};
};
struct MillenniumAmigaTraceRegisterPrefixExecution {
    std::array<MillenniumAmigaFirstTraceExecution,8> decryptions{};
    std::uint32_t resulting_d0=0, resulting_d1=0;
    std::uint32_t resulting_a0=0, resulting_a1=0, resulting_a2=0;
    std::uint16_t resulting_status_register=0;
    std::uint32_t pending_instruction_address=0;
    std::uint32_t pending_destination_address=0;
    std::uint8_t pending_value=0;
};
// Externally observed MC68000 group-0 bus-error frame.  The effective address
// is reduced to the processor's 24-bit physical bus before this frame exists;
// Eon neither performs the failed cycle nor synthesizes its exception.
struct MillenniumAmigaBusErrorObservation {
    std::uint32_t handler_entry_address=0;
    std::uint32_t exception_frame_address=0;
    std::uint16_t saved_status_register=0;
    std::uint32_t saved_program_counter=0;
    std::uint16_t instruction_register=0;
    std::uint32_t fault_address=0;
    std::uint16_t special_status_word=0;
};
struct MillenniumAmigaBusErrorPrefixExecution {
    std::uint32_t exception_frame_address=0;
    std::uint32_t logical_address=0, physical_address=0;
    std::uint32_t handler_jump_target=0;
    std::uint32_t saved_a1_address=0, saved_a1_value=0;
    std::uint32_t resulting_a0=0, resulting_a1=0;
    std::uint32_t pending_instruction_address=0, pending_destination_address=0;
    std::uint16_t pending_value=0;
};
struct MillenniumAmigaCustomChipExecBaseObservation {
    std::uint32_t instruction_address=0;
    std::uint32_t custom_chip_base=0;
    std::uint16_t register_offset=0;
    std::uint16_t value=0;
    std::uint32_t exec_base_source_address=0;
    std::uint32_t exec_base_value=0;
};
struct MillenniumAmigaCustomChipExecPrefixExecution {
    MillenniumAmigaBootstrapCustomChipEffect custom_chip_effect;
    std::uint32_t saved_d0_address=0, saved_d0_value=0;
    std::uint32_t resulting_stack_pointer=0, resulting_a6=0;
    std::uint32_t exec_base_source_address=0;
    std::uint32_t pending_call_address=0;
    std::int16_t pending_exec_vector=0;
    std::uint32_t pending_vector_address=0;
};
struct MillenniumAmigaExecTransitionObservation {
    std::uint32_t exec_base_source_address=0, exec_base_value=0;
    std::uint32_t first_call_address=0, first_return_address=0, first_result_d0=0;
    std::int16_t first_vector=0; std::uint16_t first_result_sr=0;
    std::uint32_t second_call_address=0, second_return_address=0, second_result_d0=0;
    std::int16_t second_vector=0; std::uint16_t second_result_sr=0;
    std::uint32_t second_result_a7=0;
};
struct MillenniumAmigaExecTransitionExecution {
    MillenniumAmigaExecTransitionObservation observed;
    std::uint32_t user_stack_argument=0, saved_a1_address=0, saved_a1_value=0;
    std::uint32_t resulting_d0=0; std::uint16_t resulting_sr=0;
    std::uint32_t pending_call_address=0, pending_call_target=0;
};
struct MillenniumAmigaOpenGraphicsObservation {
    std::uint32_t setup_call_address=0, setup_call_target=0;
    std::uint32_t exec_base_source_address=0, exec_base_value=0;
    std::uint32_t exec_call_address=0; std::int16_t exec_vector=0;
    std::uint32_t exec_return_address=0, result_d0=0;
    std::uint16_t result_sr=0; std::uint32_t result_a7=0;
};
struct MillenniumAmigaOpenGraphicsExecution {
    MillenniumAmigaOpenGraphicsObservation observed;
    std::uint32_t library_name_address=0, requested_version=0;
    std::uint32_t graphics_base_address=0, graphics_base_value=0;
    std::uint32_t open_count_address=0; std::uint16_t open_count_value=0;
    std::uint32_t allocation_flags=0, allocation_size=0;
    std::uint32_t pending_call_address=0; std::int16_t pending_exec_vector=0;
    std::uint32_t pending_vector_address=0;
};
struct MillenniumAmigaAllocationObservation {
    std::uint32_t exec_base_source_address=0, exec_base_value=0;
    std::uint32_t call_address=0; std::int16_t vector=0;
    std::uint32_t return_address=0, result_d0=0;
    std::uint16_t result_sr=0; std::uint32_t result_a7=0;
    std::uint32_t allocated_size=0; bool cleared=false;
};
struct MillenniumAmigaAllocationConsumerExecution {
    MillenniumAmigaAllocationObservation observed;
    std::uint32_t allocation_begin=0, allocation_end_exclusive=0;
    std::uint32_t primary_pointer_address=0, secondary_pointer_address=0;
    std::uint32_t graphics_request_address=0;
    std::uint32_t pending_call_address=0; std::int16_t pending_graphics_vector=0;
    std::uint32_t pending_vector_address=0;
};
struct MillenniumAmigaGraphicsServiceReturn {
    std::uint32_t call_address=0; std::int16_t vector=0;
    std::uint32_t return_address=0, result_d0=0;
    std::uint16_t result_sr=0; std::uint32_t result_a7=0;
};
struct MillenniumAmigaGraphicsInitializationObservation {
    std::uint32_t graphics_base_address=0, graphics_base_value=0;
    std::array<MillenniumAmigaGraphicsServiceReturn,3> returns{};
};
struct MillenniumAmigaGraphicsInitializationEffect {
    std::uint32_t address=0, value=0; std::uint8_t width=0;
};
struct MillenniumAmigaGraphicsInitializationExecution {
    MillenniumAmigaGraphicsInitializationObservation observed;
    std::vector<MillenniumAmigaGraphicsInitializationEffect> effects;
    std::uint32_t allocation_begin=0, allocation_end_exclusive=0;
    std::array<std::uint32_t,4> plane_addresses{};
    std::uint32_t pending_request_address=0, pending_call_address=0;
    std::int16_t pending_graphics_vector=0; std::uint32_t pending_vector_address=0;
};
struct MillenniumAmigaViewServiceObservation {
    std::uint32_t graphics_base_address=0, graphics_base_value=0;
    std::array<MillenniumAmigaGraphicsServiceReturn,4> returns{};
};
struct MillenniumAmigaViewServiceExecution {
    MillenniumAmigaViewServiceObservation observed;
    std::uint32_t viewport_address=0, bitmap_address=0;
    std::uint32_t saved_stack_address=0, saved_stack_value=0;
    std::uint32_t allocation_begin=0, allocation_size=0;
    std::uint32_t setup_flag_address=0; std::uint16_t setup_flag_value=0;
    MillenniumAmigaBootstrapCustomChipEffect pending_custom_effect;
};

// This captures an already-proven custom-chip transaction as a typed original
// effect. It does not issue a host hardware write.
struct MillenniumAmigaInterruptControlObservation {
    MillenniumAmigaBootstrapCustomChipEffect effect;
};
struct MillenniumAmigaInterruptControlExecution {
    std::array<MillenniumAmigaBootstrapCustomChipEffect, 2> effects{};
    std::uint32_t next_call_address = 0;
    std::uint32_t next_call_target = 0;
};

// A fresh read at $41d74 of the longword at $4. Earlier ExecBase
// observations do not establish this read. The setup stops before the
// $41d78 library call and supplies no service result.
struct MillenniumAmigaViewportExecBaseObservation {
    std::uint32_t instruction_address = 0;
    std::uint32_t source_address = 0;
    std::uint32_t exec_base = 0;
};

// Manual recompilation of the exact, direct Defjam bootstrap relocator at
// $70000..$70041. The original DBRA reads one byte beyond the authenticated
// $400-byte load. That byte remains an explicit observation boundary.
class MillenniumAmigaBootstrapRelocatorSession {
public:
    explicit MillenniumAmigaBootstrapRelocatorSession(
        std::span<const std::uint8_t> disk_image);

    [[nodiscard]] MillenniumAmigaBootstrapRelocatorState state() const { return state_; }
    [[nodiscard]] MillenniumAmigaBootstrapRelocatorBoundary boundary() const;
    [[nodiscard]] const std::vector<MillenniumAmigaBootstrapRelocationByteEffect>&
    copy_effects() const { return copy_effects_; }
    [[nodiscard]] const MillenniumAmigaBootstrapCustomChipEffect&
    custom_chip_effect() const { return custom_chip_effect_; }
    [[nodiscard]] std::uint32_t final_a3() const { return final_a3_; }
    [[nodiscard]] std::uint32_t final_a5() const { return final_a5_; }
    [[nodiscard]] std::uint32_t final_d1() const { return final_d1_; }
    [[nodiscard]] std::span<const std::uint8_t> first_stage_bytes() const {
        return first_stage_bytes_;
    }
    [[nodiscard]] const std::string& first_stage_sha256() const {
        return first_stage_sha256_;
    }

    void observe_overread_byte(std::uint32_t instruction_address,
        std::uint32_t source_address, std::uint8_t value);
    // The last copied byte is outside the boot I/O request. Advance the
    // address registers without asserting a value for its destination.
    void advance_unknown_overread();
    void observe_terminal_jump(std::uint32_t instruction_address,
        std::uint32_t target_address);
    void observe_setup_call_return(std::uint32_t instruction_address,
        std::uint32_t target_address);
    [[nodiscard]] MillenniumAmigaBootSetupPrefix execute_boot_setup_prefix(
        std::uint32_t request, bool owned_request);
    [[nodiscard]] MillenniumAmigaBootMotorReturn execute_boot_motor_return(
        const MillenniumAmigaBootSetupPrefix& prefix, bool request_fields_owned,
        bool virtual_trackdisk_open);
    [[nodiscard]] MillenniumAmigaBootReadPlan execute_boot_read(
        const MillenniumAmigaBootMotorReturn& motor, std::uint32_t request_generation,
        std::uint32_t mounted_generation, bool request_owned, bool destination_unowned);
    [[nodiscard]] const std::optional<MillenniumAmigaBootReadPlan>& boot_read_plan() const {
        return boot_read_plan_;
    }
    [[nodiscard]] std::span<const std::uint8_t> boot_block_bytes() const {
        return boot_block_bytes_;
    }
    [[nodiscard]] MillenniumAmigaBootMotorOff execute_boot_motor_off(
        const MillenniumAmigaBootReadPlan&, std::uint32_t mounted_generation,
        bool request_owned, bool transfer_complete, bool virtual_motor_on);
    [[nodiscard]] MillenniumAmigaBootStackTransfer execute_boot_stack_transfer(
        const MillenniumAmigaBootMotorOff&, std::uint32_t initial_sp,
        bool stack_unowned, bool request_owned);
    [[nodiscard]] MillenniumAmigaBootStageSnapshot execute_boot_stage_snapshot(
        const MillenniumAmigaBootStageEntry&, bool owned_return_slot);
    [[nodiscard]] MillenniumAmigaBootVectorInstall execute_boot_vector_install(
        std::optional<std::uint32_t> old_vector, bool owned_stack_slot);
    [[nodiscard]] MillenniumAmigaBootIllegalHandler execute_boot_illegal_handler(
        const std::array<std::optional<std::uint32_t>,8>& words,
        std::uint32_t supervisor_sp, bool frame_unowned);
    void observe_first_read_return(std::uint32_t instruction_address,
        std::uint32_t target_address, std::uint8_t io_error);
    [[nodiscard]] MillenniumAmigaFirstStageEntryExecution
    execute_first_stage_entry(const MillenniumAmigaFirstStageRegisterObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaFirstStageEntryExecution>&
    first_stage_entry_execution() const { return first_stage_entry_execution_; }
    [[nodiscard]] MillenniumAmigaFirstStageIllegalExecution
    execute_first_stage_illegal_handler(const MillenniumAmigaFirstStageIllegalObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaFirstStageIllegalExecution>&
    first_stage_illegal_execution() const { return first_stage_illegal_execution_; }
    [[nodiscard]] MillenniumAmigaSecondIllegalExecution
    execute_second_illegal_handler(const MillenniumAmigaSecondIllegalObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaSecondIllegalExecution>&
    second_illegal_execution() const { return second_illegal_execution_; }
    [[nodiscard]] MillenniumAmigaFirstTraceExecution
    execute_first_trace_handler(const MillenniumAmigaFirstTraceObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaFirstTraceExecution>&
    first_trace_execution() const { return first_trace_execution_; }
    [[nodiscard]] MillenniumAmigaTraceBranchChainExecution
    execute_trace_branch_chain(const MillenniumAmigaTraceBranchChainObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaTraceBranchChainExecution>&
    trace_branch_chain_execution() const { return trace_branch_chain_execution_; }
    [[nodiscard]] MillenniumAmigaTraceRegisterPrefixExecution
    execute_trace_register_prefix(const MillenniumAmigaTraceRegisterPrefixObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaTraceRegisterPrefixExecution>&
    trace_register_prefix_execution() const { return trace_register_prefix_execution_; }
    [[nodiscard]] MillenniumAmigaBusErrorPrefixExecution
    execute_bus_error_prefix(const MillenniumAmigaBusErrorObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaBusErrorPrefixExecution>&
    bus_error_prefix_execution() const { return bus_error_prefix_execution_; }
    [[nodiscard]] MillenniumAmigaCustomChipExecPrefixExecution
    execute_custom_chip_exec_prefix(const MillenniumAmigaCustomChipExecBaseObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaCustomChipExecPrefixExecution>&
    custom_chip_exec_prefix_execution() const { return custom_chip_exec_prefix_execution_; }
    [[nodiscard]] MillenniumAmigaExecTransitionExecution execute_exec_transition(const MillenniumAmigaExecTransitionObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaExecTransitionExecution>& exec_transition_execution() const { return exec_transition_execution_; }
    [[nodiscard]] MillenniumAmigaOpenGraphicsExecution execute_open_graphics(const MillenniumAmigaOpenGraphicsObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaOpenGraphicsExecution>& open_graphics_execution() const { return open_graphics_execution_; }
    [[nodiscard]] MillenniumAmigaAllocationConsumerExecution execute_allocation_consumer(const MillenniumAmigaAllocationObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaAllocationConsumerExecution>& allocation_consumer_execution() const { return allocation_consumer_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsInitializationExecution execute_graphics_initialization(const MillenniumAmigaGraphicsInitializationObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaGraphicsInitializationExecution>& graphics_initialization_execution() const { return graphics_initialization_execution_; }
    [[nodiscard]] MillenniumAmigaViewServiceExecution execute_view_services(const MillenniumAmigaViewServiceObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaViewServiceExecution>& view_service_execution() const { return view_service_execution_; }
    [[nodiscard]] MillenniumAmigaInterruptControlExecution execute_interrupt_control(
        const MillenniumAmigaInterruptControlObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaInterruptControlExecution>&
    interrupt_control_execution() const { return interrupt_control_execution_; }
    [[nodiscard]] MillenniumAmigaViewportSetupPrefix execute_viewport_setup(
        const MillenniumAmigaViewportExecBaseObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaViewportSetupPrefix>&
    viewport_setup_execution() const { return viewport_setup_execution_; }
    [[nodiscard]] MillenniumAmigaViewportReturnPrefix execute_viewport_return(
        const MillenniumAmigaViewportReturnObservation&);
    [[nodiscard]] const std::optional<MillenniumAmigaViewportReturnPrefix>&
    viewport_return_execution() const { return viewport_return_execution_; }
    [[nodiscard]] MillenniumAmigaViewportIoPrefix execute_viewport_io_prefix(std::uint32_t exec_base);
    [[nodiscard]] MillenniumAmigaViewportIoPrefix accept_viewport_color(
        const MillenniumAmigaViewportColorIntent&);
    [[nodiscard]] const auto& viewport_io_execution() const { return viewport_io_execution_; }
    [[nodiscard]] const auto& viewport_color_state() const { return viewport_color_state_; }
    [[nodiscard]] MillenniumAmigaViewportIoReturnPrefix execute_viewport_io_return(
        const MillenniumAmigaViewportIoReturnObservation&);
    [[nodiscard]] const auto& viewport_io_return_execution() const { return viewport_io_return_execution_; }
    [[nodiscard]] MillenniumAmigaNextCallPrefix execute_next_call(const MillenniumAmigaNextCallObservation&);
    [[nodiscard]] const auto& next_call_execution() const { return next_call_execution_; }
    [[nodiscard]] MillenniumAmigaNextCalleePrefix execute_next_callee(std::uint32_t entry);
    [[nodiscard]] const auto& next_callee_execution() const { return next_callee_execution_; }
    [[nodiscard]] MillenniumAmigaNestedCallPrefix execute_nested_call(
        std::uint32_t entry, std::uint32_t sp, std::uint32_t a3);
    [[nodiscard]] const auto& nested_call_execution() const { return nested_call_execution_; }
    [[nodiscard]] MillenniumAmigaNestedInitPrefix execute_nested_init(std::uint32_t entry);
    [[nodiscard]] const auto& nested_init_execution() const { return nested_init_execution_; }
    [[nodiscard]] MillenniumAmigaAudioInitPrefix execute_audio_init(std::uint32_t entry, std::uint32_t return_address);
    [[nodiscard]] const auto& audio_init_execution() const { return audio_init_execution_; }
    [[nodiscard]] MillenniumAmigaNestedReturnPrefix execute_nested_return(
        std::uint32_t entry, std::uint32_t inner_return, std::uint32_t a3, std::uint32_t outer_return);
    [[nodiscard]] const auto& nested_return_execution() const { return nested_return_execution_; }
    [[nodiscard]] MillenniumAmigaTableGatePrefix execute_table_gate(std::uint32_t entry, std::uint8_t flag);
    [[nodiscard]] const auto& table_gate_execution() const { return table_gate_execution_; }
    [[nodiscard]] MillenniumAmigaTableRowPrefix execute_table_row(std::uint32_t entry);
    [[nodiscard]] const auto& table_row_execution() const { return table_row_execution_; }
    [[nodiscard]] MillenniumAmigaTableLoopPrefix execute_table_loop(std::uint32_t entry);
    [[nodiscard]] const auto& table_loop_execution() const { return table_loop_execution_; }
    [[nodiscard]] MillenniumAmigaTableFinishPrefix execute_table_finish(std::uint32_t entry);
    [[nodiscard]] const auto& table_finish_execution() const { return table_finish_execution_; }
    [[nodiscard]] MillenniumAmigaTableReturnPrefix execute_table_return(std::uint32_t entry, std::uint32_t ret);
    [[nodiscard]] const auto& table_return_execution() const { return table_return_execution_; }
    [[nodiscard]] MillenniumAmigaDisplaySelectPrefix execute_display_select(
        std::uint32_t entry, std::uint8_t mode, std::uint8_t width, std::uint8_t setting);
    [[nodiscard]] const auto& display_select_execution() const { return display_select_execution_; }
    [[nodiscard]] MillenniumAmigaDisplayInitPrefix execute_display_init(std::uint32_t entry);
    [[nodiscard]] const auto& display_init_execution() const { return display_init_execution_; }
    [[nodiscard]] MillenniumAmigaDisplayPointerPrefix execute_display_pointer(std::uint32_t entry, std::uint16_t source);
    [[nodiscard]] const auto& display_pointer_execution() const { return display_pointer_execution_; }
    [[nodiscard]] MillenniumAmigaDisplayModePrefix execute_display_mode(std::uint32_t entry);
    [[nodiscard]] const auto& display_mode_execution() const { return display_mode_execution_; }
    [[nodiscard]] MillenniumAmigaDisplayRowPrefix execute_display_row(std::uint32_t entry, std::uint16_t word);
    [[nodiscard]] const auto& display_row_execution() const { return display_row_execution_; }
    [[nodiscard]] MillenniumAmigaDisplayLoopPrefix execute_display_loop(
        std::uint32_t entry, std::span<const std::uint16_t> words);
    [[nodiscard]] const auto& display_loop_execution() const { return display_loop_execution_; }
    [[nodiscard]] MillenniumAmigaDisplayFinishPrefix execute_display_finish(std::uint32_t entry, std::uint32_t ret);
    [[nodiscard]] const auto& display_finish_execution() const { return display_finish_execution_; }
    [[nodiscard]] MillenniumAmigaDisplayReturnPrefix execute_display_return(
        std::uint32_t entry, std::uint32_t inner, std::uint32_t outer,
        const std::array<std::uint32_t, 12>& registers);
    [[nodiscard]] const auto& display_return_execution() const { return display_return_execution_; }
    [[nodiscard]] MillenniumAmigaInterruptServerPrefix execute_interrupt_server(std::uint32_t entry, std::uint32_t exec_base);
    [[nodiscard]] const auto& interrupt_server_execution() const { return interrupt_server_execution_; }
    [[nodiscard]] MillenniumAmigaInterruptReturnPrefix execute_interrupt_return(std::uint32_t a5);
    [[nodiscard]] const auto& interrupt_return_execution() const { return interrupt_return_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackPrefix execute_graphics_unpack();
    [[nodiscard]] const auto& graphics_unpack_execution() const { return graphics_unpack_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackPackets execute_graphics_unpack_packets(
        std::uint32_t allocation_begin, std::uint32_t allocation_end_exclusive);
    [[nodiscard]] const auto& graphics_unpack_packets_execution() const { return graphics_unpack_packets_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackNextPackets execute_graphics_unpack_next_packets();
    [[nodiscard]] const auto& graphics_unpack_next_packets_execution() const { return graphics_unpack_next_packets_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackWordPackets execute_graphics_unpack_word_packets();
    [[nodiscard]] const auto& graphics_unpack_word_packets_execution() const { return graphics_unpack_word_packets_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackRowPacket execute_graphics_unpack_row_packet();
    [[nodiscard]] const auto& graphics_unpack_row_packet_execution() const { return graphics_unpack_row_packet_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackLiteralPacket execute_graphics_unpack_literal_packet();
    [[nodiscard]] const auto& graphics_unpack_literal_packet_execution() const { return graphics_unpack_literal_packet_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackSecondRowPacket execute_graphics_unpack_second_row_packet();
    [[nodiscard]] const auto& graphics_unpack_second_row_packet_execution() const { return graphics_unpack_second_row_packet_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackThirdRowPackets execute_graphics_unpack_third_row_packets();
    [[nodiscard]] const auto& graphics_unpack_third_row_packets_execution() const { return graphics_unpack_third_row_packets_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackFourthRowPackets execute_graphics_unpack_fourth_row_packets();
    [[nodiscard]] const auto& graphics_unpack_fourth_row_packets_execution() const { return graphics_unpack_fourth_row_packets_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackFifthSixthRows execute_graphics_unpack_fifth_sixth_rows();
    [[nodiscard]] const auto& graphics_unpack_fifth_sixth_rows_execution() const { return graphics_unpack_fifth_sixth_rows_execution_; }
    [[nodiscard]] MillenniumAmigaGraphicsUnpackLongRepeat execute_graphics_unpack_long_repeat();
    [[nodiscard]] const auto& graphics_unpack_long_repeat_execution() const { return graphics_unpack_long_repeat_execution_; }
    [[nodiscard]] MillenniumAmigaFullUnpack execute_graphics_unpack_full(std::span<const std::uint8_t> owned_prefix);
    [[nodiscard]] const auto& graphics_unpack_full_execution() const { return graphics_unpack_full_execution_; }
    [[nodiscard]] MillenniumAmigaPaletteTransitionPrefix execute_palette_transition(
        std::uint32_t entry_sp,std::uint32_t stack_return,std::uint32_t graphics_base);
    [[nodiscard]] const auto& palette_transition_execution() const { return palette_transition_execution_; }
    [[nodiscard]] MillenniumAmigaPaletteServiceReturn execute_palette_service_return(
        std::span<const std::uint8_t> working,std::span<const std::uint16_t> palette,
        bool eon_service_returned);
    [[nodiscard]] const auto& palette_service_return_execution() const { return palette_service_return_execution_; }
    [[nodiscard]] MillenniumAmigaPaletteFinalCall execute_palette_final_call(
        std::span<const std::uint8_t> working,std::span<const std::uint16_t> palette,
        bool eon_service_returned);
    [[nodiscard]] const auto& palette_final_call_execution() const { return palette_final_call_execution_; }
    [[nodiscard]] MillenniumAmigaPaletteWaitInterrupt execute_palette_wait_interrupt(
        std::uint32_t counter,bool eon_interrupt_delivered);
    [[nodiscard]] const auto& palette_wait_interrupt_execution() const { return palette_wait_interrupt_execution_; }
    [[nodiscard]] MillenniumAmigaPaletteInterruptDisplayPrefix execute_palette_interrupt_display(
        std::uint8_t enabled,std::uint8_t divider,std::uint8_t countdown,std::uint8_t increment,
        std::uint8_t accumulator,std::uint8_t animation_setting);
    [[nodiscard]] MillenniumAmigaPaletteChannelPrefix execute_palette_channel_prefix(
        std::uint8_t animation_setting,std::uint32_t channel_data,std::uint32_t channel_state);
    [[nodiscard]] MillenniumAmigaPaletteBusyPrefix execute_palette_busy_prefix(
        std::uint8_t busy,std::uint16_t count);
    [[nodiscard]] MillenniumAmigaPaletteCommandPrefix execute_palette_command_prefix(
        std::uint32_t source,std::uint8_t command);
    [[nodiscard]] MillenniumAmigaPaletteControlPrefix execute_palette_control_prefix(std::uint8_t command);
    [[nodiscard]] MillenniumAmigaPaletteNextCommand execute_palette_next_command(
        std::uint32_t source,std::uint8_t command);
    [[nodiscard]] MillenniumAmigaPaletteControlChain execute_palette_control_chain(
        std::uint32_t source,std::span<const std::uint8_t> commands,std::uint16_t mode);
    [[nodiscard]] MillenniumAmigaPaletteDispatchPrefix execute_palette_dispatch_prefix(
        std::uint32_t source_after,std::uint16_t period,std::uint32_t fallback);
    [[nodiscard]] MillenniumAmigaPaletteChannelAdvance execute_palette_channel_advance(
        std::uint8_t busy,std::uint32_t fallback);
    [[nodiscard]] MillenniumAmigaPaletteChannelPrefix execute_palette_second_channel_setup(
        std::uint32_t channel_data,std::uint32_t channel_state);
    [[nodiscard]] MillenniumAmigaPaletteSecondCommands execute_palette_second_commands(
        std::uint32_t source,std::uint8_t busy,std::uint16_t count,std::span<const std::uint8_t> commands);
    [[nodiscard]] MillenniumAmigaPaletteSecondDispatch execute_palette_second_dispatch(
        std::uint32_t source,std::span<const std::uint8_t> commands,std::uint16_t mode);
    [[nodiscard]] MillenniumAmigaPalettePositiveCommand execute_palette_positive_command(
        std::uint8_t command,std::uint8_t offset,std::uint8_t channel_offset);
    [[nodiscard]] MillenniumAmigaPalettePointerLoad execute_palette_pointer_load(std::uint32_t pointer);
    void complete_palette_sample_prefix();

private:
    MillenniumAmigaBootstrapRelocatorState state_ =
        MillenniumAmigaBootstrapRelocatorState::awaiting_overread_byte;
    MillenniumAmigaBootstrapCustomChipEffect custom_chip_effect_;
    std::vector<MillenniumAmigaBootstrapRelocationByteEffect> copy_effects_;
    std::optional<MillenniumAmigaBootReadPlan> boot_read_plan_;
    std::optional<MillenniumAmigaBootStageSnapshot> boot_stage_snapshot_;
    std::optional<MillenniumAmigaBootVectorInstall> boot_vector_install_;
    std::vector<std::uint8_t> boot_block_bytes_;
    std::uint32_t final_a3_ = 0;
    std::uint32_t final_a5_ = 0;
    std::uint32_t final_d1_ = 0;
    std::vector<std::uint8_t> first_stage_bytes_;
    std::string first_stage_sha256_;
    std::optional<MillenniumAmigaFirstStageEntryExecution> first_stage_entry_execution_;
    std::optional<MillenniumAmigaFirstStageIllegalExecution> first_stage_illegal_execution_;
    std::optional<MillenniumAmigaSecondIllegalExecution> second_illegal_execution_;
    std::optional<MillenniumAmigaFirstTraceExecution> first_trace_execution_;
    std::optional<MillenniumAmigaTraceBranchChainExecution> trace_branch_chain_execution_;
    std::optional<MillenniumAmigaTraceRegisterPrefixExecution> trace_register_prefix_execution_;
    std::optional<MillenniumAmigaBusErrorPrefixExecution> bus_error_prefix_execution_;
    std::optional<MillenniumAmigaCustomChipExecPrefixExecution> custom_chip_exec_prefix_execution_;
    std::optional<MillenniumAmigaExecTransitionExecution> exec_transition_execution_;
    std::optional<MillenniumAmigaOpenGraphicsExecution> open_graphics_execution_;
    std::optional<MillenniumAmigaAllocationConsumerExecution> allocation_consumer_execution_;
    std::optional<MillenniumAmigaGraphicsInitializationExecution> graphics_initialization_execution_;
    std::optional<MillenniumAmigaViewServiceExecution> view_service_execution_;
    std::optional<MillenniumAmigaInterruptControlExecution> interrupt_control_execution_;
    std::optional<MillenniumAmigaViewportSetupPrefix> viewport_setup_execution_;
    std::optional<MillenniumAmigaViewportReturnPrefix> viewport_return_execution_;
    std::optional<MillenniumAmigaViewportIoPrefix> viewport_io_execution_;
    MillenniumAmigaViewportColorState viewport_color_state_;
    std::optional<MillenniumAmigaViewportIoReturnPrefix> viewport_io_return_execution_;
    std::optional<MillenniumAmigaNextCallPrefix> next_call_execution_;
    std::optional<MillenniumAmigaNextCalleePrefix> next_callee_execution_;
    std::optional<MillenniumAmigaNestedCallPrefix> nested_call_execution_;
    std::optional<MillenniumAmigaNestedInitPrefix> nested_init_execution_;
    std::optional<MillenniumAmigaAudioInitPrefix> audio_init_execution_;
    std::optional<MillenniumAmigaNestedReturnPrefix> nested_return_execution_;
    std::optional<MillenniumAmigaTableGatePrefix> table_gate_execution_;
    std::optional<MillenniumAmigaTableRowPrefix> table_row_execution_;
    std::optional<MillenniumAmigaTableLoopPrefix> table_loop_execution_;
    std::optional<MillenniumAmigaTableFinishPrefix> table_finish_execution_;
    std::optional<MillenniumAmigaTableReturnPrefix> table_return_execution_;
    std::optional<MillenniumAmigaDisplaySelectPrefix> display_select_execution_;
    std::optional<MillenniumAmigaDisplayInitPrefix> display_init_execution_;
    std::optional<MillenniumAmigaDisplayPointerPrefix> display_pointer_execution_;
    std::optional<MillenniumAmigaDisplayModePrefix> display_mode_execution_;
    std::optional<MillenniumAmigaDisplayRowPrefix> display_row_execution_;
    std::optional<MillenniumAmigaDisplayLoopPrefix> display_loop_execution_;
    std::optional<MillenniumAmigaDisplayFinishPrefix> display_finish_execution_;
    std::optional<MillenniumAmigaDisplayReturnPrefix> display_return_execution_;
    std::optional<MillenniumAmigaInterruptServerPrefix> interrupt_server_execution_;
    std::optional<MillenniumAmigaInterruptReturnPrefix> interrupt_return_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackPrefix> graphics_unpack_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackPackets> graphics_unpack_packets_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackNextPackets> graphics_unpack_next_packets_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackWordPackets> graphics_unpack_word_packets_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackRowPacket> graphics_unpack_row_packet_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackLiteralPacket> graphics_unpack_literal_packet_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackSecondRowPacket> graphics_unpack_second_row_packet_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackThirdRowPackets> graphics_unpack_third_row_packets_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackFourthRowPackets> graphics_unpack_fourth_row_packets_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackFifthSixthRows> graphics_unpack_fifth_sixth_rows_execution_;
    std::optional<MillenniumAmigaGraphicsUnpackLongRepeat> graphics_unpack_long_repeat_execution_;
    std::optional<MillenniumAmigaFullUnpack> graphics_unpack_full_execution_;
    std::optional<MillenniumAmigaPaletteTransitionPrefix> palette_transition_execution_;
    std::optional<MillenniumAmigaPaletteServiceReturn> palette_service_return_execution_;
    std::optional<MillenniumAmigaPaletteFinalCall> palette_final_call_execution_;
    std::optional<MillenniumAmigaPaletteWaitInterrupt> palette_wait_interrupt_execution_;
};

} // namespace eon

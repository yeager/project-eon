#include "engine/millennium_amiga_bootstrap_relocator_session.hpp"

#include "data/amiga_adf.hpp"
#include "data/millennium_amiga_loader.hpp"
#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

MillenniumAmigaBootstrapRelocatorSession::MillenniumAmigaBootstrapRelocatorSession(
    const std::span<const std::uint8_t> disk_image) {
    constexpr auto disk_sha =
        "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c";
    constexpr auto bootstrap_sha =
        "c31e59f83d6825a2da7a6fd5e3297a322993b0483105794fca449d97d3861e06";
    if (disk_image.size() != AmigaAdf::standard_size
        || to_hex(sha256(disk_image)) != disk_sha
        || to_hex(sha256(disk_image.subspan(0x400, 0x400))) != bootstrap_sha) {
        throw std::runtime_error("Unsupported Millennium Amiga bootstrap relocator media");
    }
    const AmigaAdf disk(std::vector<std::uint8_t>(disk_image.begin(), disk_image.end()));
    boot_block_bytes_.assign(disk_image.begin()+0x400,disk_image.begin()+0x800);
    const auto plan = parse_millennium_amiga_load_plan(disk);
    const auto boundary = parse_millennium_amiga_bootstrap_relocation_boundary(disk, plan);
    if (boundary.copy_source_address != 0x70032
        || boundary.copy_destination_address != 0x66032
        || boundary.copy_byte_count != 0x3cf
        || boundary.copy_source_end_inclusive != 0x70400
        || boundary.relocated_continuation_address != 0x6629e) {
        throw std::runtime_error("Unsupported Millennium Amiga bootstrap relocation contract");
    }
    constexpr std::size_t first_stage_disk_offset = 0x6e000;
    constexpr std::size_t first_stage_byte_count = 0x24200;
    constexpr auto first_stage_sha =
        "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c";
    const auto first_stage = disk_image.subspan(first_stage_disk_offset,
        first_stage_byte_count);
    first_stage_sha256_ = to_hex(sha256(first_stage));
    if (first_stage_sha256_ != first_stage_sha
        || first_stage[0] != 0x60 || first_stage[1] != 0x00
        || first_stage[2] != 0x00 || first_stage[3] != 0xba) {
        throw std::runtime_error("Unsupported Millennium Amiga opaque first stage");
    }
    first_stage_bytes_.assign(first_stage.begin(), first_stage.end());

    custom_chip_effect_ = {0x70000, 0xdff104, 0x0024};
    copy_effects_.reserve(boundary.copy_byte_count);
    // $70032..$703ff is entirely inside the exact disk +$400 load. The final
    // $70400 byte is intentionally not read from the following disk byte.
    for (std::uint32_t i = 0; i < boundary.copy_byte_count - 1; ++i) {
        copy_effects_.push_back({0x70036, boundary.copy_source_address + i,
            boundary.copy_destination_address + i,
            disk_image[0x432 + i]});
    }
    final_a3_ = 0x66400;
    final_a5_ = 0x70400;
    final_d1_ = 0;
}

MillenniumAmigaBootstrapRelocatorBoundary
MillenniumAmigaBootstrapRelocatorSession::boundary() const {
    switch (state_) {
    case MillenniumAmigaBootstrapRelocatorState::awaiting_overread_byte:
        return {0x70036, 0x70400, 0x66400};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_terminal_jump:
        return {0x7003c, 0, 0x6629e};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_setup_call_return:
        return {0x662b2, 0, 0x66128};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_boot_setup_exec_base:
        return {0x66142, 4, 0};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_boot_first_read_call:
        return {0x662ca, 0, 0x661da};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_boot_motor_off:
        return {0x6614c, 0, 0};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_boot_stack_pointer:
        return {0x662d2, 0x7ff00, 0};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_boot_vector_read:
        return {0x410ce, 0x10, 0};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_boot_illegal_exception:
        return {0x410de, 0x10, 0x410e0};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_boot_second_illegal_exception:
        return {0x410fc, 0x10, 0x41172};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_read_return:
        return {0x662cc, 0, 0x661da};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_opaque_first_stage:
        return {0x662e4, 0, 0x41000};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_illegal_exception:
        return {0x410de, 0x10, 0};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_second_first_stage_illegal_exception:
        return {0x410fc, 0x10, 0};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_trace_exception:
        return {trace_branch_chain_execution_ ? 0x411d8U : 0x41110U, 0x24, 0x411ac};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_decrypted_instruction:
        return {0x41110, 0, 0};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_decrypted_memory_write:
        return {0x411ee,0,0xa183ec32};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_custom_chip_write:
        return {0x42504,0,0xdff180};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_exec_service:
        return {0x4251a,4,custom_chip_exec_prefix_execution_->pending_vector_address};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_setup_call:
        return {0x4252e,0,0x415ea};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_graphics_allocation:
        return {0x4164a,4,open_graphics_execution_->pending_vector_address};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_graphics_init:
        return {0x41666,0x41844,allocation_consumer_execution_->pending_vector_address};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_view_init:
        return {0x41780,0x41844,graphics_initialization_execution_->pending_vector_address};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_interrupt_control:
        return {0x42546,0,view_service_execution_->pending_custom_effect.address};
    case MillenniumAmigaBootstrapRelocatorState::observed_first_stage_interrupt_control:
        return {0x42552,0,0x41d4a};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_viewport_exec_service:
        return {0x41d78,4,viewport_setup_execution_->a6-0x1bc};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_viewport_return_branch:
        return {viewport_return_execution_->next_address,0,
            viewport_return_execution_->pending_vector.value_or(0)};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_viewport_io:
        return {viewport_io_execution_->pending_call, 4,
            viewport_io_execution_->a6
                + static_cast<std::uint32_t>(static_cast<std::int32_t>(viewport_io_execution_->vector))};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_viewport_color:
        return {viewport_io_execution_->custom_instruction, 0, viewport_io_execution_->custom_address};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_viewport_io_returned:
        return {viewport_io_return_execution_->next_call, 0, viewport_io_return_execution_->next_target};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_next_callee:
        return {next_call_execution_->call_return, 4, next_call_execution_->pending_target};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_nested_callee:
        return {0x49450, 0, next_callee_execution_->target};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_nested_target:
        return {0x49428, 0, nested_call_execution_->target};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_nested_init_complete:
        return {nested_init_execution_->next_instruction, 0, nested_init_execution_->custom_address};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_audio_init_complete:
        return {audio_init_execution_->next_instruction, 0, audio_init_execution_->return_address};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_nested_return_complete:
        return {nested_return_execution_->next_call, 0, nested_return_execution_->next_target};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_table_gate_complete:
        return {table_gate_execution_->next_instruction, 0,
            table_gate_execution_->already_initialized ? 0x49458U : 0U};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_table_row_complete:
        return {table_row_execution_->next_instruction, 0, table_row_execution_->next_source};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_table_loop_complete:
        return {table_loop_execution_->next_instruction, 0, table_loop_execution_->final_source};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_table_finish_complete:
        return {table_finish_execution_->return_instruction, 0, table_finish_execution_->return_address};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_table_return_complete:
        return {table_return_execution_->next_instruction, 0, 0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_display_select_complete:
        return {display_select_execution_->next_instruction, 0, 0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_display_init_complete:
        return {display_init_execution_->next_instruction, 0, display_init_execution_->a0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_display_pointer_complete:
        return {display_pointer_execution_->next_instruction, 0, display_pointer_execution_->a0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_display_mode_complete:
        return {display_mode_execution_->next_instruction, 0, 0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_display_row_complete:
        return {display_row_execution_->next_instruction, 0, display_row_execution_->next_a1};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_display_loop_complete:
        return {display_loop_execution_->next_instruction, 0, 0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_display_finish_complete:
        return {display_finish_execution_->return_instruction, 0, display_finish_execution_->return_address};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_display_return_complete:
        return {display_return_execution_->next_instruction, 0, display_return_execution_->next_target};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_interrupt_server:
        return {interrupt_server_execution_->pending_call, 4, interrupt_server_execution_->vector_address};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_interrupt_return_complete:
        return {interrupt_return_execution_->next_call, 0, interrupt_return_execution_->next_target};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_complete:
        return {graphics_unpack_execution_->next_instruction, 0, graphics_unpack_execution_->a4};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_packets_complete:
        return {graphics_unpack_packets_execution_->next_instruction,
            graphics_unpack_packets_execution_->a5_after, graphics_unpack_packets_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_next_packets_complete:
        return {graphics_unpack_next_packets_execution_->next_instruction,
            graphics_unpack_next_packets_execution_->a5_after, graphics_unpack_next_packets_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_word_packets_complete:
        return {graphics_unpack_word_packets_execution_->next_instruction,
            graphics_unpack_word_packets_execution_->a5_after, graphics_unpack_word_packets_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_row_packet_complete:
        return {graphics_unpack_row_packet_execution_->next_instruction,
            graphics_unpack_row_packet_execution_->a5_after, graphics_unpack_row_packet_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_literal_packet_complete:
        return {graphics_unpack_literal_packet_execution_->next_instruction,
            graphics_unpack_literal_packet_execution_->a5_after, graphics_unpack_literal_packet_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_second_row_packet_complete:
        return {graphics_unpack_second_row_packet_execution_->next_instruction,
            graphics_unpack_second_row_packet_execution_->a5_after, graphics_unpack_second_row_packet_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_third_row_packets_complete:
        return {graphics_unpack_third_row_packets_execution_->next_instruction,
            graphics_unpack_third_row_packets_execution_->a5_after, graphics_unpack_third_row_packets_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_fourth_row_packets_complete:
        return {graphics_unpack_fourth_row_packets_execution_->next_instruction,
            graphics_unpack_fourth_row_packets_execution_->a5_after, graphics_unpack_fourth_row_packets_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_fifth_sixth_rows_complete:
        return {graphics_unpack_fifth_sixth_rows_execution_->next_instruction,
            graphics_unpack_fifth_sixth_rows_execution_->a5_after, graphics_unpack_fifth_sixth_rows_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_long_repeat_complete:
        return {graphics_unpack_long_repeat_execution_->next_instruction,
            graphics_unpack_long_repeat_execution_->a5_after, graphics_unpack_long_repeat_execution_->a4_after};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_full_complete:
        return {graphics_unpack_full_execution_->decoded.next_instruction,
            graphics_unpack_full_execution_->decoded.a5, graphics_unpack_full_execution_->decoded.a4};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_palette_service:
        return {palette_transition_execution_->call,palette_transition_execution_->a6-0xc0,
            palette_transition_execution_->return_address};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_second_palette_service:
        return {palette_service_return_execution_->call,palette_service_return_execution_->a6-0xc0,
            palette_service_return_execution_->return_address};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_final_palette_service:
        return {palette_final_call_execution_->call,palette_final_call_execution_->a6-0xc0,
            palette_final_call_execution_->return_address};
    case MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_palette_wait_interrupt_call:
        return {palette_wait_interrupt_execution_->pending_call,0x49416,0x41eec};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_interrupt_display_prefix_complete:
        return {0x4958a,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_channel_prefix_complete:
        return {0x495e0,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_busy_prefix_complete:
        return {0x4965e,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_command_prefix_complete:
        return {0x497f6,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_control_prefix_complete:
        return {0x49662,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_next_command_complete:
        return {0x497f6,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_control_chain_complete:
        return {0x498b8,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_dispatch_prefix_complete:
        return {0x498ce,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_channel_advance_complete:
        return {0x495b0,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_second_channel_setup_complete:
        return {0x495e0,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_second_commands_complete:
        return {0x49662,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_second_dispatch_complete:
        return {0x4966a,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_positive_command_complete:
        return {0x49676,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_pointer_load_complete:
        return {0x4967a,0,0};
    case MillenniumAmigaBootstrapRelocatorState::first_stage_palette_sample_prefix_complete:
        return {0x496dc,0,0};
    }
    throw std::runtime_error("Invalid Millennium Amiga bootstrap relocator state");
}

MillenniumAmigaGraphicsUnpackPrefix MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_interrupt_return_complete
        || !interrupt_return_execution_)
        throw std::runtime_error("Detached Millennium Amiga graphics unpack");
    const auto& caller = *interrupt_return_execution_;
    const auto prefix = millennium_amiga_graphics_unpack_prefix(first_stage_bytes_, caller.next_target,
        caller.a4, caller.a5, static_cast<std::uint16_t>(caller.d6_word),
        static_cast<std::uint16_t>(caller.d7));
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga graphics unpack");
    graphics_unpack_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_complete;
    return *prefix;
}

MillenniumAmigaPaletteServiceReturn
MillenniumAmigaBootstrapRelocatorSession::execute_palette_service_return(
    const std::span<const std::uint8_t> working,const std::span<const std::uint16_t> palette,
    const bool eon_service_returned) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_palette_service
        || !palette_transition_execution_)
        throw std::runtime_error("Detached Millennium Amiga palette service return");
    const auto next=millennium_amiga_palette_service_return(first_stage_bytes_,
        *palette_transition_execution_,working,palette,eon_service_returned);
    if (!next) throw std::runtime_error("Unsupported Millennium Amiga palette service return");
    palette_service_return_execution_=*next;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_second_palette_service;
    return *next;
}

MillenniumAmigaPaletteWaitInterrupt
MillenniumAmigaBootstrapRelocatorSession::execute_palette_wait_interrupt(
    const std::uint32_t counter,const bool eon_interrupt_delivered) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_final_palette_service
        || !palette_final_call_execution_)
        throw std::runtime_error("Detached Millennium Amiga palette wait interrupt");
    const auto wait=millennium_amiga_palette_wait_prefix(first_stage_bytes_,
        palette_final_call_execution_->return_address,0x42592,counter);
    if (!wait) throw std::runtime_error("Unsupported Millennium Amiga palette wait");
    const auto interrupt=millennium_amiga_palette_wait_interrupt(first_stage_bytes_,*wait,counter,
        eon_interrupt_delivered);
    if (!interrupt) throw std::runtime_error("Unsupported Millennium Amiga palette interrupt");
    palette_wait_interrupt_execution_=*interrupt;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_palette_wait_interrupt_call;
    return *interrupt;
}

MillenniumAmigaPalettePointerLoad
MillenniumAmigaBootstrapRelocatorSession::execute_palette_pointer_load(const std::uint32_t pointer) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_positive_command_complete)
        throw std::runtime_error("Detached Millennium Amiga palette pointer");
    const auto prefix=millennium_amiga_palette_pointer_load(first_stage_bytes_,0x49676,pointer);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga palette pointer");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_pointer_load_complete;
    return *prefix;
}

void MillenniumAmigaBootstrapRelocatorSession::complete_palette_sample_prefix() {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_pointer_load_complete)
        throw std::runtime_error("Detached Millennium Amiga sample prefix");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_sample_prefix_complete;
}

MillenniumAmigaPalettePositiveCommand
MillenniumAmigaBootstrapRelocatorSession::execute_palette_positive_command(
    const std::uint8_t command,const std::uint8_t offset,const std::uint8_t channel_offset) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_second_dispatch_complete)
        throw std::runtime_error("Detached Millennium Amiga positive palette command");
    const auto prefix=millennium_amiga_palette_positive_command(first_stage_bytes_,0x4966a,
        command,offset,channel_offset);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga positive palette command");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_positive_command_complete;
    return *prefix;
}

MillenniumAmigaPaletteSecondDispatch
MillenniumAmigaBootstrapRelocatorSession::execute_palette_second_dispatch(
    const std::uint32_t source,std::span<const std::uint8_t> commands,const std::uint16_t mode) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_second_commands_complete)
        throw std::runtime_error("Detached Millennium Amiga second palette dispatch");
    const auto prefix=millennium_amiga_palette_second_dispatch(first_stage_bytes_,0x49662,source,commands,mode);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga second palette dispatch");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_second_dispatch_complete;
    return *prefix;
}

MillenniumAmigaPaletteSecondCommands
MillenniumAmigaBootstrapRelocatorSession::execute_palette_second_commands(
    const std::uint32_t source,const std::uint8_t busy,const std::uint16_t count,
    std::span<const std::uint8_t> commands) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_second_channel_setup_complete)
        throw std::runtime_error("Detached Millennium Amiga second palette commands");
    const auto prefix=millennium_amiga_palette_second_commands(first_stage_bytes_,0x495e0,
        source,busy,count,commands);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga second palette commands");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_second_commands_complete;
    return *prefix;
}

MillenniumAmigaPaletteChannelPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_palette_second_channel_setup(
    const std::uint32_t channel_data,const std::uint32_t channel_state) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_channel_advance_complete)
        throw std::runtime_error("Detached Millennium Amiga palette channel setup");
    const auto prefix=millennium_amiga_palette_channel_setup(first_stage_bytes_,0x495b0,1,
        channel_data,channel_state);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga palette channel setup");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_second_channel_setup_complete;
    return *prefix;
}

MillenniumAmigaPaletteChannelAdvance
MillenniumAmigaBootstrapRelocatorSession::execute_palette_channel_advance(
    const std::uint8_t busy,const std::uint32_t fallback) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_dispatch_prefix_complete)
        throw std::runtime_error("Detached Millennium Amiga palette channel advance");
    const auto prefix=millennium_amiga_palette_channel_advance(first_stage_bytes_,0x498ce,busy,fallback,0);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga palette channel advance");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_channel_advance_complete;
    return *prefix;
}

MillenniumAmigaPaletteDispatchPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_palette_dispatch_prefix(
    const std::uint32_t source_after,const std::uint16_t period,const std::uint32_t fallback) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_control_chain_complete)
        throw std::runtime_error("Detached Millennium Amiga palette dispatch");
    const auto prefix=millennium_amiga_palette_dispatch_prefix(first_stage_bytes_,0x498b8,
        source_after,period,fallback);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga palette dispatch");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_dispatch_prefix_complete;
    return *prefix;
}

MillenniumAmigaPaletteControlChain
MillenniumAmigaBootstrapRelocatorSession::execute_palette_control_chain(
    const std::uint32_t source,std::span<const std::uint8_t> commands,const std::uint16_t mode) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_next_command_complete)
        throw std::runtime_error("Detached Millennium Amiga palette control chain");
    const auto prefix=millennium_amiga_palette_control_chain(first_stage_bytes_,0x497f6,source,commands,mode);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga palette control chain");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_control_chain_complete;
    return *prefix;
}

MillenniumAmigaPaletteNextCommand
MillenniumAmigaBootstrapRelocatorSession::execute_palette_next_command(
    const std::uint32_t source,const std::uint8_t command) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_control_prefix_complete)
        throw std::runtime_error("Detached Millennium Amiga next palette command");
    const auto prefix=millennium_amiga_palette_next_command(first_stage_bytes_,0x49662,source,command);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga next palette command");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_next_command_complete;
    return *prefix;
}

MillenniumAmigaPaletteControlPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_palette_control_prefix(const std::uint8_t command) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_command_prefix_complete)
        throw std::runtime_error("Detached Millennium Amiga palette control prefix");
    const auto prefix=millennium_amiga_palette_control_prefix(first_stage_bytes_,0x497f6,command);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga palette control prefix");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_control_prefix_complete;
    return *prefix;
}

MillenniumAmigaPaletteCommandPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_palette_command_prefix(
    const std::uint32_t source,const std::uint8_t command) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_busy_prefix_complete)
        throw std::runtime_error("Detached Millennium Amiga palette command prefix");
    const auto prefix=millennium_amiga_palette_command_prefix(first_stage_bytes_,0x4965e,source,command);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga palette command prefix");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_command_prefix_complete;
    return *prefix;
}

MillenniumAmigaPaletteBusyPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_palette_busy_prefix(
    const std::uint8_t busy,const std::uint16_t count) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_channel_prefix_complete)
        throw std::runtime_error("Detached Millennium Amiga palette busy prefix");
    const auto prefix=millennium_amiga_palette_busy_prefix(first_stage_bytes_,0x495e0,busy,count);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga palette busy prefix");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_busy_prefix_complete;
    return *prefix;
}

MillenniumAmigaPaletteChannelPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_palette_channel_prefix(
    const std::uint8_t animation_setting,const std::uint32_t channel_data,const std::uint32_t channel_state) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_interrupt_display_prefix_complete)
        throw std::runtime_error("Detached Millennium Amiga palette channel prefix");
    const auto channel=millennium_amiga_palette_channel_prefix(first_stage_bytes_,0x4958a,
        animation_setting,channel_data,channel_state);
    if (!channel) throw std::runtime_error("Unsupported Millennium Amiga palette channel prefix");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_channel_prefix_complete;
    return *channel;
}

MillenniumAmigaPaletteInterruptDisplayPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_palette_interrupt_display(
    const std::uint8_t enabled,const std::uint8_t divider,const std::uint8_t countdown,
    const std::uint8_t increment,const std::uint8_t accumulator,const std::uint8_t animation_setting) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_palette_wait_interrupt_call
        || !palette_wait_interrupt_execution_)
        throw std::runtime_error("Detached Millennium Amiga palette display interrupt");
    const auto& interrupt=*palette_wait_interrupt_execution_;
    const auto display=millennium_amiga_palette_interrupt_display_prefix(first_stage_bytes_,
        0x49416,interrupt.call_return,enabled,divider,countdown,increment,accumulator,animation_setting);
    if (!display || display->next_instruction!=0x4958a || !display->accumulator_written)
        throw std::runtime_error("Unsupported Millennium Amiga palette display interrupt");
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_palette_interrupt_display_prefix_complete;
    return *display;
}

MillenniumAmigaPaletteFinalCall
MillenniumAmigaBootstrapRelocatorSession::execute_palette_final_call(
    const std::span<const std::uint8_t> working,const std::span<const std::uint16_t> palette,
    const bool eon_service_returned) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_second_palette_service
        || !palette_transition_execution_ || !palette_service_return_execution_)
        throw std::runtime_error("Detached Millennium Amiga final palette call");
    const auto next=millennium_amiga_palette_final_call(first_stage_bytes_,
        *palette_transition_execution_,*palette_service_return_execution_,working,palette,eon_service_returned);
    if (!next) throw std::runtime_error("Unsupported Millennium Amiga final palette call");
    palette_final_call_execution_=*next;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_final_palette_service;
    return *next;
}

MillenniumAmigaGraphicsUnpackPackets
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_packets(
    const std::uint32_t allocation_begin, const std::uint32_t allocation_end_exclusive) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_complete
        || !graphics_unpack_execution_ || !allocation_consumer_execution_
        || allocation_begin != allocation_consumer_execution_->allocation_begin
        || allocation_end_exclusive != allocation_consumer_execution_->allocation_end_exclusive)
        throw std::runtime_error("Detached Millennium Amiga graphics packets");
    const auto packets = millennium_amiga_graphics_unpack_packets(first_stage_bytes_,
        *graphics_unpack_execution_, allocation_begin, allocation_end_exclusive);
    if (!packets) throw std::runtime_error("Unsupported Millennium Amiga graphics packets");
    graphics_unpack_packets_execution_ = *packets;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_packets_complete;
    return *packets;
}

MillenniumAmigaGraphicsUnpackNextPackets
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_next_packets() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_packets_complete
        || !graphics_unpack_packets_execution_ || !allocation_consumer_execution_)
        throw std::runtime_error("Detached Millennium Amiga next graphics packets");
    const auto& allocation=*allocation_consumer_execution_;
    const auto packets=millennium_amiga_graphics_unpack_next_packets(first_stage_bytes_,
        *graphics_unpack_packets_execution_,allocation.allocation_begin,
        allocation.allocation_begin,allocation.allocation_end_exclusive);
    if (!packets) throw std::runtime_error("Unsupported Millennium Amiga next graphics packets");
    graphics_unpack_next_packets_execution_=*packets;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_next_packets_complete;
    return *packets;
}

MillenniumAmigaGraphicsUnpackWordPackets
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_word_packets() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_next_packets_complete
        || !graphics_unpack_next_packets_execution_ || !allocation_consumer_execution_)
        throw std::runtime_error("Detached Millennium Amiga word graphics packets");
    const auto& allocation=*allocation_consumer_execution_;
    const auto packets=millennium_amiga_graphics_unpack_word_packets(first_stage_bytes_,
        *graphics_unpack_next_packets_execution_,allocation.allocation_begin,allocation.allocation_end_exclusive);
    if (!packets) throw std::runtime_error("Unsupported Millennium Amiga word graphics packets");
    graphics_unpack_word_packets_execution_=*packets;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_word_packets_complete;
    return *packets;
}

MillenniumAmigaGraphicsUnpackRowPacket
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_row_packet() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_word_packets_complete
        || !graphics_unpack_word_packets_execution_ || !allocation_consumer_execution_)
        throw std::runtime_error("Detached Millennium Amiga row graphics packet");
    const auto& allocation=*allocation_consumer_execution_;
    const auto packet=millennium_amiga_graphics_unpack_row_packet(first_stage_bytes_,
        *graphics_unpack_word_packets_execution_,allocation.allocation_begin,allocation.allocation_end_exclusive);
    if (!packet) throw std::runtime_error("Unsupported Millennium Amiga row graphics packet");
    graphics_unpack_row_packet_execution_=*packet;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_row_packet_complete;
    return *packet;
}

MillenniumAmigaGraphicsUnpackLiteralPacket
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_literal_packet() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_row_packet_complete
        || !graphics_unpack_row_packet_execution_ || !allocation_consumer_execution_)
        throw std::runtime_error("Detached Millennium Amiga literal graphics packet");
    const auto& allocation=*allocation_consumer_execution_;
    const auto packet=millennium_amiga_graphics_unpack_literal_packet(first_stage_bytes_,
        *graphics_unpack_row_packet_execution_,allocation.allocation_begin,allocation.allocation_end_exclusive);
    if (!packet) throw std::runtime_error("Unsupported Millennium Amiga literal graphics packet");
    graphics_unpack_literal_packet_execution_=*packet;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_literal_packet_complete;
    return *packet;
}

MillenniumAmigaGraphicsUnpackSecondRowPacket
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_second_row_packet() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_literal_packet_complete
        || !graphics_unpack_literal_packet_execution_ || !allocation_consumer_execution_)
        throw std::runtime_error("Detached Millennium Amiga second row packet");
    const auto& allocation=*allocation_consumer_execution_;
    const auto packet=millennium_amiga_graphics_unpack_second_row_packet(first_stage_bytes_,
        *graphics_unpack_literal_packet_execution_,allocation.allocation_begin,allocation.allocation_end_exclusive);
    if (!packet) throw std::runtime_error("Unsupported Millennium Amiga second row packet");
    graphics_unpack_second_row_packet_execution_=*packet;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_second_row_packet_complete;
    return *packet;
}

MillenniumAmigaGraphicsUnpackThirdRowPackets
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_third_row_packets() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_second_row_packet_complete
        || !graphics_unpack_second_row_packet_execution_ || !allocation_consumer_execution_)
        throw std::runtime_error("Detached Millennium Amiga third row packets");
    const auto& allocation=*allocation_consumer_execution_;
    const auto packets=millennium_amiga_graphics_unpack_third_row_packets(first_stage_bytes_,
        *graphics_unpack_second_row_packet_execution_,allocation.allocation_begin,allocation.allocation_end_exclusive);
    if (!packets) throw std::runtime_error("Unsupported Millennium Amiga third row packets");
    graphics_unpack_third_row_packets_execution_=*packets;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_third_row_packets_complete;
    return *packets;
}

MillenniumAmigaGraphicsUnpackFourthRowPackets
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_fourth_row_packets() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_third_row_packets_complete
        || !graphics_unpack_third_row_packets_execution_ || !allocation_consumer_execution_)
        throw std::runtime_error("Detached Millennium Amiga fourth row packets");
    const auto& allocation=*allocation_consumer_execution_;
    const auto packets=millennium_amiga_graphics_unpack_fourth_row_packets(first_stage_bytes_,
        *graphics_unpack_third_row_packets_execution_,allocation.allocation_begin,allocation.allocation_end_exclusive);
    if (!packets) throw std::runtime_error("Unsupported Millennium Amiga fourth row packets");
    graphics_unpack_fourth_row_packets_execution_=*packets;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_fourth_row_packets_complete;
    return *packets;
}

MillenniumAmigaGraphicsUnpackFifthSixthRows
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_fifth_sixth_rows() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_fourth_row_packets_complete
        || !graphics_unpack_fourth_row_packets_execution_ || !allocation_consumer_execution_)
        throw std::runtime_error("Detached Millennium Amiga fifth/sixth rows");
    const auto& allocation=*allocation_consumer_execution_;
    const auto rows=millennium_amiga_graphics_unpack_fifth_sixth_rows(first_stage_bytes_,
        *graphics_unpack_fourth_row_packets_execution_,allocation.allocation_begin,allocation.allocation_end_exclusive);
    if (!rows) throw std::runtime_error("Unsupported Millennium Amiga fifth/sixth rows");
    graphics_unpack_fifth_sixth_rows_execution_=*rows;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_fifth_sixth_rows_complete;
    return *rows;
}

MillenniumAmigaGraphicsUnpackLongRepeat
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_long_repeat() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_fifth_sixth_rows_complete
        || !graphics_unpack_fifth_sixth_rows_execution_ || !allocation_consumer_execution_)
        throw std::runtime_error("Detached Millennium Amiga long repeat");
    const auto& allocation=*allocation_consumer_execution_;
    const auto repeat=millennium_amiga_graphics_unpack_long_repeat(first_stage_bytes_,
        *graphics_unpack_fifth_sixth_rows_execution_,allocation.allocation_begin,allocation.allocation_end_exclusive);
    if (!repeat) throw std::runtime_error("Unsupported Millennium Amiga long repeat");
    graphics_unpack_long_repeat_execution_=*repeat;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_long_repeat_complete;
    return *repeat;
}

MillenniumAmigaFullUnpack
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_unpack_full(
    const std::span<const std::uint8_t> owned_prefix) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_long_repeat_complete
        || !graphics_unpack_long_repeat_execution_ || !allocation_consumer_execution_
        || owned_prefix.size()!=410)
        throw std::runtime_error("Detached Millennium Amiga full unpack");
    const auto& allocation=*allocation_consumer_execution_;
    const auto unpack=millennium_amiga_graphics_unpack_full(first_stage_bytes_,allocation.allocation_begin,
        allocation.allocation_end_exclusive,owned_prefix,410);
    if (!unpack) throw std::runtime_error("Unsupported Millennium Amiga full unpack");
    graphics_unpack_full_execution_=*unpack;
    state_=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_full_complete;
    return *unpack;
}

MillenniumAmigaPaletteTransitionPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_palette_transition(
    const std::uint32_t entry_sp,const std::uint32_t stack_return,const std::uint32_t graphics_base) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::first_stage_graphics_unpack_full_complete
        || !graphics_unpack_full_execution_ || !open_graphics_execution_
        || graphics_base!=open_graphics_execution_->graphics_base_value)
        throw std::runtime_error("Detached Millennium Amiga palette transition");
    const auto prefix=millennium_amiga_palette_transition_prefix(first_stage_bytes_,
        graphics_unpack_full_execution_->decoded.next_instruction,0x41f50,0x41f70,
        entry_sp,stack_return,graphics_base);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga palette transition");
    palette_transition_execution_=*prefix;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_palette_service;
    return *prefix;
}

MillenniumAmigaInterruptReturnPrefix MillenniumAmigaBootstrapRelocatorSession::execute_interrupt_return(
    const std::uint32_t a5) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_interrupt_server
        || !interrupt_server_execution_ || !display_return_execution_)
        throw std::runtime_error("Detached Millennium Amiga interrupt return");
    const auto prefix = millennium_amiga_interrupt_return_prefix(first_stage_bytes_,
        interrupt_server_execution_->pending_call, interrupt_server_execution_->node, a5,
        display_return_execution_->restored_registers[4]);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga interrupt return");
    interrupt_return_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_interrupt_return_complete;
    return *prefix;
}

MillenniumAmigaInterruptServerPrefix MillenniumAmigaBootstrapRelocatorSession::execute_interrupt_server(
    const std::uint32_t entry, const std::uint32_t exec_base) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_display_return_complete
        || !display_return_execution_ || display_return_execution_->next_target != entry)
        throw std::runtime_error("Detached Millennium Amiga interrupt server");
    const auto prefix = millennium_amiga_interrupt_server_prefix(first_stage_bytes_, entry, exec_base);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga interrupt server");
    interrupt_server_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_interrupt_server;
    return *prefix;
}

MillenniumAmigaDisplayReturnPrefix MillenniumAmigaBootstrapRelocatorSession::execute_display_return(
    const std::uint32_t entry, const std::uint32_t inner, const std::uint32_t outer,
    const std::array<std::uint32_t, 12>& registers) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_display_finish_complete
        || !next_call_execution_ || next_call_execution_->saved_registers != registers)
        throw std::runtime_error("Detached Millennium Amiga display return");
    const auto prefix = millennium_amiga_display_return_prefix(first_stage_bytes_, entry, inner, outer, registers);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga display return");
    display_return_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_display_return_complete;
    return *prefix;
}

MillenniumAmigaDisplayFinishPrefix MillenniumAmigaBootstrapRelocatorSession::execute_display_finish(
    const std::uint32_t entry, const std::uint32_t ret) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_display_loop_complete)
        throw std::runtime_error("Detached Millennium Amiga display finish");
    const auto prefix = millennium_amiga_display_finish_prefix(first_stage_bytes_, entry, 0x49408, ret);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga display finish");
    display_finish_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_display_finish_complete;
    return *prefix;
}

MillenniumAmigaDisplayLoopPrefix MillenniumAmigaBootstrapRelocatorSession::execute_display_loop(
    const std::uint32_t entry, const std::span<const std::uint16_t> words) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_display_row_complete
        || !display_row_execution_)
        throw std::runtime_error("Detached Millennium Amiga display loop");
    const auto prefix = millennium_amiga_display_loop_prefix(first_stage_bytes_, entry,
        0x49408, display_row_execution_->next_a1, display_row_execution_->next_d0,
        display_row_execution_->next_d7, words);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga display loop");
    display_loop_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_display_loop_complete;
    return *prefix;
}

MillenniumAmigaDisplayRowPrefix MillenniumAmigaBootstrapRelocatorSession::execute_display_row(
    const std::uint32_t entry, const std::uint16_t word) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_display_mode_complete
        || !display_mode_execution_ || !display_pointer_execution_)
        throw std::runtime_error("Detached Millennium Amiga display row");
    const auto prefix = millennium_amiga_display_row_prefix(
        first_stage_bytes_, entry, display_pointer_execution_->a0, 0x49994, word);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga display row");
    display_row_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_display_row_complete;
    return *prefix;
}

MillenniumAmigaDisplayModePrefix MillenniumAmigaBootstrapRelocatorSession::execute_display_mode(
    const std::uint32_t entry) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_display_pointer_complete
        || !display_pointer_execution_)
        throw std::runtime_error("Detached Millennium Amiga display mode");
    const auto prefix = millennium_amiga_display_mode_prefix(first_stage_bytes_, entry, 0x49994);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga display mode");
    display_mode_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_display_mode_complete;
    return *prefix;
}

MillenniumAmigaDisplayPointerPrefix MillenniumAmigaBootstrapRelocatorSession::execute_display_pointer(
    const std::uint32_t entry, const std::uint16_t source) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_display_init_complete
        || !display_init_execution_)
        throw std::runtime_error("Detached Millennium Amiga display pointer");
    const auto prefix = millennium_amiga_display_pointer_prefix(first_stage_bytes_, entry, 0x49994, 0, source);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga display pointer");
    display_pointer_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_display_pointer_complete;
    return *prefix;
}

MillenniumAmigaDisplayInitPrefix MillenniumAmigaBootstrapRelocatorSession::execute_display_init(
    const std::uint32_t entry) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_display_select_complete
        || !display_select_execution_)
        throw std::runtime_error("Detached Millennium Amiga display initialization");
    const auto prefix = millennium_amiga_display_init_prefix(first_stage_bytes_, entry, 0x49994);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga display initialization");
    display_init_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_display_init_complete;
    return *prefix;
}

MillenniumAmigaDisplaySelectPrefix MillenniumAmigaBootstrapRelocatorSession::execute_display_select(
    const std::uint32_t entry, const std::uint8_t mode, const std::uint8_t width,
    const std::uint8_t setting) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_table_return_complete
        || !table_return_execution_ || !table_gate_execution_ || table_gate_execution_->already_initialized)
        throw std::runtime_error("Detached Millennium Amiga display selection");
    const auto prefix = millennium_amiga_display_select_prefix(
        first_stage_bytes_, entry, 0x49408, 0, mode, width, setting);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga display selection");
    display_select_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_display_select_complete;
    return *prefix;
}

MillenniumAmigaTableReturnPrefix MillenniumAmigaBootstrapRelocatorSession::execute_table_return(
    const std::uint32_t entry, const std::uint32_t ret) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_table_finish_complete
        || !table_finish_execution_ || table_finish_execution_->return_address != ret)
        throw std::runtime_error("Detached Millennium Amiga table return");
    const auto prefix = millennium_amiga_table_return_prefix(first_stage_bytes_, entry, ret);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga table return");
    table_return_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_table_return_complete;
    return *prefix;
}

MillenniumAmigaTableFinishPrefix MillenniumAmigaBootstrapRelocatorSession::execute_table_finish(
    const std::uint32_t entry) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_table_loop_complete
        || !table_loop_execution_ || !nested_return_execution_)
        throw std::runtime_error("Detached Millennium Amiga table finish");
    const auto prefix = millennium_amiga_table_finish_prefix(first_stage_bytes_, entry,
        table_loop_execution_->final_source, nested_return_execution_->restored_a3);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga table finish");
    table_finish_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_table_finish_complete;
    return *prefix;
}

MillenniumAmigaTableLoopPrefix MillenniumAmigaBootstrapRelocatorSession::execute_table_loop(
    const std::uint32_t entry) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_table_row_complete
        || !table_row_execution_)
        throw std::runtime_error("Detached Millennium Amiga table loop");
    const auto prefix = millennium_amiga_table_loop_prefix(first_stage_bytes_, entry,
        table_row_execution_->next_source, table_row_execution_->next_destination, 4);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga table loop");
    table_loop_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_table_loop_complete;
    return *prefix;
}

MillenniumAmigaTableRowPrefix MillenniumAmigaBootstrapRelocatorSession::execute_table_row(
    const std::uint32_t entry) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_table_gate_complete
        || !table_gate_execution_ || table_gate_execution_->already_initialized)
        throw std::runtime_error("Detached Millennium Amiga table row");
    const auto prefix = millennium_amiga_table_row_prefix(first_stage_bytes_, entry, 0x49408);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga table row");
    table_row_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_table_row_complete;
    return *prefix;
}

MillenniumAmigaTableGatePrefix MillenniumAmigaBootstrapRelocatorSession::execute_table_gate(
    const std::uint32_t entry, const std::uint8_t flag) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_nested_return_complete
        || !nested_return_execution_)
        throw std::runtime_error("Detached Millennium Amiga table gate");
    const auto prefix = millennium_amiga_table_gate_prefix(
        first_stage_bytes_, entry, nested_return_execution_->restored_a3, flag);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga table gate");
    table_gate_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_table_gate_complete;
    return *prefix;
}

MillenniumAmigaNestedReturnPrefix MillenniumAmigaBootstrapRelocatorSession::execute_nested_return(
    const std::uint32_t entry, const std::uint32_t inner_return,
    const std::uint32_t a3, const std::uint32_t outer_return) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_audio_init_complete
        || !audio_init_execution_ || audio_init_execution_->return_address != inner_return)
        throw std::runtime_error("Detached Millennium Amiga nested return");
    const auto prefix = millennium_amiga_nested_return_prefix(
        first_stage_bytes_, entry, inner_return, a3, outer_return);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga nested return");
    nested_return_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_nested_return_complete;
    return *prefix;
}

MillenniumAmigaAudioInitPrefix MillenniumAmigaBootstrapRelocatorSession::execute_audio_init(
    const std::uint32_t entry, const std::uint32_t return_address) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_nested_init_complete
        || !nested_init_execution_ || nested_init_execution_->next_instruction != entry)
        throw std::runtime_error("Detached Millennium Amiga audio initialization");
    const auto prefix = millennium_amiga_audio_init_prefix(first_stage_bytes_, entry, return_address);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga audio initialization");
    audio_init_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_audio_init_complete;
    return *prefix;
}

MillenniumAmigaNestedInitPrefix MillenniumAmigaBootstrapRelocatorSession::execute_nested_init(
    const std::uint32_t entry) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_nested_target
        || !nested_call_execution_ || nested_call_execution_->target != entry)
        throw std::runtime_error("Detached Millennium Amiga nested initialization");
    const auto prefix = millennium_amiga_nested_init_prefix(first_stage_bytes_, entry);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga nested initialization");
    nested_init_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_nested_init_complete;
    return *prefix;
}

MillenniumAmigaNestedCallPrefix MillenniumAmigaBootstrapRelocatorSession::execute_nested_call(
    const std::uint32_t entry, const std::uint32_t sp, const std::uint32_t a3) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_nested_callee
        || !next_callee_execution_ || next_callee_execution_->target != entry
        || next_callee_execution_->a3 != a3)
        throw std::runtime_error("Detached Millennium Amiga nested call");
    const auto prefix = millennium_amiga_nested_call_prefix(first_stage_bytes_, entry, sp, a3);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga nested call");
    nested_call_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_nested_target;
    return *prefix;
}

MillenniumAmigaNextCalleePrefix MillenniumAmigaBootstrapRelocatorSession::execute_next_callee(
    const std::uint32_t entry) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_next_callee
        || !next_call_execution_ || next_call_execution_->pending_target != entry)
        throw std::runtime_error("Detached Millennium Amiga next callee");
    const auto prefix = millennium_amiga_next_callee_prefix(first_stage_bytes_, entry);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga next callee");
    next_callee_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_nested_callee;
    return *prefix;
}

MillenniumAmigaNextCallPrefix MillenniumAmigaBootstrapRelocatorSession::execute_next_call(
    const MillenniumAmigaNextCallObservation& observation) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_viewport_io_returned
        || !viewport_io_return_execution_)
        throw std::runtime_error("Detached Millennium Amiga next call");
    const auto prefix = millennium_amiga_next_call_prefix(first_stage_bytes_, observation);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga next call");
    next_call_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_next_callee;
    return *prefix;
}

MillenniumAmigaViewportIoReturnPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_viewport_io_return(
    const MillenniumAmigaViewportIoReturnObservation& observation) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_viewport_io
        || !viewport_io_execution_ || !interrupt_control_execution_
        || interrupt_control_execution_->next_call_target != 0x41d4a)
        throw std::runtime_error("Detached Millennium Amiga viewport I/O return");
    const auto prefix = millennium_amiga_viewport_io_return_prefix(first_stage_bytes_, observation);
    if (!prefix || !viewport_color_state_.apply(
        {prefix->color_instruction, prefix->color_address, prefix->color_rgb4}))
        throw std::runtime_error("Unsupported Millennium Amiga viewport I/O return");
    viewport_io_return_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_viewport_io_returned;
    return *prefix;
}

MillenniumAmigaViewportIoPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_viewport_io_prefix(const std::uint32_t exec_base) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::first_stage_viewport_return_branch
        || !viewport_return_execution_ || !viewport_return_execution_->zero_result
        || viewport_return_execution_->exec_base != exec_base)
        throw std::runtime_error("Detached Millennium Amiga viewport I/O prefix");
    // The earlier branch already performed the OpenDevice test.
    const auto prefix = millennium_amiga_viewport_io_prefix(first_stage_bytes_,
        {0x41d7c, 0, viewport_return_execution_->exec_base}, exec_base);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga viewport I/O prefix");
    viewport_io_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_viewport_color;
    return *prefix;
}

MillenniumAmigaViewportIoPrefix MillenniumAmigaBootstrapRelocatorSession::accept_viewport_color(
    const MillenniumAmigaViewportColorIntent& intent) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_viewport_color
        || !viewport_io_execution_ || !viewport_color_state_.apply(intent))
        throw std::runtime_error("Detached Millennium Amiga viewport color intent");
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_viewport_io;
    return *viewport_io_execution_;
}

MillenniumAmigaViewServiceExecution
MillenniumAmigaBootstrapRelocatorSession::execute_view_services(
    const MillenniumAmigaViewServiceObservation& o) {
    constexpr std::array<std::uint32_t,4> calls{0x41780,0x417b4,0x417c6,0x417d2};
    constexpr std::array<std::int16_t,4> vectors{-198,-216,-210,-222};
    constexpr std::array<std::uint32_t,4> returns{0x41784,0x417b8,0x417ca,0x417d6};
    const auto graphics_base=open_graphics_execution_?open_graphics_execution_->graphics_base_value:0;
    if(state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_view_init
        ||!graphics_initialization_execution_||o.graphics_base_address!=0x41844
        ||o.graphics_base_value!=graphics_base||graphics_base<=222)
        throw std::runtime_error("Detached Millennium Amiga view service observation");
    for(std::size_t i=0;i<o.returns.size();++i)
        if(o.returns[i].call_address!=calls[i]||o.returns[i].vector!=vectors[i]
            ||o.returns[i].return_address!=returns[i]||o.returns[i].result_a7<8
            ||o.returns[i].result_a7>0xfffffc||(o.returns[i].result_a7&1U)!=0)
            throw std::runtime_error("Detached Millennium Amiga view service return");
    const auto stack=o.returns[0].result_a7;
    if(o.returns[1].result_a7!=stack-8||o.returns[2].result_a7!=stack-4
        ||o.returns[3].result_a7!=stack)
        throw std::runtime_error("Contradictory Millennium Amiga view service stack");
    MillenniumAmigaViewServiceExecution r;r.observed=o;
    r.viewport_address=0x41900;r.bitmap_address=0x418cc;
    r.saved_stack_address=stack-8;r.saved_stack_value=0x41892;
    r.allocation_begin=allocation_consumer_execution_->allocation_begin;
    r.allocation_size=0x7d00;r.setup_flag_address=0x41ad6;r.setup_flag_value=0;
    r.pending_custom_effect={0x42546,0xdff09a,0xc000};
    view_service_execution_=r;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_interrupt_control;
    return r;
}

MillenniumAmigaInterruptControlExecution
MillenniumAmigaBootstrapRelocatorSession::execute_interrupt_control(
    const MillenniumAmigaInterruptControlObservation& observation) {
    constexpr MillenniumAmigaBootstrapCustomChipEffect disable_display_interrupts{
        0x42546, 0xdff09a, 0xc000};
    constexpr MillenniumAmigaBootstrapCustomChipEffect enable_dma{
        0x4254c, 0xdff096, 0x83ff};
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_interrupt_control
        || !view_service_execution_ || observation.effect != disable_display_interrupts
        || observation.effect != view_service_execution_->pending_custom_effect) {
        throw std::runtime_error("Detached Millennium Amiga interrupt-control observation");
    }
    MillenniumAmigaInterruptControlExecution execution{{disable_display_interrupts, enable_dma},
                                                         0x42552, 0x41d4a};
    interrupt_control_execution_ = execution;
    state_ = MillenniumAmigaBootstrapRelocatorState::observed_first_stage_interrupt_control;
    return execution;
}

MillenniumAmigaViewportReturnPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_viewport_return(
    const MillenniumAmigaViewportReturnObservation& observation) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_viewport_exec_service
        || !viewport_setup_execution_) {
        throw std::runtime_error("Detached Millennium Amiga viewport return");
    }
    const auto prefix = millennium_amiga_viewport_return_prefix(first_stage_bytes_, observation);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga viewport return");
    viewport_return_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::first_stage_viewport_return_branch;
    return *prefix;
}

MillenniumAmigaViewportSetupPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_viewport_setup(
    const MillenniumAmigaViewportExecBaseObservation& observation) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::observed_first_stage_interrupt_control
        || !interrupt_control_execution_ || observation.instruction_address != 0x41d74
        || observation.source_address != 4) {
        throw std::runtime_error("Detached Millennium Amiga viewport setup");
    }
    const auto prefix = millennium_amiga_viewport_setup_prefix(
        first_stage_bytes_, interrupt_control_execution_->next_call_target, observation.exec_base);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga viewport setup");
    viewport_setup_execution_ = *prefix;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_viewport_exec_service;
    return *prefix;
}

MillenniumAmigaGraphicsInitializationExecution
MillenniumAmigaBootstrapRelocatorSession::execute_graphics_initialization(
    const MillenniumAmigaGraphicsInitializationObservation& o) {
    constexpr std::array<std::uint32_t,3> calls{0x41666,0x41676,0x416b0};
    constexpr std::array<std::int16_t,3> vectors{-360,-204,-390};
    constexpr std::array<std::uint32_t,3> returns{0x4166a,0x4167a,0x416b4};
    const auto graphics_base=open_graphics_execution_?open_graphics_execution_->graphics_base_value:0;
    if(state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_graphics_init
        ||!allocation_consumer_execution_||o.graphics_base_address!=0x41844
        ||o.graphics_base_value!=graphics_base||graphics_base<=390)
        throw std::runtime_error("Detached Millennium Amiga graphics initialization observation");
    for(std::size_t i=0;i<o.returns.size();++i)
        if(o.returns[i].call_address!=calls[i]||o.returns[i].vector!=vectors[i]
            ||o.returns[i].return_address!=returns[i]||o.returns[i].result_a7<4
            ||o.returns[i].result_a7>0xfffffc||(o.returns[i].result_a7&1U)!=0)
            throw std::runtime_error("Detached Millennium Amiga graphics service return");
    MillenniumAmigaGraphicsInitializationExecution r;r.observed=o;
    r.allocation_begin=allocation_consumer_execution_->allocation_begin;
    r.allocation_end_exclusive=allocation_consumer_execution_->allocation_end_exclusive;
    const auto add=[&](std::uint32_t a,std::uint8_t w,std::uint32_t v){r.effects.push_back({a,v,w});};
    add(0x41892,4,0x418a4);add(0x418c2,2,0x000c);
    add(0x418f8,4,0x418cc);add(0x418fc,2,0);add(0x418fe,2,0);add(0x418f4,4,0);
    add(0x418bc,2,0x0140);add(0x418be,2,0x00c8);add(0x418c8,4,0x418f4);
    add(0x41958,2,0x000a);add(0x4195a,4,0x4195e);
    for(std::size_t i=0;i<20;++i){const auto p=0x86aU+i*2;add(0x4195eU+static_cast<std::uint32_t>(i*2),2,(std::uint32_t(first_stage_bytes_[p])<<8U)|first_stage_bytes_[p+1]);}
    add(0x418a8,4,0x41956);add(0x418c4,2,0x4000);
    constexpr std::uint32_t stride=0x1f40;
    for(std::size_t i=0;i<4;++i){const auto p=r.allocation_begin+static_cast<std::uint32_t>(i)*stride;r.plane_addresses[i]=p;add(0x418d4+static_cast<std::uint32_t>(i)*4,4,p);add(0x41866-static_cast<std::uint32_t>(i)*4,4,p);}
    add(0x41ae0,4,r.allocation_end_exclusive);
    r.pending_request_address=0x41900;r.pending_call_address=0x41780;
    r.pending_graphics_vector=-198;r.pending_vector_address=graphics_base-198;
    graphics_initialization_execution_=r;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_view_init;
    return r;
}

MillenniumAmigaAllocationConsumerExecution
MillenniumAmigaBootstrapRelocatorSession::execute_allocation_consumer(
    const MillenniumAmigaAllocationObservation& o) {
    constexpr std::uint32_t size=0x7d00;
    const auto graphics_base=open_graphics_execution_?open_graphics_execution_->graphics_base_value:0;
    if(state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_graphics_allocation
        ||!open_graphics_execution_||o.exec_base_source_address!=4
        ||o.exec_base_value!=open_graphics_execution_->observed.exec_base_value
        ||o.call_address!=0x4164a||o.vector!=-198||o.return_address!=0x4164e
        ||o.result_d0==0||(o.result_d0&1U)!=0||o.result_d0>0xffffff
        ||o.allocated_size!=size||!o.cleared||o.result_d0>0x1000000U-size
        ||o.result_a7<4||o.result_a7>0xfffffc||(o.result_a7&1U)!=0
        ||graphics_base<=360)
        throw std::runtime_error("Detached Millennium Amiga AllocMem observation");
    MillenniumAmigaAllocationConsumerExecution r;
    r.observed=o;r.allocation_begin=o.result_d0;
    r.allocation_end_exclusive=o.result_d0+size;
    r.primary_pointer_address=0x41ad2;r.secondary_pointer_address=0x41ace;
    r.graphics_request_address=0x41892;r.pending_call_address=0x41666;
    r.pending_graphics_vector=-360;r.pending_vector_address=graphics_base-360;
    allocation_consumer_execution_=r;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_graphics_init;
    return r;
}

MillenniumAmigaOpenGraphicsExecution
MillenniumAmigaBootstrapRelocatorSession::execute_open_graphics(
    const MillenniumAmigaOpenGraphicsObservation& o) {
    if(state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_setup_call
        ||!exec_transition_execution_||o.setup_call_address!=0x4252e
        ||o.setup_call_target!=0x415ea||o.exec_base_source_address!=4
        ||o.exec_base_value!=custom_chip_exec_prefix_execution_->resulting_a6
        ||o.exec_base_value<=552
        ||o.exec_call_address!=0x415f6||o.exec_vector!=-552
        ||o.exec_return_address!=0x415fa||o.result_d0<=552
        ||o.result_d0>0xffffff||(o.result_d0&1U)!=0||o.result_a7<4
        ||o.result_a7>0xfffffc||(o.result_a7&1U)!=0
        ||first_stage_bytes_[0x98a]!=0||first_stage_bytes_[0x98b]!=0)
        throw std::runtime_error("Detached Millennium Amiga OpenLibrary observation");
    MillenniumAmigaOpenGraphicsExecution r;
    r.observed=o;r.library_name_address=0x41848;r.requested_version=0;
    r.graphics_base_address=0x41844;r.graphics_base_value=o.result_d0;
    r.open_count_address=0x4198a;r.open_count_value=1;
    r.allocation_flags=0x10002;r.allocation_size=0x7d00;
    r.pending_call_address=0x4164a;r.pending_exec_vector=-198;
    r.pending_vector_address=o.exec_base_value-198;
    open_graphics_execution_=r;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_graphics_allocation;
    return r;
}

MillenniumAmigaExecTransitionExecution
MillenniumAmigaBootstrapRelocatorSession::execute_exec_transition(
    const MillenniumAmigaExecTransitionObservation& o) {
    if(state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_exec_service
        ||!custom_chip_exec_prefix_execution_||o.exec_base_source_address!=4
        ||o.exec_base_value!=custom_chip_exec_prefix_execution_->resulting_a6
        ||o.first_call_address!=0x4251a||o.first_vector!=-150||o.first_return_address!=0x4251e
        ||o.second_call_address!=0x42528||o.second_vector!=-156||o.second_return_address!=0x4252c
        ||o.second_result_a7<4||o.second_result_a7>0xfffffc||(o.second_result_a7&1U)!=0)
        throw std::runtime_error("Detached Millennium Amiga Exec transition observation");
    MillenniumAmigaExecTransitionExecution r;
    r.observed=o;r.user_stack_argument=0x7fff0;r.saved_a1_address=o.second_result_a7-4;
    r.saved_a1_value=bus_error_prefix_execution_->exception_frame_address;
    r.resulting_d0=o.second_result_d0;r.resulting_sr=o.second_result_sr;
    r.pending_call_address=0x4252e;r.pending_call_target=0x415ea;
    exec_transition_execution_=r;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_setup_call;
    return r;
}

MillenniumAmigaCustomChipExecPrefixExecution
MillenniumAmigaBootstrapRelocatorSession::execute_custom_chip_exec_prefix(
    const MillenniumAmigaCustomChipExecBaseObservation& o) {
    if(state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_custom_chip_write
        ||!bus_error_prefix_execution_||o.instruction_address!=0x42504
        ||o.custom_chip_base!=0xdff000||o.register_offset!=0x0180||o.value!=0x0f00
        ||o.exec_base_source_address!=4||o.exec_base_value<=552
        ||o.exec_base_value>0xffffff||(o.exec_base_value&1U)!=0)
        throw std::runtime_error("Detached Millennium Amiga custom-chip/ExecBase observation");
    MillenniumAmigaCustomChipExecPrefixExecution r;
    r.custom_chip_effect={0x42504,0xdff180,0x0f00};
    r.saved_d0_address=0x40ffc;r.saved_d0_value=trace_register_prefix_execution_->resulting_d0;
    r.resulting_stack_pointer=0x65134;r.resulting_a6=o.exec_base_value;
    r.exec_base_source_address=4;r.pending_call_address=0x4251a;
    r.pending_exec_vector=-150;r.pending_vector_address=o.exec_base_value-150;
    custom_chip_exec_prefix_execution_=r;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_exec_service;
    return r;
}

MillenniumAmigaBusErrorPrefixExecution
MillenniumAmigaBootstrapRelocatorSession::execute_bus_error_prefix(
    const MillenniumAmigaBusErrorObservation& o) {
    if(state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_decrypted_memory_write
        ||!trace_register_prefix_execution_||o.handler_entry_address!=0x415d6
        ||o.saved_status_register!=0xa700||o.saved_program_counter!=0x411f4
        ||o.instruction_register!=0x13c4||o.fault_address!=0x83ec32
        ||o.special_status_word!=0x0005||(o.exception_frame_address&1U)!=0
        ||o.exception_frame_address<14||o.exception_frame_address>0xfffff2)
        throw std::runtime_error("Detached Millennium Amiga bus-error observation");
    MillenniumAmigaBusErrorPrefixExecution r;
    r.exception_frame_address=o.exception_frame_address;
    r.logical_address=0xa183ec32;r.physical_address=0x83ec32;
    r.handler_jump_target=0x424f6;
    r.saved_a1_address=0x4198c;r.saved_a1_value=trace_register_prefix_execution_->resulting_a1;
    r.resulting_a0=0xdff000;r.resulting_a1=o.exception_frame_address;
    r.pending_instruction_address=0x42504;r.pending_destination_address=0xdff180;
    r.pending_value=0x0f00;
    bus_error_prefix_execution_=r;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_custom_chip_write;
    return r;
}

MillenniumAmigaTraceRegisterPrefixExecution
MillenniumAmigaBootstrapRelocatorSession::execute_trace_register_prefix(
    const MillenniumAmigaTraceRegisterPrefixObservation& observation){
    constexpr std::array pcs{0x411d8U,0x411dcU,0x411e2U,0x411e6U,
        0x411e8U,0x411eaU,0x411ecU,0x411eeU};
    constexpr std::array statuses{0xa700U,0xa700U,0xa700U,0xa700U,
        0xa700U,0xa704U,0xa700U,0xa700U};
    constexpr std::array ciphertexts{0xf076fce0U,0x40e60f89U,0xba0d0eaeU,
        0x81560ca9U,0x0ca9c14eU,0xc14eec3bU,0xec3b0000U,0x00009f32U};
    constexpr std::array keys{0x03014e73U,0xf076fce0U,0x0f890008U,
        0xba0d0eaeU,0x0eae8156U,0x81560ca9U,0x0ca9c14eU,0xc14eec3bU};
    constexpr std::array transformed{0x41fa001eU,0x43f90000U,0x45fafed8U,
        0x7007495bU,0x7200301fU,0x32189292U,0xd28af356U,0x13c4a183U};
    if(state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_trace_exception
        ||!trace_branch_chain_execution_||boundary().instruction_address!=0x411d8)
        throw std::runtime_error("Detached Millennium Amiga trace register prefix");
    MillenniumAmigaTraceRegisterPrefixExecution result;
    std::uint32_t cursor=0x41142,cipher=0x607ed5c0;
    for(std::size_t i=0;i<pcs.size();++i){const auto&o=observation.exceptions[i];
        if(o.handler_entry_address!=0x411ac||o.saved_program_counter!=pcs[i]
            ||o.saved_status_register!=statuses[i]||o.handler_status_register!=0x2700
            ||(o.exception_frame_address&1U)!=0||o.exception_frame_address<0x12
            ||o.exception_frame_address>0xfffffa
            ||(o.exception_frame_address-12<0x65200&&o.exception_frame_address+6>0x41000))
            throw std::runtime_error("Detached Millennium Amiga trace register observation");
        auto&e=result.decryptions[i];e.exception_frame_address=o.exception_frame_address;
        e.resulting_handler_status_register=0x2000;e.saved_status_register=o.saved_status_register;
        e.saved_program_counter=o.saved_program_counter;e.temporary_stack_address=o.exception_frame_address-12;
        e.temporary_stack={{first_stage_illegal_execution_->snapshot[0],first_stage_illegal_execution_->resulting_a0,first_stage_entry_execution_->snapshot[9]}};
        e.restored_address=cursor;e.restored_value=cipher;e.cursor_address=0x410b4;e.cursor_value=pcs[i];
        e.saved_ciphertext_address=0x410b8;e.saved_ciphertext_value=ciphertexts[i];
        e.key_source_address=pcs[i]-4;e.key_source_value=keys[i];const auto inv=~keys[i];e.xor_key=(inv<<16U)|(inv>>16U);
        e.transformed_address=pcs[i];e.transformed_value=transformed[i];e.resulting_stack_pointer=o.exception_frame_address+6;
        cursor=pcs[i];cipher=ciphertexts[i];}
    result.resulting_d0=7;result.resulting_d1=0x41656;result.resulting_a0=0x411fa;
    result.resulting_a1=8;result.resulting_a2=0x410bc;result.resulting_status_register=0xa700;
    result.pending_instruction_address=0x411ee;result.pending_destination_address=0xa183ec32;
    result.pending_value=static_cast<std::uint8_t>(first_stage_illegal_execution_->snapshot[4]);
    trace_register_prefix_execution_=result;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_decrypted_memory_write;
    return result;
}

MillenniumAmigaTraceBranchChainExecution
MillenniumAmigaBootstrapRelocatorSession::execute_trace_branch_chain(
    const MillenniumAmigaTraceBranchChainObservation& observation) {
    constexpr std::array pcs{0x41112U,0x4112eU,0x41166U,0x4115eU,0x41132U,
        0x41162U,0x41152U,0x41106U,0x4116aU,0x41142U};
    constexpr std::array ciphertexts{0x60762ad6U,0xd5670071U,0x4a17601fU,
        0xd5f9ffe9U,0x9f8e2ab6U,0x6016d5e8U,0x607ed5ccU,0xb5399f83U,
        0xffe04a3eU,0x607ed5c0U};
    constexpr std::array keys{0xd533ff89U,0xffb84a98U,0x6016d5e8U,
        0xffc44a06U,0xd5670071U,0xd5f9ffe9U,0xd581ff81U,0x601e2ac6U,
        0x4a17601fU,0x2aabff81U};
    constexpr std::array transformed{0x6000001aU,0x60000036U,0x6000fff6U,
        0x6000ffd2U,0x6000002eU,0x6000ffeeU,0x6000ffb2U,0x60000062U,
        0x6000ffd6U,0x60000094U};
    constexpr std::array targets{0x4112eU,0x41166U,0x4115eU,0x41132U,
        0x41162U,0x41152U,0x41106U,0x4116aU,0x41142U,0x411d8U};
    if(state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_decrypted_instruction
        || !first_stage_entry_execution_ || !first_stage_illegal_execution_
        || !first_trace_execution_ || first_trace_execution_->transformed_value!=0xd545d545)
        throw std::runtime_error("Detached Millennium Amiga traced ADDX chain");
    MillenniumAmigaTraceBranchChainExecution result;
    result.addx_instruction_address=0x41110;
    const auto source=static_cast<std::uint16_t>(first_stage_illegal_execution_->snapshot[5]);
    const auto old_d2=first_stage_illegal_execution_->snapshot[2];
    const auto destination=static_cast<std::uint16_t>(old_d2);
    const auto prior_sr=first_trace_execution_->saved_status_register;
    const auto sum=static_cast<std::uint32_t>(source)+destination+((prior_sr&0x10U)?1U:0U);
    const auto value=static_cast<std::uint16_t>(sum);
    std::uint16_t status=prior_sr&0xffe0U;
    if(sum>0xffffU)status|=0x11U;
    if(value&0x8000U)status|=0x08U;
    if(value==0 && (prior_sr&0x04U))status|=0x04U;
    if((~(source^destination)&(destination^value)&0x8000U)!=0)status|=0x02U;
    result.resulting_d2=(old_d2&0xffff0000U)|value;
    result.resulting_status_register=status;
    std::uint32_t cursor=0x41110, old_cipher=0xff896076;
    for(std::size_t i=0;i<pcs.size();++i){
        const auto& o=observation.exceptions[i];
        if(o.handler_entry_address!=0x411ac || o.saved_program_counter!=pcs[i]
            || o.saved_status_register!=status || (o.exception_frame_address&1U)!=0
            || o.exception_frame_address<0x12 || o.exception_frame_address>0xfffffa
            || (o.exception_frame_address-12<0x65200&&o.exception_frame_address+6>0x41000)
            || o.handler_status_register!=observation.exceptions[0].handler_status_register)
            throw std::runtime_error("Detached Millennium Amiga trace branch observation");
        auto& e=result.decryptions[i];
        e.exception_frame_address=o.exception_frame_address;
        e.resulting_handler_status_register=o.handler_status_register&0xf8ffU;
        e.saved_status_register=o.saved_status_register;e.saved_program_counter=o.saved_program_counter;
        e.temporary_stack_address=o.exception_frame_address-12;
        e.temporary_stack={{first_stage_illegal_execution_->snapshot[0],
            first_stage_illegal_execution_->resulting_a0,first_stage_entry_execution_->snapshot[9]}};
        e.restored_address=cursor;e.restored_value=old_cipher;
        e.cursor_address=0x410b4;e.cursor_value=pcs[i];e.saved_ciphertext_address=0x410b8;
        e.saved_ciphertext_value=ciphertexts[i];e.key_source_address=pcs[i]-4;
        e.key_source_value=keys[i];
        const auto inverted=~keys[i];e.xor_key=(inverted<<16U)|(inverted>>16U);
        e.transformed_address=pcs[i];e.transformed_value=transformed[i];
        e.resulting_stack_pointer=o.exception_frame_address+6;
        cursor=pcs[i];old_cipher=ciphertexts[i];
    }
    result.terminal_trace_program_counter=targets.back();
    trace_branch_chain_execution_=result;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_trace_exception;
    return result;
}

MillenniumAmigaFirstTraceExecution
MillenniumAmigaBootstrapRelocatorSession::execute_first_trace_handler(
    const MillenniumAmigaFirstTraceObservation& observation) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_trace_exception
        || !first_stage_entry_execution_ || !first_stage_illegal_execution_
        || !second_illegal_execution_
        || observation.handler_entry_address != 0x411ac
        || observation.saved_program_counter != 0x41110
        || (observation.exception_frame_address & 1U) != 0
        || observation.exception_frame_address < 0x12
        || observation.exception_frame_address > 0xfffffa
        || (observation.exception_frame_address - 12 < 0x65200
            && observation.exception_frame_address + 6 > 0x41000)
        || first_stage_bytes_.size() != 0x24200
        || first_stage_bytes_[0x10c] != 0x4a || first_stage_bytes_[0x10d] != 0xcc
        || first_stage_bytes_[0x10e] != 0xd5 || first_stage_bytes_[0x10f] != 0x33
        || first_stage_bytes_[0x110] != 0xff || first_stage_bytes_[0x111] != 0x89
        || first_stage_bytes_[0x112] != 0x60 || first_stage_bytes_[0x113] != 0x76
        || first_stage_bytes_[0x1ac] != 0x02 || first_stage_bytes_[0x1ad] != 0x7c
        || first_stage_bytes_[0x1ae] != 0xf8 || first_stage_bytes_[0x1af] != 0xff
        || first_stage_bytes_[0x1d0] != 0xb1 || first_stage_bytes_[0x1d1] != 0x90
        || first_stage_bytes_[0x1d6] != 0x4e || first_stage_bytes_[0x1d7] != 0x73) {
        throw std::runtime_error("Detached Millennium Amiga first trace handler");
    }

    MillenniumAmigaFirstTraceExecution result;
    result.exception_frame_address = observation.exception_frame_address;
    result.resulting_handler_status_register =
        static_cast<std::uint16_t>(observation.handler_status_register & 0xf8ffU);
    result.saved_status_register = observation.saved_status_register;
    result.saved_program_counter = observation.saved_program_counter;
    result.temporary_stack_address = observation.exception_frame_address - 12;
    result.temporary_stack = {{first_stage_illegal_execution_->snapshot[0],
        first_stage_illegal_execution_->resulting_a0,
        first_stage_entry_execution_->snapshot[9]}};
    result.restored_address = second_illegal_execution_->cursor_value;
    result.restored_value = second_illegal_execution_->saved_ciphertext_value;
    result.cursor_address = second_illegal_execution_->cursor_address;
    result.cursor_value = observation.saved_program_counter;
    result.saved_ciphertext_address = second_illegal_execution_->saved_ciphertext_address;
    result.saved_ciphertext_value = 0xff896076;
    result.key_source_address = observation.saved_program_counter - 4;
    result.key_source_value = 0x4accd533;
    const auto inverted = ~result.key_source_value;
    result.xor_key = static_cast<std::uint32_t>((inverted << 16U) | (inverted >> 16U));
    result.transformed_address = observation.saved_program_counter;
    result.transformed_value = result.saved_ciphertext_value ^ result.xor_key;
    result.resulting_stack_pointer = observation.exception_frame_address + 6;
    first_trace_execution_ = result;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_decrypted_instruction;
    return result;
}

MillenniumAmigaSecondIllegalExecution
MillenniumAmigaBootstrapRelocatorSession::execute_second_illegal_handler(
    const MillenniumAmigaSecondIllegalObservation& observation) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_second_first_stage_illegal_exception
        || !first_stage_entry_execution_ || !first_stage_illegal_execution_
        || observation.handler_entry_address != 0x41172
        || observation.saved_program_counter != 0x410fc
        || (observation.saved_status_register & 0x8000U) != 0
        || (observation.exception_frame_address & 1U) != 0
        || observation.exception_frame_address < 0x34
        || observation.exception_frame_address > 0xfffffa
        || (observation.exception_frame_address - 12 < 0x65200
            && observation.exception_frame_address + 6 > 0x41000)
        || first_stage_bytes_.size() != 0x24200
        || first_stage_bytes_[0x172] != 0x48 || first_stage_bytes_[0x173] != 0xe7
        || first_stage_bytes_[0x19e] != 0x43 || first_stage_bytes_[0x19f] != 0xfa
        || first_stage_bytes_[0x1d6] != 0x4e || first_stage_bytes_[0x1d7] != 0x73
        || first_stage_bytes_[0xfa] != 0x00 || first_stage_bytes_[0xfb] != 0x10
        || first_stage_bytes_[0xfe] != 0xd5 || first_stage_bytes_[0xff] != 0x03) {
        throw std::runtime_error("Detached Millennium Amiga second ILLEGAL handler");
    }
    MillenniumAmigaSecondIllegalExecution result;
    result.exception_frame_address = observation.exception_frame_address;
    result.resulting_saved_status_register =
        static_cast<std::uint16_t>((observation.saved_status_register | 0x0700U) ^ 0x8000U);
    result.resulting_saved_program_counter = 0x410fe;
    result.temporary_stack_address = observation.exception_frame_address - 12;
    result.temporary_stack = {{first_stage_illegal_execution_->snapshot[0],
        first_stage_illegal_execution_->resulting_a0,
        first_stage_entry_execution_->snapshot[9]}};
    result.vector_8_value = 0x415d6;
    result.vector_9_value = 0x411ac;
    result.cursor_address = 0x410b4;
    result.cursor_value = 0x410fe;
    result.saved_ciphertext_address = 0x410b8;
    result.saved_ciphertext_value = 0xd503ffe1;
    result.transformed_address = 0x410fe;
    const std::uint32_t key = 0xb503ffef; // SWAP(NOT.L($00104afc)).
    result.transformed_value = result.saved_ciphertext_value ^ key;
    result.resulting_stack_pointer = observation.exception_frame_address + 6;
    result.branch_target = 0x41110;
    result.trace_resume_address = 0x41110;
    second_illegal_execution_ = result;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_trace_exception;
    return result;
}

MillenniumAmigaFirstStageIllegalExecution
MillenniumAmigaBootstrapRelocatorSession::execute_first_stage_illegal_handler(
    const MillenniumAmigaFirstStageIllegalObservation& observation) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_illegal_exception
        || !first_stage_entry_execution_
        || observation.handler_entry_address != 0x410e0
        || observation.saved_program_counter != 0x410de
        || (observation.exception_frame_address & 1U) != 0
        || observation.exception_frame_address > 0xfffffa
        || observation.exception_frame_address < 0x28
        || (observation.exception_frame_address < 0x410aa
            && observation.exception_frame_address + 6 > 0x4104a)
        || observation.vector_longs[2] != first_stage_entry_execution_->resulting_d0
        || first_stage_bytes_.size() != 0x24200
        || first_stage_bytes_[0xe0] != 0x23 || first_stage_bytes_[0xe1] != 0xc0
        || first_stage_bytes_[0xe6] != 0x4c || first_stage_bytes_[0xe7] != 0xf9
        || first_stage_bytes_[0xee] != 0x48 || first_stage_bytes_[0xef] != 0xd6
        || first_stage_bytes_[0xf2] != 0x41 || first_stage_bytes_[0xf3] != 0xfa
        || first_stage_bytes_[0xfc] != 0x4a || first_stage_bytes_[0xfd] != 0xfc) {
        throw std::runtime_error("Detached Millennium Amiga first-stage ILLEGAL handler");
    }
    MillenniumAmigaFirstStageIllegalExecution result;
    result.exception_frame_address = observation.exception_frame_address;
    result.saved_status_register = observation.saved_status_register;
    result.saved_program_counter = observation.saved_program_counter;
    result.restored_vector_value = first_stage_entry_execution_->resulting_d0;
    result.snapshot_address = 0x4108a;
    result.snapshot = observation.vector_longs;
    result.installed_vector_value = 0x41172;
    result.resulting_a0 = 0x41172;
    result.resulting_stack_pointer = observation.exception_frame_address;
    result.illegal_instruction_address = 0x410fc;
    first_stage_illegal_execution_ = result;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_second_first_stage_illegal_exception;
    return result;
}

MillenniumAmigaFirstStageEntryExecution
MillenniumAmigaBootstrapRelocatorSession::execute_first_stage_entry(
    const MillenniumAmigaFirstStageRegisterObservation& observation) {
    const bool boot_snapshot=state_==MillenniumAmigaBootstrapRelocatorState::awaiting_boot_vector_read;
    if ((state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_opaque_first_stage
            && !boot_snapshot)
        || observation.instruction_address != 0x41000
        || (boot_snapshot && (observation.data[0]!=0 || observation.address[1]!=0x80000
            || observation.address[3]!=0x41000 || observation.stack_pointer!=0x7ff7c))
        || observation.stack_pointer < 4
        || (observation.stack_pointer - 4 < 0x14)
        || (observation.stack_pointer - 4 < 0x4108a
            && observation.stack_pointer > 0x4104a)
        || first_stage_bytes_.size() != 0x24200
        || first_stage_bytes_[0] != 0x60 || first_stage_bytes_[1] != 0x00
        || first_stage_bytes_[2] != 0x00 || first_stage_bytes_[3] != 0xba
        || first_stage_bytes_[0xbc] != 0x2f || first_stage_bytes_[0xbd] != 0x0e
        || first_stage_bytes_[0xde] != 0x4a || first_stage_bytes_[0xdf] != 0xfc) {
        throw std::runtime_error("Detached Millennium Amiga first-stage entry");
    }
    MillenniumAmigaFirstStageEntryExecution result;
    result.branch_target = 0x410bc;
    result.snapshot_address = 0x4104a;
    for (std::size_t i = 0; i < observation.data.size(); ++i) result.snapshot[i] = observation.data[i];
    for (std::size_t i = 0; i < observation.address.size(); ++i) result.snapshot[8+i] = observation.address[i];
    // MOVEM first stores the temporary A6=$4104a, then MOVE.L (A7)+,-8(A6)
    // restores the original A6 into that exact saved-register slot.
    result.snapshot[14] = observation.address[6];
    result.snapshot[15] = observation.stack_pointer - 4;
    result.transient_stack_address = observation.stack_pointer - 4;
    result.original_a6 = observation.address[6];
    result.installed_vector_address = 0x10;
    result.installed_vector_value = 0x410e0;
    result.resulting_d0 = observation.exception_vector_10;
    result.resulting_a6 = 0x4108a;
    result.resulting_stack_pointer = observation.stack_pointer;
    result.illegal_instruction_address = 0x410de;
    first_stage_entry_execution_ = result;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_illegal_exception;
    return result;
}

void MillenniumAmigaBootstrapRelocatorSession::observe_overread_byte(
    const std::uint32_t instruction_address, const std::uint32_t source_address,
    const std::uint8_t value) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_overread_byte
        || instruction_address != 0x70036 || source_address != 0x70400) {
        throw std::runtime_error("Detached Millennium Amiga bootstrap over-read");
    }
    copy_effects_.push_back({0x70036, 0x70400, 0x66400, value});
    final_a3_ = 0x66401;
    final_a5_ = 0x70401;
    final_d1_ = 0xffff;
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_terminal_jump;
}

void MillenniumAmigaBootstrapRelocatorSession::advance_unknown_overread() {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_overread_byte
        || copy_effects_.empty() || copy_effects_.back().source_address!=0x703ff
        || copy_effects_.back().destination_address!=0x663ff)
        throw std::runtime_error("Detached Millennium Amiga unknown over-read");
    final_a3_=0x66401;
    final_a5_=0x70401;
    final_d1_=0xffff;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_terminal_jump;
}

void MillenniumAmigaBootstrapRelocatorSession::observe_terminal_jump(
    const std::uint32_t instruction_address, const std::uint32_t target_address) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_terminal_jump
        || instruction_address != 0x7003c || target_address != 0x6629e) {
        throw std::runtime_error("Detached Millennium Amiga bootstrap terminal jump");
    }
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_setup_call_return;
}

void MillenniumAmigaBootstrapRelocatorSession::observe_setup_call_return(
    const std::uint32_t instruction_address, const std::uint32_t target_address) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_setup_call_return
        || instruction_address != 0x662b2 || target_address != 0x66128) {
        throw std::runtime_error("Detached Millennium Amiga setup-call return");
    }
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_first_read_return;
}

MillenniumAmigaBootSetupPrefix
MillenniumAmigaBootstrapRelocatorSession::execute_boot_setup_prefix(
    const std::uint32_t request, const bool owned_request) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_setup_call_return
        || copy_effects_.size()!=974)
        throw std::runtime_error("Detached Millennium Amiga boot setup prefix");
    std::vector<std::uint8_t> copied;
    copied.reserve(copy_effects_.size());
    for (std::size_t i=0;i<copy_effects_.size();++i) {
        const auto& effect=copy_effects_[i];
        if (effect.destination_address!=0x66032+i)
            throw std::runtime_error("Detached Millennium Amiga boot source");
        copied.push_back(effect.value);
    }
    const auto prefix=millennium_amiga_boot_setup_prefix(copied,0x6629e,request,owned_request);
    if (!prefix) throw std::runtime_error("Unsupported Millennium Amiga boot setup prefix");
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_setup_exec_base;
    return *prefix;
}

MillenniumAmigaBootMotorReturn
MillenniumAmigaBootstrapRelocatorSession::execute_boot_motor_return(
    const MillenniumAmigaBootSetupPrefix& prefix,const bool request_fields_owned,
    const bool virtual_trackdisk_open) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_setup_exec_base)
        throw std::runtime_error("Detached Millennium Amiga boot motor return");
    std::vector<std::uint8_t> copied;
    copied.reserve(copy_effects_.size());
    for (const auto& effect:copy_effects_) copied.push_back(effect.value);
    const auto result=millennium_amiga_boot_motor_return(
        copied,prefix,request_fields_owned,virtual_trackdisk_open);
    if (!result) throw std::runtime_error("Unsupported Millennium Amiga boot motor return");
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_first_read_call;
    return *result;
}

MillenniumAmigaBootReadPlan
MillenniumAmigaBootstrapRelocatorSession::execute_boot_read(
    const MillenniumAmigaBootMotorReturn& motor,const std::uint32_t request_generation,
    const std::uint32_t mounted_generation,const bool request_owned,
    const bool destination_unowned) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_first_read_call)
        throw std::runtime_error("Detached Millennium Amiga boot read");
    std::vector<std::uint8_t> copied;
    copied.reserve(copy_effects_.size());
    for (const auto& effect:copy_effects_) copied.push_back(effect.value);
    const auto plan=millennium_amiga_boot_read_plan(copied,motor,first_stage_bytes_,
        request_generation,mounted_generation,request_owned,destination_unowned);
    if (!plan) throw std::runtime_error("Unsupported Millennium Amiga boot read");
    boot_read_plan_=*plan;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_motor_off;
    return *plan;
}

MillenniumAmigaBootMotorOff
MillenniumAmigaBootstrapRelocatorSession::execute_boot_motor_off(
    const MillenniumAmigaBootReadPlan& read,const std::uint32_t mounted_generation,
    const bool request_owned,const bool transfer_complete,const bool virtual_motor_on) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_motor_off)
        throw std::runtime_error("Detached Millennium Amiga motor-off");
    std::vector<std::uint8_t> copied;
    copied.reserve(copy_effects_.size());
    for (const auto& effect:copy_effects_) copied.push_back(effect.value);
    const auto result=millennium_amiga_boot_motor_off(copied,read,mounted_generation,
        request_owned,transfer_complete,virtual_motor_on);
    if (!result) throw std::runtime_error("Unsupported Millennium Amiga motor-off");
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_stack_pointer;
    return *result;
}

MillenniumAmigaBootStackTransfer
MillenniumAmigaBootstrapRelocatorSession::execute_boot_stack_transfer(
    const MillenniumAmigaBootMotorOff& motor,const std::uint32_t initial_sp,
    const bool stack_unowned,const bool request_owned) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_stack_pointer)
        throw std::runtime_error("Detached Millennium Amiga boot stack");
    std::vector<std::uint8_t> copied;
    copied.reserve(copy_effects_.size());
    for (const auto& effect:copy_effects_) copied.push_back(effect.value);
    const auto result=millennium_amiga_boot_stack_transfer(boot_block_bytes_,copied,
        motor,initial_sp,stack_unowned,request_owned);
    if (!result) throw std::runtime_error("Unsupported Millennium Amiga boot stack");
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_opaque_first_stage;
    return *result;
}

MillenniumAmigaBootStageSnapshot
MillenniumAmigaBootstrapRelocatorSession::execute_boot_stage_snapshot(
    const MillenniumAmigaBootStageEntry& entry,const bool owned_return_slot) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_opaque_first_stage)
        throw std::runtime_error("Detached Millennium Amiga boot snapshot");
    const auto result=millennium_amiga_boot_stage_snapshot(first_stage_bytes_,entry,owned_return_slot);
    if (!result) throw std::runtime_error("Unsupported Millennium Amiga boot snapshot");
    boot_stage_snapshot_=*result;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_vector_read;
    return *result;
}

MillenniumAmigaBootVectorInstall
MillenniumAmigaBootstrapRelocatorSession::execute_boot_vector_install(
    const std::optional<std::uint32_t> old_vector,const bool owned_stack_slot) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_vector_read
        || !boot_stage_snapshot_)
        throw std::runtime_error("Detached Millennium Amiga boot vector");
    const auto result=millennium_amiga_boot_vector_install(first_stage_bytes_,
        *boot_stage_snapshot_,old_vector,owned_stack_slot);
    if (!result) throw std::runtime_error("Unsupported Millennium Amiga boot vector");
    boot_vector_install_=*result;
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_illegal_exception;
    return *result;
}

MillenniumAmigaBootIllegalHandler
MillenniumAmigaBootstrapRelocatorSession::execute_boot_illegal_handler(
    const std::array<std::optional<std::uint32_t>,8>& words,
    const std::uint32_t supervisor_sp,const bool frame_unowned) {
    if (state_!=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_illegal_exception
        || !boot_vector_install_)
        throw std::runtime_error("Detached Millennium Amiga boot exception");
    const auto result=millennium_amiga_boot_illegal_handler(first_stage_bytes_,
        *boot_vector_install_,words,supervisor_sp,frame_unowned);
    if (!result) throw std::runtime_error("Unsupported Millennium Amiga boot exception");
    state_=MillenniumAmigaBootstrapRelocatorState::awaiting_boot_second_illegal_exception;
    return *result;
}

void MillenniumAmigaBootstrapRelocatorSession::observe_first_read_return(
    const std::uint32_t instruction_address, const std::uint32_t target_address,
    const std::uint8_t io_error) {
    if (state_ != MillenniumAmigaBootstrapRelocatorState::awaiting_first_read_return
        || instruction_address != 0x662cc || target_address != 0x661da
        || io_error != 0) {
        throw std::runtime_error("Detached Millennium Amiga first-read return");
    }
    state_ = MillenniumAmigaBootstrapRelocatorState::awaiting_opaque_first_stage;
}

} // namespace eon

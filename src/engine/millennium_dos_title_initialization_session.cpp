#include "engine/millennium_dos_title_initialization_session.hpp"

#include "data/millennium_dos_bitmap.hpp"
#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"
#include "engine/millennium_dos_video_function_six_clip_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_address_call_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_alignment_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_setup_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_plane_copy_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_lookup_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_prepare_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_register_select_session.hpp"
#include "engine/millennium_dos_title_library_read_eon_compatibility.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <limits>
#include <stdexcept>
#include <string>

namespace eon {
namespace {
constexpr std::array<std::uint16_t, 15> descriptor_cached_local_addresses{
    0x0e48, 0x010c, 0x010e, 0x133b, 0x0110, 0x0112, 0x1357, 0x1359,
    0x14df, 0x14e1, 0x1389, 0x138c, 0x138e, 0x0e4a, 0x0e4c};

std::optional<std::uint16_t> latest_local_word(
    const std::vector<MillenniumDosTitleInitializationMemoryEffect>& effects,
    const std::uint16_t offset) {
    for (auto it=effects.rbegin();it!=effects.rend();++it)
        if (!it->explicit_segment && it->segment == 0
            && it->width==MillenniumDosTitleInitializationEffectWidth::word
            && it->offset==offset) return it->value;
    return std::nullopt;
}

std::optional<std::uint16_t> latest_register_value(
    const std::vector<MillenniumDosTitleInitializationRegisterEffect>& effects,
    const std::string_view name) {
    for(auto it=effects.rbegin();it!=effects.rend();++it)
        if(it->register_name==name)return it->value;
    return std::nullopt;
}

std::optional<std::uint16_t> decoder_output_segment(
    const std::vector<MillenniumDosTitleInitializationMemoryEffect>& effects) {
    // $1407 loads ES:DI from $010c/$010e. The distinct $0110/$0112
    // destination belongs to later mode-specific processing.
    return latest_local_word(effects, 0x010e);
}
std::optional<std::uint8_t> find_owned_palette_byte(
    const std::vector<MillenniumDosTitleInitializationMemoryEffect>& effects,
    const std::uint16_t child_segment,const std::uint16_t address) {
    for(auto it=effects.rbegin();it!=effects.rend();++it){
        const auto segment=it->explicit_segment?it->segment:child_segment;
        if(segment!=child_segment)continue;
        if(it->offset==address)return static_cast<std::uint8_t>(it->value);
        if(it->width==MillenniumDosTitleInitializationEffectWidth::word
            &&static_cast<unsigned>(it->offset)+1U==address)
            return static_cast<std::uint8_t>(it->value>>8U);
    }
    return std::nullopt;
}
std::uint8_t owned_palette_byte(
    const std::vector<MillenniumDosTitleInitializationMemoryEffect>& effects,
    const std::uint16_t child_segment,const std::uint16_t address) {
    if (const auto value = find_owned_palette_byte(effects, child_segment, address))
        return *value;
    throw std::runtime_error("Missing owned Millennium DOS palette byte");
}
}

std::optional<std::uint16_t>
MillenniumDosTitleInitializationSession::descriptor_cached_local_word(
    const std::uint16_t address) const {
    if (!descriptor_loop_local_cache_enabled_) {
        return latest_local_word(memory_effects_, address);
    }
    for (std::size_t index = 0; index < descriptor_cached_local_addresses.size(); ++index) {
        if (descriptor_cached_local_addresses[index] == address) {
            return descriptor_loop_local_words_[index];
        }
    }
    return latest_local_word(memory_effects_, address);
}

std::optional<std::uint16_t>
MillenniumDosTitleInitializationSession::descriptor_cached_local_effect(
    const std::uint16_t address, const bool require_zero_segment) const {
    if (!descriptor_loop_local_cache_enabled_) {
        for (auto it = memory_effects_.rbegin(); it != memory_effects_.rend(); ++it) {
            if (!it->explicit_segment && it->offset == address
                && (!require_zero_segment || it->segment == 0)) {
                return it->value;
            }
        }
        return std::nullopt;
    }
    for (std::size_t index = 0; index < descriptor_cached_local_addresses.size(); ++index) {
        if (descriptor_cached_local_addresses[index] == address) {
            return require_zero_segment
                ? descriptor_loop_local_zero_segment_effects_[index]
                : descriptor_loop_local_effects_[index];
        }
    }
    for (auto it = memory_effects_.rbegin(); it != memory_effects_.rend(); ++it) {
        if (!it->explicit_segment && it->offset == address
            && (!require_zero_segment || it->segment == 0)) {
            return it->value;
        }
    }
    return std::nullopt;
}

void MillenniumDosTitleInitializationSession::advance_owned_descriptor_loop_caller(
    const std::uint64_t sequence, const NativeRuntimeMemory& memory) {
    if (!descriptor_loop_owned_ || descriptor_loop_driving_
        || descriptor_loop_iteration_ != 37
        || state_ != MillenniumDosTitleInitializationState::descriptor_loop_complete_boundary
        || continuation_address_ != 0x1967
        || last_sequence_ == std::numeric_limits<std::uint64_t>::max()
        || sequence != last_sequence_ + 1)
        throw std::runtime_error("Detached Millennium DOS owned descriptor caller");
    const auto low = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        child_code_segment_, 0x1896});
    const auto high = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        child_code_segment_, 0x1897});
    if (!low || !high)
        throw std::runtime_error("Missing Millennium DOS owned title wait word");
    const auto word = static_cast<std::uint16_t>(*low | (*high << 8U));
    const auto count = static_cast<std::uint16_t>(word >> 1U);
    auto next = *this;
    next.effects_.insert(next.effects_.end(), {{0x1c20,"AX",word},
        {0x1c23,"AX",count},{0x1931,"CX",count},{0x1934,"AX",0x0013}});
    next.eon_draw_outer_cx_initial_ = count;
    next.eon_draw_outer_cx_remaining_ = count;
    next.eon_draw_outer_pass_count_ = 0;
    next.eon_draw_outer_loop_completed_ = false;
    next.eon_draw_outer_pass_base_ = 0;
    next.eon_draw_outer_terminal_address_ = 0x1c28;
    // The call and wrapper save registers on the guest stack; their storage
    // is not modeled. Function $13 has no established record-pointer ABI.
    next.boundary_ = {0x1937,0x0122,0x0127,0x91,0x0013,0,0,false,false};
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x0127;
    next.state_ = MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary;
    *this = std::move(next);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_descriptor_retrace(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const MillenniumDosTitleEgaRetraceEonResult& result) {
    const auto& interrupt = result.interrupt;
    const bool ports_match = interrupt.port_reads.size() == 2
        && interrupt.port_reads[0].sequence != 0
        && interrupt.port_reads[0].instruction_address == 0x0d3a
        && interrupt.port_reads[0].port_address == 0x03da
        && (interrupt.port_reads[0].value & 0x08U) == 0
        && interrupt.port_reads[1].sequence == interrupt.port_reads[0].sequence + 1U
        && interrupt.port_reads[1].instruction_address == 0x0d3f
        && interrupt.port_reads[1].port_address == 0x03da
        && (interrupt.port_reads[1].value & 0x08U) != 0;
    if (state_ != MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary
        || sequence != last_sequence_ + 1U || expected_generation == 0
        || result.generation != expected_generation || result.host_vblank_tick == 0
        || result.host_vblank_tick <= last_eon_ega_retrace_tick_
        || result.provenance != MillenniumDosTitleEgaRetraceEonProvenance::host_display_tick
        || continuation_address_ != 0x0127 || boundary_.call_address != 0x1937
        || boundary_.wrapper_address != 0x0122 || boundary_.interrupt_address != 0x0127
        || boundary_.interrupt != 0x91 || boundary_.function != 0x0013
        || boundary_.result_observed || interrupt.ax != 0x0008
        || eon_draw_outer_cx_initial_ == 0 || eon_draw_outer_cx_initial_ > 32U
        || eon_draw_outer_cx_remaining_ == 0
        || eon_draw_outer_cx_remaining_ > eon_draw_outer_cx_initial_
        || eon_draw_outer_loop_completed_
        || interrupt.dx != 0x03da || interrupt.di != 0x0026 || interrupt.ds == 0
        || interrupt.return_ip != 0x0129 || interrupt.return_cs != child_code_segment_
        || !ports_match) {
        throw std::runtime_error("Detached Eon EGA title retrace return");
    }

    // Hash-verified TITLES.EXE $0122 pushes DS/SI/DI/BP/ES, executes INT $91,
    // pops ES/BP/DI/SI/DS and RETs. The caller CALL at $1937 contributes the
    // return word $193a. IRET plus those pops/RET balance the wrapper's stack
    // delta, but this summary intentionally does not store or invent SS:SP
    // values or stack bytes.
    eon_ega_retrace_result_ = result;
    continuation_address_ = 0x193a;
    last_sequence_ = sequence;
    last_eon_ega_retrace_tick_ = result.host_vblank_tick;
    state_ = MillenniumDosTitleInitializationState::descriptor_loop_draw_helper_boundary;
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_mcga_descriptor_retrace(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const MillenniumDosTitleEgaRetraceEonResult& result) {
    const auto& interrupt = result.interrupt;
    const auto& reads = interrupt.port_reads;
    if (state_ != MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary
        || sequence != last_sequence_ + 1U || !expected_generation
        || result.generation != expected_generation || !result.host_vblank_tick
        || result.host_vblank_tick <= last_eon_mcga_retrace_tick_
        || result.provenance != MillenniumDosTitleEgaRetraceEonProvenance::host_display_tick
        || continuation_address_ != 0x0127 || boundary_.call_address != 0x1937
        || boundary_.wrapper_address != 0x0122 || boundary_.interrupt_address != 0x0127
        || boundary_.interrupt != 0x91 || boundary_.function != 0x0013 || boundary_.result_observed
        || interrupt.ax != 0x0008 || interrupt.dx != 0x03da || interrupt.di != 0x0026
        || !interrupt.ds || interrupt.return_ip != 0x0129
        || interrupt.return_cs != child_code_segment_
        || interrupt.memory_effects.size() != 1
        || interrupt.memory_effects[0].instruction_address != 0x0012
        || interrupt.memory_effects[0].segment != interrupt.ds
        || interrupt.memory_effects[0].offset != 0x01e4 || interrupt.memory_effects[0].value != 0
        || reads.size() != 2 || !reads[0].sequence
        || reads[0].instruction_address != 0x0908 || reads[0].port_address != 0x03da
        || (reads[0].value & 8U) || reads[1].sequence != reads[0].sequence + 1U
        || reads[1].instruction_address != 0x090d || reads[1].port_address != 0x03da
        || !(reads[1].value & 8U))
        throw std::runtime_error("Detached Eon MCGA title retrace return");
    // The verified wrapper restores its saved registers and returns to $193a.
    // Stop before the distinct MCGA draw helper.
    eon_mcga_retrace_result_ = result;
    last_eon_mcga_retrace_tick_ = result.host_vblank_tick;
    continuation_address_ = 0x193a;
    last_sequence_ = sequence;
    state_ = MillenniumDosTitleInitializationState::descriptor_loop_draw_helper_boundary;
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_mcga_loop_tail(
    const std::uint64_t sequence, const std::uint64_t generation,
    const std::span<const std::uint8_t> titles, const std::span<const std::uint8_t> driver) {
    if (state_ != MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary
        || sequence != last_sequence_ + 1U || !generation || !eon_mcga_draw_prefix_
        || eon_mcga_draw_prefix_->generation != generation || !eon_mcga_draw_
        || ((!eon_mcga_draw_->overlay_registers || !eon_mcga_draw_bytes_)
            && !(eon_mcga_draw_->copy_loop && eon_mcga_draw_bytes_
                && eon_mcga_draw_->caller_return_ip == 0x1767)
            && !(eon_mcga_draw_->caller_return_ip == 0x1767 && eon_mcga_helper_
                && eon_mcga_helper_->carry && !eon_mcga_draw_bytes_))
        || !eon_mcga_dispatch_setup_ || !eon_mcga_helper_ || eon_mcga_loop_tail_
        || titles.size() != 7022 || to_hex(sha256(titles))
            != "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6"
        || driver.size() != 4366 || to_hex(sha256(driver))
            != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228"
        || driver[0x07c6] != 0xc3 || titles[0x1664] != 0xe8
        || titles[0x1829] != 0x5e || titles[0x182a] != 0x59)
        throw std::runtime_error("Detached MCGA title draw-loop return");
    const auto& setup = eon_mcga_dispatch_setup_->initial_registers;
    const auto overlay_ss = eon_mcga_draw_->overlay_registers
        ? eon_mcga_draw_->overlay_registers->ss : setup.ss;
    const auto overlay_sp = eon_mcga_draw_->overlay_registers
        ? eon_mcga_draw_->overlay_registers->sp : setup.sp;
    if (overlay_ss != child_code_segment_ || setup.ss != child_code_segment_
        || setup.sp != static_cast<std::uint16_t>(
            (eon_mcga_draw_prefix_->loading_glyph || eon_mcga_completed_passes_ + eon_draw_outer_pass_base_ >= 5
                ? 0xd9f6U : 0xd9f8U) - 2U - 10U - 6U - 2U)
        || (eon_mcga_draw_->overlay_registers && (overlay_sp != setup.sp
            || eon_mcga_draw_->instruction_boundary != 0x07b5))
        || (eon_mcga_draw_->copy_loop && eon_mcga_draw_->instruction_boundary != 0x079c
            && eon_mcga_draw_->instruction_boundary != 0x07b4)
        || (!eon_mcga_draw_->overlay_registers && !eon_mcga_draw_->copy_loop
            && eon_mcga_draw_->instruction_boundary != 0x07a0))
        throw std::runtime_error("MCGA title draw-loop shadow stack is detached: ss="
            + std::to_string(overlay_ss) + " setup_ss=" + std::to_string(setup.ss)
            + " cs=" + std::to_string(child_code_segment_) + " sp=" + std::to_string(overlay_sp)
            + " setup_sp=" + std::to_string(setup.sp));
    // $07c6 RET, dispatcher IRET, wrapper pops/RET and helper RET
    // restore the caller frame at $1929. The stack is Eon's COM policy.
    const auto call_sp = static_cast<std::uint16_t>(
        eon_mcga_draw_prefix_->loading_glyph || eon_mcga_completed_passes_ + eon_draw_outer_pass_base_ >= 5 ? 0xd9f6 : 0xd9f8);
    const auto loop_sp = static_cast<std::uint16_t>(call_sp + 2U);
    if (eon_mcga_draw_prefix_->loading_glyph) {
        const auto index = eon_loading_string_next_glyph_index_;
        if (index >= 15U || eon_mcga_draw_prefix_->selector_address != 0x1884U + index)
            throw std::runtime_error("Detached MCGA loading glyph return");
        eon_mcga_loop_tail_ = MillenniumDosTitleMcgaLoopTail{
            static_cast<std::uint16_t>(0x1885U + index), static_cast<std::uint16_t>(15U - index),
            static_cast<std::uint16_t>(0x1885U + index), static_cast<std::uint16_t>(14U - index),
            call_sp, 0xda00U, static_cast<std::uint16_t>(index == 14U ? 0x18f0U : 0x18bdU)};
        ++eon_loading_string_next_glyph_index_;
        last_sequence_ = sequence;
        continuation_address_ = eon_mcga_loop_tail_->next_ip;
        state_ = index == 14U
            ? MillenniumDosTitleInitializationState::descriptor_loop_loading_string_terminator_boundary
            : MillenniumDosTitleInitializationState::descriptor_loop_loading_string_boundary;
        return;
    }
    if (eon_mcga_completed_rows_ >= 15 || eon_mcga_completed_passes_ >= eon_draw_outer_cx_initial_)
        throw std::runtime_error("MCGA title loop exceeds admitted bounds");
    const auto si = static_cast<std::uint16_t>(0x1768U + 4U * eon_mcga_completed_rows_);
    const auto cx = static_cast<std::uint16_t>(15U - eon_mcga_completed_rows_);
    eon_mcga_loop_tail_ = MillenniumDosTitleMcgaLoopTail{
        si, cx, static_cast<std::uint16_t>(si + 4U), static_cast<std::uint16_t>(cx - 1U),
        call_sp, static_cast<std::uint16_t>(loop_sp + 4U),
        static_cast<std::uint16_t>(cx == 1 ? 0x1930 : 0x191f)};
    ++eon_mcga_completed_rows_;
    last_sequence_ = sequence;
    continuation_address_ = eon_mcga_loop_tail_->next_ip;
    if (cx == 1) {
        ++eon_mcga_completed_passes_;
        ++eon_draw_outer_pass_count_;
        eon_mcga_completed_rows_ = 0;
        if (!eon_draw_outer_cx_remaining_)
            throw std::runtime_error("MCGA title outer loop has no owned counter");
        --eon_draw_outer_cx_remaining_;
        if (!eon_draw_outer_cx_remaining_) {
            eon_draw_outer_loop_completed_ = true;
            state_ = MillenniumDosTitleInitializationState::descriptor_loop_outer_wait_complete_boundary;
            continuation_address_ = eon_draw_outer_terminal_address_;
            return;
        }
        state_ = MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary;
        boundary_ = {0x1937,0x0122,0x0127,0x91,0x0013,0,0,false,false};
        continuation_address_ = 0x0127;
    } else {
        state_ = MillenniumDosTitleInitializationState::descriptor_loop_draw_helper_boundary;
    }
}

void MillenniumDosTitleInitializationSession::record_eon_mcga_draw(
    const MillenniumDosVideoFunctionSixMcgaCallerOutcome& draw, const std::uint64_t bytes) {
    if (!eon_mcga_helper_ || eon_mcga_draw_
        || state_ != MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary
        || (draw.caller_return_ip && *draw.caller_return_ip != 0x1767)
        || (!draw.caller_return_ip && !draw.overlay_registers))
        throw std::runtime_error("Detached MCGA title draw return");
    eon_mcga_draw_ = draw;
    eon_mcga_draw_bytes_ = bytes;
}

void MillenniumDosTitleInitializationSession::record_eon_mcga_helper(
    const MillenniumDosVideoFunctionSixMcgaHelperOutcome& helper) {
    if (!eon_mcga_dispatch_setup_ || eon_mcga_helper_
        || helper.return_ip != 0x0772
        || helper.initial_ax != eon_mcga_dispatch_setup_->final_registers.ax
        || helper.initial_sp != static_cast<std::uint16_t>(
            eon_mcga_dispatch_setup_->final_registers.sp - 2U))
        throw std::runtime_error("Detached MCGA title helper return");
    eon_mcga_helper_ = helper;
}

void MillenniumDosTitleInitializationSession::record_eon_mcga_dispatch_setup(
    const MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome& setup) {
    if (state_ != MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary
        || !eon_mcga_draw_prefix_ || eon_mcga_dispatch_setup_
        || setup.initial_registers.bx != 0x1349
        || setup.initial_registers.ax != eon_mcga_draw_prefix_->height
        || setup.initial_registers.es != child_code_segment_)
        throw std::runtime_error("Detached MCGA title dispatch setup");
    eon_mcga_dispatch_setup_ = setup;
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_mcga_draw_prefix(
    const std::uint64_t sequence, const std::uint64_t generation,
    const std::span<const std::uint8_t> titles, NativeRuntimeMemory& memory) {
    const bool first_row = eon_mcga_completed_rows_ == 0;
    if (state_ != MillenniumDosTitleInitializationState::descriptor_loop_draw_helper_boundary
        || continuation_address_ != (first_row ? 0x193a : 0x191f) || sequence != last_sequence_ + 1U
        || !generation || !eon_mcga_retrace_result_
        || eon_mcga_retrace_result_->generation != generation
        || (eon_mcga_draw_prefix_ && !eon_mcga_loop_tail_)
        || eon_mcga_completed_rows_ >= 15 || eon_mcga_completed_passes_ >= eon_draw_outer_cx_initial_
        || titles.size() != 7022 || to_hex(sha256(titles))
            != "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6")
        throw std::runtime_error("Detached MCGA title draw prefix");
    const auto byte = [&](std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(child_code_segment_, offset);
        if (!value) throw std::runtime_error("MCGA title draw input is not owned");
        return *value;
    };
    const auto word = [&](std::uint16_t offset) {
        if (offset == 0xffffU) throw std::runtime_error("MCGA title draw word wraps");
        return static_cast<std::uint16_t>(byte(offset) | (unsigned(byte(offset + 1U)) << 8U));
    };
    const auto timer = word(0x1181);
    const auto selector_state = word(0x18f7);
    const auto selector_address = static_cast<std::uint16_t>((timer + selector_state) & 0x03ffU);
    const auto raw = byte(selector_address);
    auto selector = static_cast<std::uint8_t>(raw & 0x3fU);
    while (selector >= 0x24U) selector = static_cast<std::uint8_t>(selector - 0x18U);
    ++selector;
    const auto row = static_cast<std::uint16_t>(0x1768U + 4U * eon_mcga_completed_rows_);
    for (unsigned i = 0; i < 4; ++i)
        if (byte(static_cast<std::uint16_t>(row + i)) != titles[0x1668U + 4U * eon_mcga_completed_rows_ + i])
            throw std::runtime_error("MCGA title draw row differs from source");
    const auto first = word(row), second = word(row + 2U);
    const auto width = word(0x1357), height = word(0x1359);
    const auto displacement = static_cast<std::uint16_t>(selector * 0x0170U);
    NativeRuntimeEffectBatch batch{"millennium-title-mcga-draw-prefix-"
        + std::to_string(generation) + "-" + std::to_string(sequence), true, {}};
    const auto put = [&](std::uint16_t offset, std::uint16_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, child_code_segment_, offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x18f7, selector_address);
    put(0x1341, displacement);
    put(0x1351, first);
    put(0x134f, second);
    put(0x133d, width);
    put(0x133f, height);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    eon_mcga_dispatch_setup_.reset();
    eon_mcga_helper_.reset();
    eon_mcga_draw_.reset();
    eon_mcga_draw_bytes_ = 0;
    eon_mcga_loop_tail_.reset();
    eon_mcga_draw_prefix_ = MillenniumDosTitleMcgaDrawPrefix{
        generation, sequence, eon_mcga_completed_passes_ + eon_draw_outer_pass_base_, selector_address, displacement,
        selector, first, second, width, height};
    boundary_ = {0x1764, 0x0122, 0x0127, 0x91, 0x0006,
        child_code_segment_, 0x1349, false, false};
    continuation_address_ = 0x1764;
    last_sequence_ = sequence;
    state_ = MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary;
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_mcga_loading_glyph_prefix(
    const std::uint64_t sequence, const std::uint64_t generation,
    const std::span<const std::uint8_t> titles, NativeRuntimeMemory& memory) {
    const auto index = eon_loading_string_next_glyph_index_;
    if (sequence != last_sequence_ + 1U || !generation || !eon_mcga_retrace_result_
        || eon_mcga_retrace_result_->generation != generation || index >= 15U
        || state_ != MillenniumDosTitleInitializationState::descriptor_loop_loading_string_boundary
        || continuation_address_ != (index ? 0x18bdU : 0x18b7U)
        || titles.size() != 7022U || to_hex(sha256(titles))
            != "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6"
        || to_hex(sha256(titles.subspan(0x17b7, 0x40)))
            != "5dd6c91b71a610f979519a1e500f906aff34cdc707fabef9688ebb1526e83927")
        throw std::runtime_error("Detached MCGA loading glyph");
    const auto byte = [&](std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(child_code_segment_, offset);
        if (!value) throw std::runtime_error("MCGA loading glyph byte is not owned");
        return *value;
    };
    const auto word = [&](std::uint16_t offset) {
        return static_cast<std::uint16_t>(byte(offset) | (unsigned(byte(offset + 1U)) << 8U));
    };
    const auto address = static_cast<std::uint16_t>(0x1884U + index);
    const auto character = byte(address);
    if (character != titles[0x1784U + index])
        throw std::runtime_error("MCGA loading glyph differs from source");
    unsigned selector;
    if (character == 0x20U) selector = 1U;
    else if (character >= 0x41U && character <= 0x5aU) selector = character - 0x41U + 2U;
    else if (character >= 0x30U && character <= 0x39U) selector = character - 0x30U + 0x1cU;
    else throw std::runtime_error("Unsupported MCGA loading glyph");
    const auto row = static_cast<std::uint16_t>(0x1768U + 4U * index);
    for (unsigned i = 0; i < 4; ++i)
        if (byte(static_cast<std::uint16_t>(row + i)) != titles[0x1668U + 4U * index + i])
            throw std::runtime_error("MCGA loading glyph row differs from source");
    const auto first = word(row), second = word(row + 2U);
    const auto width = word(0x1357), height = word(0x1359);
    const auto displacement = static_cast<std::uint16_t>(selector * 0x0170U);
    NativeRuntimeEffectBatch batch{"millennium-title-mcga-glyph-"
        + std::to_string(generation) + "-" + std::to_string(sequence), true, {}};
    const auto put = [&](std::uint16_t offset, std::uint16_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, child_code_segment_, offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x1341, displacement); put(0x1351, first); put(0x134f, second);
    put(0x133d, width); put(0x133f, height);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    eon_mcga_dispatch_setup_.reset(); eon_mcga_helper_.reset(); eon_mcga_draw_.reset();
    eon_mcga_draw_bytes_ = 0; eon_mcga_loop_tail_.reset();
    eon_mcga_draw_prefix_ = MillenniumDosTitleMcgaDrawPrefix{
        generation, sequence, index, address, displacement, static_cast<std::uint8_t>(selector),
        first, second, width, height, true};
    boundary_ = {0x1764, 0x0122, 0x0127, 0x91, 0x0006,
        child_code_segment_, 0x1349, false, false};
    continuation_address_ = 0x1764;
    last_sequence_ = sequence;
    state_ = MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary;
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_post_input_call(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable) {
    constexpr std::string_view expected_title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::size_t call_offset = 0x1868;
    constexpr std::size_t call_size = 7;
    constexpr std::string_view expected_call_sha =
        "964b6704df7b2a452669a3a4acbf934eaea023fc29343430e70b02b62c0d888f";
    if (sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::
            descriptor_loop_outer_wait_complete_boundary
        || continuation_address_ != 0x1c28 || !eon_draw_outer_loop_completed_
        || eon_draw_outer_pass_count_ != 5U
        || exact_titles_executable.size() != 7022U
        || to_hex(sha256(exact_titles_executable)) != expected_title_sha
        || call_offset > exact_titles_executable.size()
        || call_size > exact_titles_executable.size() - call_offset
        || to_hex(sha256(exact_titles_executable.subspan(call_offset, call_size)))
            != expected_call_sha
        || exact_titles_executable[call_offset] != 0xb8
        || exact_titles_executable[call_offset + 1U] != 0x05
        || exact_titles_executable[call_offset + 2U] != 0x00
        || exact_titles_executable[call_offset + 3U] != 0xe8
        || exact_titles_executable[call_offset + 4U] != 0xc3
        || exact_titles_executable[call_offset + 5U] != 0xff
        || exact_titles_executable[call_offset + 6U] != 0x0e) {
        throw std::runtime_error("Millennium EGA post-input call does not match the owned $1968 boundary");
    }
    auto next = *this;
    next.effects_.insert(next.effects_.end(), {{0x1968,"AX",0x0005},
        {0x196b,"CALL_TARGET",0x1931},{0x196e,"RETURN_IP",0x196e}});
    next.eon_draw_outer_cx_initial_ = 5;
    next.eon_draw_outer_cx_remaining_ = 5;
    next.eon_draw_outer_pass_base_ = static_cast<std::uint16_t>(
        eon_draw_outer_pass_base_ + eon_draw_outer_pass_count_);
    next.eon_draw_outer_pass_count_ = 0;
    next.eon_draw_outer_loop_completed_ = false;
    next.eon_draw_outer_terminal_address_ = 0x196e;
    next.eon_ega_draw_caller_.reset();
    next.boundary_ = {0x1937,0x0122,0x0127,0x91,0x0013,0,0,false,false};
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x0127;
    next.state_ = MillenniumDosTitleInitializationState::
        descriptor_loop_wait_private_interrupt_boundary;
    *this = std::move(next);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_mcga_post_input_call(
    const std::uint64_t sequence, const std::span<const std::uint8_t> titles) {
    if (!eon_mcga_retrace_result_ || eon_mcga_completed_passes_ != 5
        || eon_mcga_completed_rows_ != 0 || !eon_draw_outer_loop_completed_)
        throw std::runtime_error("MCGA title input requires the completed initial draw");
    // Both adapters share the exact title instruction at $1968. The callee
    // starts the same five-pass loop with a separate MCGA draw backend.
    advance_eon_owned_ega_post_input_call(sequence, titles);
    eon_mcga_completed_passes_ = 0;
    eon_mcga_completed_rows_ = 0;
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_loading_string_setup(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable, const bool mcga) {
    constexpr std::string_view expected_title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::size_t setup_offset = 0x186e;
    constexpr std::size_t setup_size = 8;
    constexpr std::string_view expected_setup_sha =
        "07622f2d714f7dada4dfeef5e27f3d195c771edd7298b7ae08fb0cf586a51932";
    constexpr std::size_t text_offset = 0x1784;
    constexpr std::size_t text_size = 16;
    constexpr std::string_view expected_text_sha =
        "1db412f70481caefc39f1fd0d330b05cef0638ce34735f44d6ec56e7b2318594";
    if (sequence != last_sequence_ + 1U)
        throw std::runtime_error("Millennium EGA loading-string setup sequence is detached");
    if (state_ != MillenniumDosTitleInitializationState::
            descriptor_loop_outer_wait_complete_boundary
        || continuation_address_ != 0x196e
        || !eon_draw_outer_loop_completed_
        || eon_draw_outer_terminal_address_ != 0x196e
        || eon_draw_outer_pass_count_ != 5U
        || (mcga ? (eon_mcga_completed_passes_ != 5U || eon_mcga_completed_rows_ != 0U
                    || eon_draw_outer_pass_base_ != 5U)
                 : eon_ega_draw_rows_.size() < 150U))
        throw std::runtime_error("Millennium EGA loading-string setup boundary mismatch: state="
            + std::to_string(static_cast<unsigned>(state_)) + " ip="
            + std::to_string(continuation_address_) + " complete="
            + std::to_string(eon_draw_outer_loop_completed_) + " terminal="
            + std::to_string(eon_draw_outer_terminal_address_) + " passes="
            + std::to_string(eon_draw_outer_pass_count_) + " rows="
            + std::to_string(eon_ega_draw_rows_.size()));
    if (exact_titles_executable.size() != 7022U
        || to_hex(sha256(exact_titles_executable)) != expected_title_sha
        || to_hex(sha256(exact_titles_executable.subspan(setup_offset, setup_size)))
            != expected_setup_sha
        || to_hex(sha256(exact_titles_executable.subspan(text_offset, text_size)))
            != expected_text_sha
        || exact_titles_executable[setup_offset] != 0x0eU
        || exact_titles_executable[setup_offset + 1U] != 0x1fU
        || exact_titles_executable[setup_offset + 2U] != 0xbeU
        || exact_titles_executable[setup_offset + 3U] != 0x84U
        || exact_titles_executable[setup_offset + 4U] != 0x18U
        || exact_titles_executable[setup_offset + 5U] != 0xe9U
        || exact_titles_executable[setup_offset + 6U] != 0x41U
        || exact_titles_executable[setup_offset + 7U] != 0xffU) {
        throw std::runtime_error("Millennium EGA loading-string setup media identity mismatch");
    }
    auto next = *this;
    next.effects_.insert(next.effects_.end(), {{0x196f,"DS",child_code_segment_},
        {0x1970,"SI",0x1884},{0x1973,"JMP_TARGET",0x18b7}});
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x18b7;
    next.state_ = MillenniumDosTitleInitializationState::
        descriptor_loop_loading_string_boundary;
    next.eon_loading_string_next_glyph_index_ = 0;
    next.eon_ega_loading_glyphs_.clear();
    next.eon_ega_draw_caller_.reset();
    *this = std::move(next);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_loading_string_terminator(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable,
    NativeRuntimeMemory& runtime_memory, const bool mcga) {
    constexpr std::string_view expected_title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view expected_helper_sha =
        "5dd6c91b71a610f979519a1e500f906aff34cdc707fabef9688ebb1526e83927";
    constexpr std::string_view expected_string_sha =
        "1db412f70481caefc39f1fd0d330b05cef0638ce34735f44d6ec56e7b2318594";
    if (sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::
            descriptor_loop_loading_string_terminator_boundary
        || continuation_address_ != 0x18f0
        || eon_loading_string_next_glyph_index_ != 15U
        || (mcga ? (!eon_mcga_draw_prefix_ || !eon_mcga_draw_prefix_->loading_glyph
                    || !eon_mcga_loop_tail_ || eon_mcga_loop_tail_->next_ip != 0x18f0U
                    || eon_mcga_loop_tail_->next_sp != 0xda00U)
                 : (eon_ega_loading_glyphs_.size() != 15U
                    || !eon_ega_draw_caller_ || !eon_ega_draw_caller_->loading_string_glyph
                    || eon_ega_draw_caller_->loading_string_glyph_index != 14U
                    || eon_ega_draw_caller_->eon_draw_loop_next_sp != 0xd9feU))
        || exact_titles_executable.size() != 7022U
        || to_hex(sha256(exact_titles_executable)) != expected_title_sha
        || to_hex(sha256(exact_titles_executable.subspan(0x17b7U,0x40U)))
            != expected_helper_sha
        || to_hex(sha256(exact_titles_executable.subspan(0x1784U,0x10U)))
            != expected_string_sha
        || exact_titles_executable[0x1784U + 15U] != 0x32U) {
        throw std::runtime_error("Detached Eon loading-string terminator boundary");
    }
    const auto trailing_byte = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        child_code_segment_,0x1893U});
    if (!trailing_byte || *trailing_byte != exact_titles_executable[0x1784U + 15U])
        throw std::runtime_error("Eon loading-string trailing byte is not owned in CS");

    auto next = *this;
    auto memory = runtime_memory;
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-eon-loading-string-terminator-"
            + std::to_string(child_code_segment_) + "-" + std::to_string(sequence), true,
        {{1,{NativeRuntimeAddressSpace::dos_segmented,child_code_segment_,0x1896U},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,0x0032U}}};
    const auto applied = memory.apply(batch);
    if (!applied.accepted)
        throw std::runtime_error("Eon loading-string terminator write failed: " + applied.error);
    next.memory_effects_.push_back({0x18f3,0x1896,
        MillenniumDosTitleInitializationEffectWidth::word,0x0032});
    next.effects_.insert(next.effects_.end(), {{0x18f0,"AX",0x0000},
        {0x18f2,"AL",0x0032},{0x18f3,"CS_WRITE16",0x0032},
        {0x18f6,"RET_TARGET",0x1c57},{0x18f6,"SP_BEFORE_RET",0xd9fe},
        {0x18f6,"SP_AFTER_RET",0xda00}});
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x1c57;
    next.state_ = MillenniumDosTitleInitializationState::
        descriptor_loop_loading_string_complete_boundary;
    *this = std::move(next);
    runtime_memory = std::move(memory);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_keyboard_vector_restore(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable,
    NativeRuntimeMemory& runtime_memory) {
    constexpr std::string_view title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view helper_sha =
        "1490ba4264b70dfa31df5941a3fc1e6c832a753160da9fdf5ff2f6870b3a2ff1";
    constexpr std::string_view caller_sha =
        "3d4256dce0fe0ae8ff2f484e5d8844233bd6c207ec0d8b5f6bcb6c62884be967";
    constexpr std::size_t helper_offset = 0x11c0U;
    constexpr std::size_t helper_size = 17U;
    constexpr std::size_t caller_offset = 0x1b57U;
    constexpr std::size_t caller_size = 19U;
    if (sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::
            descriptor_loop_loading_string_complete_boundary
        || continuation_address_ != 0x1c57U
        || !eon_keyboard_vector_policy_applied_
        || eon_keyboard_vector_restore_completed_
        || child_code_segment_ == 0
        || exact_titles_executable.size() != 7022U
        || to_hex(sha256(exact_titles_executable)) != title_sha
        || to_hex(sha256(exact_titles_executable.subspan(helper_offset, helper_size)))
            != helper_sha
        || to_hex(sha256(exact_titles_executable.subspan(caller_offset, caller_size)))
            != caller_sha
        || exact_titles_executable[helper_offset] != 0x0eU
        || exact_titles_executable[helper_offset + 1U] != 0x1fU
        || exact_titles_executable[helper_offset + 2U] != 0x33U
        || exact_titles_executable[helper_offset + 3U] != 0xc0U
        || exact_titles_executable[helper_offset + 4U] != 0x8eU
        || exact_titles_executable[helper_offset + 5U] != 0xc0U
        || exact_titles_executable[helper_offset + 6U] != 0xbfU
        || exact_titles_executable[helper_offset + 7U] != 0x24U
        || exact_titles_executable[helper_offset + 8U] != 0x00U
        || exact_titles_executable[helper_offset + 9U] != 0xbeU
        || exact_titles_executable[helper_offset + 10U] != 0x66U
        || exact_titles_executable[helper_offset + 11U] != 0x12U
        || exact_titles_executable[helper_offset + 12U] != 0xa5U
        || exact_titles_executable[helper_offset + 13U] != 0xa5U
        || exact_titles_executable[helper_offset + 14U] != 0x0eU
        || exact_titles_executable[helper_offset + 15U] != 0x07U
        || exact_titles_executable[helper_offset + 16U] != 0xc3U
        || exact_titles_executable[caller_offset] != 0xe8U
        || exact_titles_executable[caller_offset + 1U] != 0x66U
        || exact_titles_executable[caller_offset + 2U] != 0xf6U) {
        throw std::runtime_error("Detached Eon INT 9 vector restore at $1c57/$12c0");
    }

    const auto loaded_byte = [&runtime_memory, this](const std::uint16_t offset) {
        return runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            child_code_segment_, offset});
    };
    for (std::size_t index = 0; index < helper_size; ++index) {
        const auto address = static_cast<std::uint16_t>(0x12c0U + index);
        if (loaded_byte(address) != exact_titles_executable[helper_offset + index])
            throw std::runtime_error("INT 9 restore helper is not the loaded TITLES.EXE code");
    }
    for (std::size_t index = 0; index < caller_size; ++index) {
        const auto address = static_cast<std::uint16_t>(0x1c57U + index);
        if (loaded_byte(address) != exact_titles_executable[caller_offset + index])
            throw std::runtime_error("INT 9 restore caller is not the loaded TITLES.EXE code");
    }
    if (runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            std::uint16_t{0},0x24U}) != std::optional<std::uint8_t>{0x6aU}
        || runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            std::uint16_t{0},0x25U}) != std::optional<std::uint8_t>{0x12U}
        || runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            std::uint16_t{0},0x26U})
                != std::optional<std::uint8_t>{static_cast<std::uint8_t>(child_code_segment_)}
        || runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            std::uint16_t{0},0x27U})
                != std::optional<std::uint8_t>{static_cast<std::uint8_t>(child_code_segment_ >> 8U)}
        || loaded_byte(0x1266U) != std::optional<std::uint8_t>{0}
        || loaded_byte(0x1267U) != std::optional<std::uint8_t>{0}
        || loaded_byte(0x1268U) != std::optional<std::uint8_t>{0}
        || loaded_byte(0x1269U) != std::optional<std::uint8_t>{0}) {
        throw std::runtime_error("Eon INT 9 null-prior-vector state is detached");
    }

    auto next = *this;
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-eon-int9-vector-restore-"
            + std::to_string(child_code_segment_) + "-" + std::to_string(sequence), true, {}};
    for (std::size_t index = 0; index < 4U; ++index) {
        const auto value = loaded_byte(static_cast<std::uint16_t>(0x1266U + index));
        if (!value) throw std::runtime_error("Saved INT 9 vector byte is absent");
        batch.effects.push_back({index + 1U,
            {NativeRuntimeAddressSpace::dos_segmented,std::uint16_t{0},0x24U + index},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,*value});
        next.memory_effects_.push_back({static_cast<std::uint16_t>(0x12ccU + index),
            static_cast<std::uint16_t>(0x24U + index),
            MillenniumDosTitleInitializationEffectWidth::byte,*value,0,true});
    }
    auto memory = runtime_memory;
    const auto applied = memory.apply(batch);
    if (!applied.accepted)
        throw std::runtime_error("Eon INT 9 vector restore transaction failed: " + applied.error);
    next.effects_.insert(next.effects_.end(), {{0x12c0,"DS",child_code_segment_},
        {0x12c2,"AX",0},{0x12c4,"ES",0},{0x12c6,"DI",0x24},
        {0x12c9,"SI",0x1266},{0x12cc,"MOVSW_COUNT",2},
        {0x12ce,"ES",child_code_segment_},{0x12d0,"RET_TARGET",0x1c5a}});
    next.eon_keyboard_vector_restore_completed_ = true;
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x1c5aU;
    next.state_ = MillenniumDosTitleInitializationState::
        descriptor_loop_keyboard_vector_restored_boundary;
    *this = std::move(next);
    runtime_memory = std::move(memory);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_title_mouse_reset_prefix(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable,
    NativeRuntimeMemory& runtime_memory) {
    constexpr std::string_view title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view caller_sha =
        "3d4256dce0fe0ae8ff2f484e5d8844233bd6c207ec0d8b5f6bcb6c62884be967";
    constexpr std::size_t caller_offset = 0x1b57U;
    constexpr std::size_t caller_size = 19U;
    constexpr std::size_t prefix_offset = 0x1b5aU;
    constexpr std::size_t prefix_size = 10U;
    if (sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::
            descriptor_loop_keyboard_vector_restored_boundary
        || continuation_address_ != 0x1c5aU
        || !eon_keyboard_vector_restore_completed_
        || eon_title_exit_code_initialized_
        || eon_title_cleanup_stack_pointer_
        || child_code_segment_ == 0
        || exact_titles_executable.size() != 7022U
        || to_hex(sha256(exact_titles_executable)) != title_sha
        || to_hex(sha256(exact_titles_executable.subspan(caller_offset, caller_size)))
            != caller_sha
        || exact_titles_executable[prefix_offset] != 0x32U
        || exact_titles_executable[prefix_offset + 1U] != 0xc0U
        || exact_titles_executable[prefix_offset + 2U] != 0x2eU
        || exact_titles_executable[prefix_offset + 3U] != 0xa2U
        || exact_titles_executable[prefix_offset + 4U] != 0x0eU
        || exact_titles_executable[prefix_offset + 5U] != 0x1aU
        || exact_titles_executable[prefix_offset + 6U] != 0x8bU
        || exact_titles_executable[prefix_offset + 7U] != 0x26U
        || exact_titles_executable[prefix_offset + 8U] != 0xa0U
        || exact_titles_executable[prefix_offset + 9U] != 0x1aU) {
        throw std::runtime_error("Detached Eon title cleanup prefix at $1c5a");
    }
    const auto loaded_byte = [&runtime_memory, this](const std::uint16_t offset) {
        return runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            child_code_segment_, offset});
    };
    for (std::size_t index = 0; index < prefix_size; ++index) {
        const auto address = static_cast<std::uint16_t>(0x1c5aU + index);
        if (loaded_byte(address) != exact_titles_executable[prefix_offset + index])
            throw std::runtime_error("Title cleanup prefix is not the loaded TITLES.EXE code");
    }
    const auto stack_low = loaded_byte(0x1aa0U);
    const auto stack_high = loaded_byte(0x1aa1U);
    if (!stack_low || !stack_high)
        throw std::runtime_error("Title cleanup stack source is not initialized in CS");
    const auto stack_pointer = static_cast<std::uint16_t>(*stack_low
        | (static_cast<std::uint16_t>(*stack_high) << 8U));

    auto next = *this;
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-eon-cleanup-prefix-"
            + std::to_string(child_code_segment_) + "-" + std::to_string(sequence), true,
        {{1,{NativeRuntimeAddressSpace::dos_segmented,child_code_segment_,0x1a0eU},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,0}}};
    auto memory = runtime_memory;
    const auto applied = memory.apply(batch);
    if (!applied.accepted)
        throw std::runtime_error("Eon title cleanup prefix transaction failed: " + applied.error);
    next.memory_effects_.push_back({0x1c5cU,0x1a0eU,
        MillenniumDosTitleInitializationEffectWidth::byte,0});
    next.effects_.insert(next.effects_.end(), {{0x1c5a,"AX",0},
        {0x1c5c,"CS_WRITE8",0},{0x1c60,"SP",stack_pointer},
        {0x1c64,"CALL_TARGET",0x0916}});
    next.eon_title_exit_code_initialized_ = true;
    next.eon_title_cleanup_stack_pointer_ = stack_pointer;
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x1c64U;
    next.state_ = MillenniumDosTitleInitializationState::descriptor_loop_mouse_reset_boundary;
    *this = std::move(next);
    runtime_memory = std::move(memory);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_title_mouse_reset(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable,
    NativeRuntimeMemory& runtime_memory) {
    constexpr std::string_view title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view caller_sha =
        "d0981a03e0f8fdc9449e080668b7808952a48d0d3de4beb3a528ba5fc0f05951";
    constexpr std::string_view helper_sha =
        "1fa11af35ba33eb8ef863c4a498ef60618579302e404168c9b3fc78edb9f4cc3";
    constexpr std::size_t caller_offset = 0x1b54U;
    constexpr std::size_t caller_size = 22U;
    constexpr std::size_t helper_offset = 0x0816U;
    constexpr std::size_t helper_size = 6U;
    constexpr std::uint16_t eon_mouse_present_ax = 0xffffU;
    constexpr std::uint16_t eon_logical_mouse_buttons = 2U;
    if (sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::
            descriptor_loop_mouse_reset_boundary
        || continuation_address_ != 0x1c64U
        || !eon_title_exit_code_initialized_
        || eon_mouse_reset_completed_
        || !eon_title_cleanup_stack_pointer_
        || child_code_segment_ == 0
        || exact_titles_executable.size() != 7022U
        || to_hex(sha256(exact_titles_executable)) != title_sha
        || to_hex(sha256(exact_titles_executable.subspan(caller_offset, caller_size)))
            != caller_sha
        || to_hex(sha256(exact_titles_executable.subspan(helper_offset, helper_size)))
            != helper_sha) {
        throw std::runtime_error("Detached Eon title INT 33 reset at $1c64");
    }
    // The source helper span was hash-checked above. Compare loaded memory
    // directly with that admitted span without embedding executable bytes.
    for (std::size_t index = 0; index < caller_size; ++index) {
        const auto address = static_cast<std::uint16_t>(0x1c54U + index);
        if (runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, address})
            != exact_titles_executable[caller_offset + index]) {
            throw std::runtime_error("Title INT 33 caller is not the loaded TITLES.EXE code");
        }
    }
    for (std::size_t index = 0; index < helper_size; ++index) {
        const auto address = static_cast<std::uint16_t>(0x0916U + index);
        if (runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, address}) != exact_titles_executable[helper_offset + index]) {
            throw std::runtime_error("Title INT 33 helper is not the loaded TITLES.EXE code");
        }
    }

    // Eon exposes a two-button logical mouse to native game input. This
    // declared host policy is not an observed DOS mouse-driver response.
    auto next = *this;
    next.effects_.insert(next.effects_.end(), {{0x1c64,"CALL_TARGET",0x0916},
        {0x0916,"AX",0},{0x0919,"INT33_FUNCTION",0},
        {0x0919,"EON_AX",eon_mouse_present_ax},
        {0x0919,"EON_BX_BUTTONS",eon_logical_mouse_buttons},
        {0x091b,"RET_TARGET",0x1c67}});
    next.eon_mouse_reset_completed_ = true;
    next.eon_mouse_reset_ax_ = eon_mouse_present_ax;
    next.eon_mouse_reset_button_count_ = eon_logical_mouse_buttons;
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x1c67U;
    next.state_ = MillenniumDosTitleInitializationState::
        descriptor_loop_mouse_reset_complete_boundary;
    *this = std::move(next);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_title_exit_jump(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable,
    NativeRuntimeMemory& runtime_memory) {
    constexpr std::string_view title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view caller_sha =
        "d0981a03e0f8fdc9449e080668b7808952a48d0d3de4beb3a528ba5fc0f05951";
    constexpr std::size_t caller_offset = 0x1b54U;
    constexpr std::size_t caller_size = 22U;
    constexpr std::size_t jump_offset = 0x1b67U;
    constexpr std::uint16_t jump_address = 0x1c67U;
    constexpr std::uint16_t target_address = 0x1a0fU;
    if (sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::
            descriptor_loop_mouse_reset_complete_boundary
        || continuation_address_ != jump_address
        || !eon_mouse_reset_completed_
        || eon_mouse_reset_ax_ != std::optional<std::uint16_t>{0xffff}
        || eon_mouse_reset_button_count_ != std::optional<std::uint16_t>{2}
        || exact_titles_executable.size() != 7022U
        || to_hex(sha256(exact_titles_executable)) != title_sha
        || to_hex(sha256(exact_titles_executable.subspan(caller_offset, caller_size)))
            != caller_sha
        || exact_titles_executable[jump_offset] != 0xe9U) {
        throw std::runtime_error("Detached Eon title exit jump at $1c67");
    }
    const auto displacement = static_cast<std::int16_t>(
        static_cast<std::uint16_t>(exact_titles_executable[jump_offset + 1U])
        | (static_cast<std::uint16_t>(exact_titles_executable[jump_offset + 2U]) << 8U));
    const auto resolved_target = static_cast<std::uint16_t>(
        static_cast<int>(jump_address) + 3 + static_cast<int>(displacement));
    if (resolved_target != target_address) {
        throw std::runtime_error("TITLES.EXE exit jump no longer resolves to $1a0f");
    }
    for (std::size_t index = 0; index < caller_size; ++index) {
        const auto address = static_cast<std::uint16_t>(0x1c54U + index);
        if (runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, address})
            != exact_titles_executable[caller_offset + index]) {
            throw std::runtime_error("Title exit jump caller is not loaded TITLES.EXE code");
        }
    }
    auto next = *this;
    next.effects_.push_back({jump_address,"JMP_TARGET",target_address});
    next.last_sequence_ = sequence;
    next.continuation_address_ = target_address;
    next.state_ = MillenniumDosTitleInitializationState::descriptor_loop_exit_stub_boundary;
    *this = std::move(next);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_title_exit_timer_vector_restore(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable,
    NativeRuntimeMemory& runtime_memory) {
    constexpr std::string_view title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view caller_sha =
        "b8160617c570a0dafcfea4e57187b7dd9182ced8da1153f6f77c63d5e7fe6a88";
    constexpr std::string_view helper_sha =
        "ce2628e10b593ae254e5f276b882f2983bdc945c7a7667e913212191cf428b09";
    constexpr std::size_t caller_offset = 0x190fU;
    constexpr std::size_t caller_size = 11U;
    constexpr std::size_t helper_offset = 0x102eU;
    constexpr std::size_t helper_size = 32U;
    constexpr std::uint16_t exit_stub_address = 0x1a0fU;
    constexpr std::uint16_t helper_address = 0x112eU;
    constexpr std::uint16_t dos_interrupt_address = 0x1a12U;
    if (sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::descriptor_loop_exit_stub_boundary
        || continuation_address_ != exit_stub_address
        || !eon_timer_vector_policy_applied_
        || !eon_mouse_reset_completed_
        || !eon_title_exit_code_initialized_
        || eon_title_exit_timer_vector_restored_
        || exact_titles_executable.size() != 7022U
        || to_hex(sha256(exact_titles_executable)) != title_sha
        || to_hex(sha256(exact_titles_executable.subspan(caller_offset, caller_size)))
            != caller_sha
        || to_hex(sha256(exact_titles_executable.subspan(helper_offset, helper_size)))
            != helper_sha) {
        throw std::runtime_error("Detached Eon title timer-vector restore at $1a0f");
    }
    const auto read_word = [&runtime_memory](const std::uint16_t segment,
        const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto low = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment, offset});
        const auto high = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment, static_cast<std::uint16_t>(offset + 1U)});
        if (!low || !high) return std::nullopt;
        return static_cast<std::uint16_t>(*low
            | (static_cast<std::uint16_t>(*high) << 8U));
    };
    for (std::size_t index = 0; index < caller_size; ++index) {
        const auto address = static_cast<std::uint16_t>(exit_stub_address + index);
        if (runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, address})
            != exact_titles_executable[caller_offset + index]) {
            throw std::runtime_error("Title exit caller is not loaded TITLES.EXE code");
        }
    }
    for (std::size_t index = 0; index < helper_size; ++index) {
        const auto address = static_cast<std::uint16_t>(helper_address + index);
        if (runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, address})
            != exact_titles_executable[helper_offset + index]) {
            throw std::runtime_error("Timer restore helper is not loaded TITLES.EXE code");
        }
    }
    const auto flag = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        child_code_segment_, 0x112cU});
    const auto saved_offset = read_word(child_code_segment_, 0x10dcU);
    const auto saved_segment = read_word(child_code_segment_, 0x10deU);
    const auto destination_offset = read_word(child_code_segment_, 0x10e0U);
    const auto destination_segment = read_word(child_code_segment_, 0x10e2U);
    const auto active_offset = read_word(0, 0x0070U);
    const auto active_segment = read_word(0, 0x0072U);
    if (flag != std::optional<std::uint8_t>{1}
        || saved_offset != std::optional<std::uint16_t>{0}
        || saved_segment != std::optional<std::uint16_t>{0}
        || destination_offset != std::optional<std::uint16_t>{0x0070}
        || destination_segment != std::optional<std::uint16_t>{0}
        || active_offset != std::optional<std::uint16_t>{0x11d8}
        || active_segment != std::optional<std::uint16_t>{child_code_segment_}) {
        throw std::runtime_error("Eon timer-vector restore no longer matches live title memory");
    }
    auto next = *this;
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-eon-exit-timer-vector-restore-"
            + std::to_string(child_code_segment_) + "-" + std::to_string(sequence), true,
        {{1,{NativeRuntimeAddressSpace::dos_segmented,0,0x0070U},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,*saved_offset},
         {2,{NativeRuntimeAddressSpace::dos_segmented,0,0x0072U},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,*saved_segment},
         {3,{NativeRuntimeAddressSpace::dos_segmented,child_code_segment_,0x112cU},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,0}}};
    auto memory = runtime_memory;
    const auto applied = memory.apply(batch);
    if (!applied.accepted)
        throw std::runtime_error("Eon timer-vector restore transaction failed: " + applied.error);
    next.memory_effects_.insert(next.memory_effects_.end(), {
        {0x1142,0x0070,MillenniumDosTitleInitializationEffectWidth::word,*saved_offset,0,true},
        {0x1143,0x0072,MillenniumDosTitleInitializationEffectWidth::word,*saved_segment,0,true},
        {0x1146,0x112c,MillenniumDosTitleInitializationEffectWidth::byte,0}});
    next.effects_.insert(next.effects_.end(), {{exit_stub_address,"CALL_TARGET",helper_address},
        {0x1134,"CS_FLAG112C",1},{0x113b,"SI",0x10dc},{0x113e,"ES",0},
        {0x113e,"DI",0x0070},{0x1142,"IVT_WRITE16",*saved_offset},
        {0x1143,"IVT_WRITE16",*saved_segment},{0x1146,"CS_WRITE8",0},
        {0x114d,"RET_TARGET",dos_interrupt_address}});
    next.eon_title_exit_timer_vector_restored_ = true;
    next.last_sequence_ = sequence;
    next.continuation_address_ = dos_interrupt_address;
    next.state_ = MillenniumDosTitleInitializationState::
        descriptor_loop_exit_vector_restore_boundary;
    *this = std::move(next);
    runtime_memory = std::move(memory);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_title_exit_dos_register_setup(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable,
    NativeRuntimeMemory& runtime_memory) {
    constexpr std::string_view title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view caller_sha =
        "b8160617c570a0dafcfea4e57187b7dd9182ced8da1153f6f77c63d5e7fe6a88";
    constexpr std::string_view prefix_sha =
        "d514ba68ef7246d360f85e4bb13bf822503f60dcd661df18168dfd0f44653e63";
    constexpr std::size_t caller_offset = 0x190fU;
    constexpr std::size_t caller_size = 11U;
    constexpr std::size_t prefix_offset = 0x1912U;
    constexpr std::size_t prefix_size = 6U;
    constexpr std::uint16_t prefix_address = 0x1a12U;
    constexpr std::uint16_t dos_interrupt_address = 0x1a18U;
    constexpr std::uint16_t dos_exit_ax = 0x4c00U;
    if (sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::
            descriptor_loop_exit_vector_restore_boundary
        || continuation_address_ != prefix_address
        || !eon_title_exit_timer_vector_restored_
        || eon_title_exit_dos_interrupt_ax_
        || exact_titles_executable.size() != 7022U
        || to_hex(sha256(exact_titles_executable)) != title_sha
        || to_hex(sha256(exact_titles_executable.subspan(caller_offset, caller_size)))
            != caller_sha
        || to_hex(sha256(exact_titles_executable.subspan(prefix_offset, prefix_size)))
            != prefix_sha) {
        throw std::runtime_error("Detached Eon title DOS register setup at $1a12");
    }
    for (std::size_t index = 0; index < caller_size; ++index) {
        const auto address = static_cast<std::uint16_t>(0x1a0fU + index);
        if (runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, address})
            != exact_titles_executable[caller_offset + index]) {
            throw std::runtime_error("Title DOS exit caller is not loaded TITLES.EXE code");
        }
    }
    for (std::size_t index = 0; index < prefix_size; ++index) {
        const auto address = static_cast<std::uint16_t>(prefix_address + index);
        if (runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, address})
            != exact_titles_executable[prefix_offset + index]) {
            throw std::runtime_error("DOS exit register setup is not loaded TITLES.EXE code");
        }
    }
    const auto exit_code = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        child_code_segment_, 0x1a0eU});
    if (exit_code != std::optional<std::uint8_t>{0})
        throw std::runtime_error("Title DOS exit code differs from its owned CS:$1a0e byte");

    auto next = *this;
    next.effects_.insert(next.effects_.end(), {{prefix_address,"AL",*exit_code},
        {0x1a16,"AH",0x004c},{dos_interrupt_address,"INT21_FUNCTION",0x4c}});
    next.eon_title_exit_dos_interrupt_ax_ = dos_exit_ax;
    next.last_sequence_ = sequence;
    next.continuation_address_ = dos_interrupt_address;
    next.state_ = MillenniumDosTitleInitializationState::
        descriptor_loop_exit_dos_interrupt_boundary;
    *this = std::move(next);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_draw_caller(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const std::span<const std::uint8_t> exact_titles_executable,
    const std::span<const std::uint8_t> exact_ega_driver,
    const std::uint16_t exact_ega_driver_segment,
    NativeRuntimeMemory& runtime_memory) {
    advance_eon_owned_ega_draw_caller_iteration(sequence, expected_generation,
        exact_titles_executable, exact_ega_driver, exact_ega_driver_segment,
        0x1768, 0x000f, 0, runtime_memory);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_loading_string_glyph_iteration(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const std::span<const std::uint8_t> exact_titles_executable,
    const std::span<const std::uint8_t> exact_ega_driver,
    const std::uint16_t exact_ega_driver_segment, const unsigned glyph_index,
    NativeRuntimeMemory& runtime_memory) {
    if (glyph_index >= 15U) {
        throw std::runtime_error("Millennium EGA loading-string glyph index exceeds its loop");
    }
    const auto row = static_cast<std::uint16_t>(0x1768U + 4U * glyph_index);
    const auto remaining = static_cast<std::uint16_t>(15U - glyph_index);
    advance_eon_owned_ega_draw_caller_iteration(sequence,expected_generation,
        exact_titles_executable,exact_ega_driver,exact_ega_driver_segment,
        row,remaining,glyph_index,runtime_memory,glyph_index);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_draw_caller_iteration(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const std::span<const std::uint8_t> exact_titles_executable,
    const std::span<const std::uint8_t> exact_ega_driver,
    const std::uint16_t exact_ega_driver_segment,
    const std::uint16_t row_si, const std::uint16_t row_cx,
    const unsigned row_index, NativeRuntimeMemory& runtime_memory,
    const std::optional<unsigned> loading_string_glyph_index) {
    constexpr std::string_view expected_title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::size_t draw_helper_file_offset = 0x1612U;
    constexpr std::size_t draw_helper_size = 0x56U;
    constexpr std::string_view expected_draw_helper_sha =
        "073684a388877e8cb3ffa5184e1dbd7d4a8e1d965487ea0e074106fd71fe61e1";
    constexpr std::size_t draw_loop_file_offset = 0x1817U;
    constexpr std::size_t draw_loop_size = 0x1aU;
    constexpr std::string_view expected_draw_loop_sha =
        "d006afa900700e8775106dc025fb4efc8051ec789ad2ea74b62e98e3f29d7925";
    constexpr std::size_t draw_table_file_offset = 0x1668U;
    constexpr std::size_t draw_table_size = 60U;
    constexpr std::uint16_t draw_table_segment_offset = 0x1768U;
    constexpr std::string_view expected_draw_table_sha =
        "9c40c1fa63248237383703aa0aaf6659630e8d4fb48bc6ddd1c633ed4d26846f";
    constexpr std::size_t loading_helper_file_offset = 0x17b7U;
    constexpr std::size_t loading_helper_size = 0x40U;
    constexpr std::string_view expected_loading_helper_sha =
        "5dd6c91b71a610f979519a1e500f906aff34cdc707fabef9688ebb1526e83927";
    constexpr std::size_t loading_string_file_offset = 0x1784U;
    constexpr std::size_t loading_string_size = 16U;
    constexpr std::string_view expected_loading_string_sha =
        "1db412f70481caefc39f1fd0d330b05cef0638ce34735f44d6ec56e7b2318594";
    constexpr std::size_t draw_call_offset = 0x193aU - 0x0100U;
    constexpr std::size_t draw_call_size = 3;
    constexpr std::string_view expected_draw_call_sha =
        "4824ea852c6d6d68b92ca0f878635992afbb8a58f98abe1e8ce597ee404abba9";
    constexpr std::size_t dispatcher_size = 19;
    constexpr std::string_view expected_dispatcher_sha =
        "a7d507882cf6bfe5b51db64b2dfb3ea8dd66f9d032b52622af2edac0a5ba81aa";
    constexpr std::string_view expected_ega_driver_sha =
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
    constexpr std::size_t function_six_table_entry = 0x2c;
    constexpr std::uint16_t function_six_handler = 0x08a6;
    const bool loading_string_glyph = loading_string_glyph_index.has_value();
    const auto glyph_index = static_cast<unsigned>(loading_string_glyph_index.value_or(0U));
    const bool first_row = !loading_string_glyph && row_index == 0;
    const bool valid_loading_glyph_entry = loading_string_glyph
        && glyph_index < 15U && row_index == glyph_index
        && row_si == static_cast<std::uint16_t>(draw_table_segment_offset + 4U * glyph_index)
        && row_cx == 15U - glyph_index
        && eon_loading_string_next_glyph_index_ == glyph_index
        && state_ == MillenniumDosTitleInitializationState::descriptor_loop_loading_string_boundary
        && continuation_address_ == static_cast<std::uint16_t>(glyph_index == 0U ? 0x18b7U : 0x18bdU)
        && (glyph_index == 0U
            ? !eon_ega_draw_caller_
            : eon_ega_draw_caller_ && eon_ega_draw_caller_->loading_string_glyph
                && eon_ega_draw_caller_->loading_string_glyph_index + 1U == glyph_index
                && eon_ega_draw_caller_->eon_draw_loop_tail_completed);
    const bool valid_outer_draw_entry = !loading_string_glyph && (first_row
        ? state_ == MillenniumDosTitleInitializationState::descriptor_loop_draw_helper_boundary
            && !eon_ega_draw_caller_ && row_si == draw_table_segment_offset && row_cx == 15
        : state_ == MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary
            && eon_ega_draw_caller_ && eon_ega_draw_caller_->eon_draw_loop_tail_completed
            && (eon_ega_draw_caller_->eon_draw_loop_row_index + 1U) == row_index
            && eon_ega_draw_caller_->eon_draw_loop_next_si == row_si
            && eon_ega_draw_caller_->eon_draw_loop_next_cx == row_cx
            && row_si == static_cast<std::uint16_t>(draw_table_segment_offset + 4U * row_index)
            && row_cx == 15U - row_index);
    const bool valid_entry = valid_loading_glyph_entry || valid_outer_draw_entry;
    if (!valid_entry || row_index >= 15
        || sequence != last_sequence_ + 1U || expected_generation == 0
        || exact_titles_executable.size() != 7'022
        || to_hex(sha256(exact_titles_executable)) != expected_title_sha
        || !eon_ega_retrace_result_
        || eon_ega_retrace_result_->generation != expected_generation
        || eon_ega_retrace_result_->provenance
            != MillenniumDosTitleEgaRetraceEonProvenance::host_display_tick
        || eon_ega_retrace_result_->host_vblank_tick == 0
        || (first_row && continuation_address_ != 0x193a)
        || (loading_string_glyph
            && (exact_titles_executable.size() - loading_helper_file_offset < loading_helper_size
                || to_hex(sha256(exact_titles_executable.subspan(
                    loading_helper_file_offset,loading_helper_size))) != expected_loading_helper_sha
                || to_hex(sha256(exact_titles_executable.subspan(
                    loading_string_file_offset,loading_string_size))) != expected_loading_string_sha))
        || exact_titles_executable.size() - draw_helper_file_offset < draw_helper_size
        || to_hex(sha256(exact_titles_executable.subspan(
            draw_helper_file_offset, draw_helper_size))) != expected_draw_helper_sha
        || exact_titles_executable.size() - draw_loop_file_offset < draw_loop_size
        || to_hex(sha256(exact_titles_executable.subspan(
            draw_loop_file_offset, draw_loop_size))) != expected_draw_loop_sha
        || exact_titles_executable.size() - draw_table_file_offset < draw_table_size
        || to_hex(sha256(exact_titles_executable.subspan(
            draw_table_file_offset, draw_table_size))) != expected_draw_table_sha
        || exact_titles_executable.size() - draw_call_offset < draw_call_size
        || to_hex(sha256(exact_titles_executable.subspan(
            draw_call_offset, draw_call_size))) != expected_draw_call_sha
        || exact_ega_driver.size() != 4'632
        || exact_ega_driver_segment == 0
        || to_hex(sha256(exact_ega_driver)) != expected_ega_driver_sha
        || exact_ega_driver.size() < dispatcher_size
        || to_hex(sha256(exact_ega_driver.first(dispatcher_size))) != expected_dispatcher_sha
        || exact_ega_driver.size() - function_six_table_entry < 2U
        || static_cast<std::uint16_t>(exact_ega_driver[function_six_table_entry]
            | (static_cast<std::uint16_t>(exact_ega_driver[function_six_table_entry + 1U]) << 8U))
            != function_six_handler) {
        throw std::runtime_error("Detached or unsupported Eon-owned EGA title draw caller");
    }

    const auto read_byte = [&](const std::uint16_t offset) {
        const auto value = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            child_code_segment_, offset});
        return value;
    };
    const auto read_word = [&](const std::uint16_t offset)
        -> std::optional<std::uint16_t> {
        const auto low = read_byte(offset);
        const auto high = read_byte(static_cast<std::uint16_t>(offset + 1U));
        if (!low || !high) return std::nullopt;
        return static_cast<std::uint16_t>(*low
            | (static_cast<std::uint16_t>(*high) << 8U));
    };
    std::uint16_t timer_counter_value = 0;
    std::uint16_t selector_state_value = 0;
    std::uint16_t selector_address = 0;
    std::uint8_t selector_byte_value = 0;
    std::uint8_t selector = 0;
    if (loading_string_glyph) {
        const auto text_address = static_cast<std::uint16_t>(0x1884U + glyph_index);
        const auto text_byte = read_byte(text_address);
        const auto expected_text_byte = exact_titles_executable[
            loading_string_file_offset + glyph_index];
        if (!text_byte || *text_byte != expected_text_byte)
            throw std::runtime_error("Eon loading-string source byte is not owned in CS");
        selector_address = text_address;
        selector_byte_value = *text_byte;
        if (*text_byte == 0x20U) {
            selector = 1U;
        } else if (*text_byte >= 0x41U && *text_byte <= 0x5aU) {
            selector = static_cast<std::uint8_t>(*text_byte - 0x41U + 2U);
        } else if (*text_byte >= 0x30U && *text_byte <= 0x39U) {
            selector = static_cast<std::uint8_t>(*text_byte - 0x30U + 0x1cU);
        } else {
            throw std::runtime_error("Unsupported byte in the admitted loading-string glyph loop");
        }
    } else {
        const auto timer_counter = read_word(0x1181);
        const auto selector_state = read_word(0x18f7);
        if (!timer_counter || !selector_state)
            throw std::runtime_error("Eon EGA draw caller lacks owned selector state");
        timer_counter_value = *timer_counter;
        selector_state_value = *selector_state;
        selector_address = static_cast<std::uint16_t>(
            (timer_counter_value + selector_state_value) & 0x03ffU);
        const auto source_selector_byte = read_byte(selector_address);
        if (!source_selector_byte)
            throw std::runtime_error("Eon EGA draw caller lacks its owned selector-table byte");
        selector_byte_value = *source_selector_byte;
        selector = static_cast<std::uint8_t>(*source_selector_byte & 0x3fU);
        while (selector >= 0x24U)
            selector = static_cast<std::uint8_t>(selector - 0x18U);
        selector = static_cast<std::uint8_t>(selector + 1U);
    }
    const auto buffer_offset = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(selector) * 0x0170U);
    // The first $1917 iteration sets SI=$1768.  $1712 preserves SI and jumps
    // directly to $174a, so this reached row is read from the hash-bound
    // 15-record table at TITLES.EXE+$1668; it does not execute $1745's
    // separate CS:$170c+AX lookup path.
    const auto first_table_word = read_word(row_si);
    const auto second_table_word = read_word(
        static_cast<std::uint16_t>(row_si + 2U));
    const auto row_file_offset = draw_table_file_offset + 4U * row_index;
    if (!first_table_word || !second_table_word
        || *first_table_word != static_cast<std::uint16_t>(
            exact_titles_executable[row_file_offset]
            | (static_cast<std::uint16_t>(exact_titles_executable[row_file_offset + 1U])
                << 8U))
        || *second_table_word != static_cast<std::uint16_t>(
            exact_titles_executable[row_file_offset + 2U]
            | (static_cast<std::uint16_t>(exact_titles_executable[row_file_offset + 3U])
                << 8U))) {
        throw std::runtime_error(
            "Eon EGA draw caller lacks its exact owned first TITLES.EXE row");
    }
    const auto first_dimension = read_word(0x1357);
    const auto second_dimension = first_dimension ? read_word(0x1359) : std::nullopt;

    auto next = *this;
    NativeRuntimeMemory next_memory = runtime_memory;
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-eon-ega-draw-caller-"
            + std::to_string(expected_generation) + "-" + std::to_string(sequence), true, {}};
    const auto append_word_write = [&](const std::uint16_t instruction,
        const std::uint16_t offset, const std::uint16_t value) {
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::dos_segmented, child_code_segment_, offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
        next.memory_effects_.push_back({instruction, offset,
            MillenniumDosTitleInitializationEffectWidth::word, value});
    };
    // The title draw caller stores its state at $1904; the loading-string
    // helper arrives at $1712 directly and does not touch $18f7.
    if (!loading_string_glyph)
        append_word_write(0x1904, 0x18f7, selector_address);
    // $171a records the selector's source-buffer displacement.
    append_word_write(0x171a, 0x1341, buffer_offset);

    // $174a/$174f are the two SI-based LODSW reads from the reached row.
    append_word_write(0x174b, 0x1351, *first_table_word);
    append_word_write(0x1750, 0x134f, *second_table_word);

    auto next_instruction = static_cast<std::uint16_t>(0x175a);
    auto required_source_offset = static_cast<std::uint16_t>(0x1357);
    if (first_dimension) {
        append_word_write(0x175a, 0x133d, *first_dimension);
        next_instruction = 0x175b;
        required_source_offset = 0x1359;
    }
    if (first_dimension && second_dimension) {
        append_word_write(0x175b, 0x133f, *second_dimension);
        next_instruction = 0x1764;
        required_source_offset = 0x1349;
    }

    const auto applied = next_memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    std::uint16_t function_six_x = 0;
    std::uint16_t function_six_width = 0;
    std::uint16_t function_six_clipped_width = 0;
    std::uint8_t function_six_attribute = 0;
    std::uint16_t function_six_flags = 0;
    std::uint16_t function_six_port_value = 0;
    auto function_six_next_instruction = static_cast<std::uint16_t>(0x08a6);
    bool function_six_prefix_completed = false;
    std::uint16_t function_six_handler_sp = 0;
    if (next_instruction == 0x1764) {
        constexpr std::uint16_t descriptor_es = 0x3000;
        constexpr std::uint16_t descriptor_bx = 0x1349;
        const auto read_runtime_word = [&](const std::uint16_t segment,
            const std::uint16_t offset) -> std::optional<std::uint16_t> {
            const auto low = next_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                segment, offset});
            const auto high = next_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                segment, static_cast<std::uint16_t>(offset + 1U)});
            if (!low || !high) return std::nullopt;
            return static_cast<std::uint16_t>(*low
                | (static_cast<std::uint16_t>(*high) << 8U));
        };
        if (descriptor_es != child_code_segment_
            || read_runtime_word(descriptor_es, descriptor_bx) != 0x133d
            || read_runtime_word(descriptor_es, static_cast<std::uint16_t>(descriptor_bx + 2U))
                != child_code_segment_) {
            throw std::runtime_error("Eon EGA function six lacks its owned descriptor far pointer");
        }
        MillenniumDosVideoFunctionSixClipSession clip(
            exact_ega_driver, MillenniumDosVideoDriverKind::ega640,
            descriptor_es, descriptor_bx);
        const auto width_boundary = clip.boundary();
        if (!width_boundary) throw std::runtime_error("EGA function-six width boundary is absent");
        const auto width_value = read_runtime_word(width_boundary->es, width_boundary->offset);
        if (!width_value) throw std::runtime_error("EGA function-six width is not owned");
        clip.observe_word_read({width_boundary->sequence,width_boundary->instruction_address,
            width_boundary->es,width_boundary->offset,*width_value});
        const auto x_boundary = clip.boundary();
        if (!x_boundary) throw std::runtime_error("EGA function-six X boundary is absent");
        const auto x_value = read_runtime_word(x_boundary->es, x_boundary->offset);
        if (!x_value) throw std::runtime_error("EGA function-six X coordinate is not owned");
        clip.observe_word_read({x_boundary->sequence,x_boundary->instruction_address,
            x_boundary->es,x_boundary->offset,*x_value});
        if (!clip.outcome()
            || clip.outcome()->endpoint
                != MillenniumDosVideoFunctionSixClipEndpoint::caller_driven_prefix) {
            throw std::runtime_error("Eon EGA function-six clipping did not reach register selection");
        }
        function_six_x = *x_value;
        function_six_width = *width_value;
        function_six_clipped_width = clip.outcome()->clipped_value.value_or(*width_value);
        if (clip.outcome()->write) {
            const auto& write = *clip.outcome()->write;
            NativeRuntimeEffectBatch clip_batch{
                "millennium-dos-title-eon-ega-function-six-clip-"
                    + std::to_string(expected_generation) + "-"
                    + std::to_string(row_index), true,
                {{1,{NativeRuntimeAddressSpace::dos_segmented,write.es,write.offset},
                    MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,
                    write.value}}};
            const auto clipped = next_memory.apply(clip_batch);
            if (!clipped.accepted) throw std::runtime_error(clipped.error);
            next.memory_effects_.push_back({write.instruction_address,write.offset,
                MillenniumDosTitleInitializationEffectWidth::word,write.value,write.es,true});
        }
        const auto attribute = next_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            descriptor_es,static_cast<std::uint16_t>(descriptor_bx + 0x12U)});
        if (!attribute) throw std::runtime_error("Eon EGA function-six attribute byte is not owned");
        function_six_attribute = *attribute;
        function_six_flags = 0x0202U;
        if (*attribute == 0) function_six_flags |= 0x0040U;
        if ((std::popcount(*attribute) % 2) == 0) function_six_flags |= 0x0004U;
        if ((*attribute & 0x80U) != 0) function_six_flags |= 0x0080U;
        const auto outer_pass = static_cast<std::uint16_t>(
            next.eon_draw_outer_pass_base_ + next.eon_draw_outer_pass_count_);
        const auto call_stack_pointer = static_cast<std::uint16_t>(
            loading_string_glyph || outer_pass >= 5U ? 0xd9f6U : 0xd9f8U);
        const auto dispatcher_stack_pointer = static_cast<std::uint16_t>(
            call_stack_pointer - 18U);
        if (dispatcher_stack_pointer < 2U) {
            throw std::runtime_error("Unsupported Eon EGA dispatcher stack entry");
        }
        function_six_handler_sp = static_cast<std::uint16_t>(
            dispatcher_stack_pointer - 2U);
        MillenniumDosVideoFunctionSixEgaRegisterSelectSession register_select(
            exact_ega_driver, descriptor_es, descriptor_bx, child_code_segment_,
            function_six_handler_sp);
        const auto attribute_boundary = register_select.byte_boundary();
        if (!attribute_boundary) throw std::runtime_error("EGA function-six attribute boundary is absent");
        register_select.observe_attribute_byte({attribute_boundary->sequence,
            attribute_boundary->instruction_address,attribute_boundary->es,
            attribute_boundary->offset,*attribute});
        const auto flags_boundary = register_select.flags_boundary();
        if (!flags_boundary) throw std::runtime_error("EGA function-six PUSHF boundary is absent");
        register_select.observe_flags_push({flags_boundary->sequence,
            flags_boundary->instruction_address,flags_boundary->ss,
            flags_boundary->offset,function_six_flags});
        if (!register_select.outcome())
            throw std::runtime_error("EGA function-six register selection did not complete");
        function_six_port_value = register_select.outcome()->port_value;
        function_six_next_instruction = register_select.outcome()->port_write_instruction_address;
        function_six_prefix_completed = true;
    }
    next.eon_ega_draw_caller_ = MillenniumDosTitleEgaDrawCallerCheckpoint{
        expected_generation, next.eon_ega_retrace_result_->host_vblank_tick,
        timer_counter_value, selector_state_value, selector_address, selector_byte_value,
        selector_address < 0x0100
            ? MillenniumDosTitleEgaSelectorByteProvenance::eon_com_psp
            : MillenniumDosTitleEgaSelectorByteProvenance::eon_loaded_com_image,
        selector, buffer_offset, *first_table_word,
        *second_table_word, first_dimension.value_or(0),
        second_dimension.value_or(0), next_instruction, child_code_segment_, required_source_offset,
        true,
        first_dimension.has_value() && second_dimension.has_value(),
        0x1764,0x0122,0x0127,0x0006,
        child_code_segment_,static_cast<std::uint16_t>(loading_string_glyph
            || next.eon_draw_outer_pass_base_ + next.eon_draw_outer_pass_count_ >= 5U
            ? 0xd9f6U : 0xd9f8U),
        static_cast<std::uint16_t>((loading_string_glyph
            || next.eon_draw_outer_pass_base_ + next.eon_draw_outer_pass_count_ >= 5U
            ? 0xd9f6U : 0xd9f8U) - 18U),function_six_handler_sp,
        static_cast<std::uint16_t>(function_six_table_entry),function_six_handler,false};
    next.eon_ega_draw_caller_->eon_draw_loop_iteration =
        static_cast<std::uint16_t>(row_index);
    next.eon_ega_draw_caller_->eon_draw_loop_row_index =
        static_cast<std::uint16_t>(row_index);
    next.eon_ega_draw_caller_->eon_draw_loop_outer_pass =
        static_cast<std::uint16_t>(next.eon_draw_outer_pass_base_
            + next.eon_draw_outer_pass_count_);
    next.eon_ega_draw_caller_->loading_string_glyph = loading_string_glyph;
    if (loading_string_glyph) {
        next.eon_ega_draw_caller_->loading_string_glyph_index =
            static_cast<std::uint8_t>(glyph_index);
        next.eon_ega_draw_caller_->loading_string_character = selector_byte_value;
        next.eon_ega_draw_caller_->loading_string_selector = selector;
    }
    next.eon_ega_draw_caller_->eon_function_six_handler_initial_sp = function_six_handler_sp;
    next.eon_ega_draw_caller_->eon_function_six_next_instruction = function_six_next_instruction;
    next.eon_ega_draw_caller_->eon_function_six_descriptor_x = function_six_x;
    next.eon_ega_draw_caller_->eon_function_six_descriptor_width = function_six_width;
    next.eon_ega_draw_caller_->eon_function_six_clipped_width = function_six_clipped_width;
    next.eon_ega_draw_caller_->eon_function_six_attribute = function_six_attribute;
    next.eon_ega_draw_caller_->eon_function_six_flags_push = function_six_flags;
    next.eon_ega_draw_caller_->eon_function_six_port_value = function_six_port_value;
    next.eon_ega_draw_caller_->eon_function_six_prefix_completed = function_six_prefix_completed;
    next.eon_ega_draw_caller_->eon_function_six_code_segment = exact_ega_driver_segment;
    next.last_sequence_ = sequence;
    next.continuation_address_ = next_instruction;
    if (next_instruction == 0x1764) {
        next.boundary_ = {0x1764,0x0122,0x0127,0x91,0x0006,
            child_code_segment_,0x1349,false,false};
        next.state_ = MillenniumDosTitleInitializationState::
            descriptor_loop_function_six_call_boundary;
    } else {
        next.state_ = MillenniumDosTitleInitializationState::
            descriptor_loop_draw_source_boundary;
    }
    next.effects_.reserve(next.effects_.size() + 24);
    if (loading_string_glyph) {
        next.effects_.insert(next.effects_.end(), {{0x18be,"LODSB",selector_byte_value},
            {0x18df,"AL_SELECTOR",selector},{0x18e3,"SI",row_si},
            {0x18e5,"CALL_TARGET",0x1712},{0x1713,"PUSH_SI",row_si},
            {0x171a,"AX_BUFFER_OFFSET",buffer_offset},{0x171e,"POP_SI",row_si}});
    } else {
        next.effects_.insert(next.effects_.end(), {{0x191c,"SI",row_si},
            {0x18f9,"AX",selector_address},{0x1909,"AL",selector_byte_value},
            {0x190b,"AX",selector},{0x1924,"AL",selector}});
    }
    next.effects_.insert(next.effects_.end(), {{0x1712,"AX",buffer_offset},{0x171e,"SI",row_si},
        {0x1720,"DS",child_code_segment_},{0x1722,"ES",child_code_segment_},
        {0x174a,"AX",*first_table_word},{0x174a,"SI",static_cast<std::uint16_t>(row_si + 2U)},
        {0x174f,"AX",*second_table_word},{0x174f,"SI",static_cast<std::uint16_t>(row_si + 4U)},
        {0x1754,"DI",0x133d},{0x1757,"SI",0x1357}});
    if (first_dimension)
        next.effects_.insert(next.effects_.end(), {{0x175a,"SI",0x1359},
            {0x175a,"DI",0x133f}});
    if (second_dimension) {
        next.effects_.insert(next.effects_.end(), {{0x175b,"SI",0x135b},
            {0x175b,"DI",0x1341},{0x175d,"ES",child_code_segment_},
            {0x175e,"BX",0x1349},{0x1761,"AX",0x0006}});
    }
    if (function_six_prefix_completed) {
        next.effects_.insert(next.effects_.end(), {{0x08a6,"AX",0x0006},
            {0x08ab,"AX",0x000c},{0x08b2,"DI",0x000c},
            {0x08b4,"CALL_TARGET",function_six_handler},
            {0x08be,"AH",function_six_attribute},{0x08c4,"PUSHF",function_six_flags},
            {0x08ce,"OUT_03CE_AX",function_six_port_value}});
        next.effects_.push_back({0x08a6,"DESCRIPTOR_X",function_six_x});
        next.effects_.push_back({0x08a6,"DESCRIPTOR_WIDTH",function_six_width});
        next.effects_.push_back({0x08ba,"CLIPPED_WIDTH",function_six_clipped_width});
    }
    if (!first_row && first_dimension && second_dimension) {
        NativeRuntimeEffectBatch restore_dimensions{
            "millennium-dos-title-eon-ega-row-dimensions-"
                + std::to_string(expected_generation) + "-"
                + std::to_string(eon_draw_outer_pass_base_ + eon_draw_outer_pass_count_) + "-"
                + std::to_string(row_index), true,
            {{1,{NativeRuntimeAddressSpace::dos_segmented,child_code_segment_,0x133d},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,*first_dimension},
             {2,{NativeRuntimeAddressSpace::dos_segmented,child_code_segment_,0x133f},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,*second_dimension}}};
        const auto restored = next_memory.apply(restore_dimensions);
        if (!restored.accepted) throw std::runtime_error(restored.error);
        next.memory_effects_.push_back({0x175a,0x133d,
            MillenniumDosTitleInitializationEffectWidth::word,*first_dimension});
        next.memory_effects_.push_back({0x175b,0x133f,
            MillenniumDosTitleInitializationEffectWidth::word,*second_dimension});
    }
    *this = std::move(next);
    runtime_memory = std::move(next_memory);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_graphics_controller_write(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const std::uint16_t instruction_address, const std::uint16_t port,
    const std::uint16_t value) {
    if (state_ != MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary
        || sequence != last_sequence_ + 1U || expected_generation == 0
        || !eon_ega_draw_caller_ || eon_ega_draw_caller_->generation != expected_generation
        || !eon_ega_draw_caller_->eon_function_six_prefix_completed
        || eon_ega_draw_caller_->eon_function_six_port_write_executed
        || eon_ega_draw_caller_->eon_function_six_next_instruction != 0x08ce
        || instruction_address != 0x08ce || port != 0x03ce
        || value != eon_ega_draw_caller_->eon_function_six_port_value) {
        throw std::runtime_error("Detached Eon EGA function-six graphics-controller write");
    }
    auto next = *this;
    auto& caller = *next.eon_ega_draw_caller_;
    caller.eon_function_six_port_write_executed = true;
    caller.eon_function_six_next_instruction = 0x08cf;
    next.effects_.push_back({instruction_address,"OUT_03CE_AX_EXECUTED",value});
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x08cf;
    *this = std::move(next);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_function_six_address_setup(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const std::span<const std::uint8_t> exact_ega_driver,
    const std::uint16_t exact_ega_driver_segment,
    NativeRuntimeMemory& runtime_memory) {
    if (state_ != MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary
        || sequence != last_sequence_ + 1U || expected_generation == 0
        || !eon_ega_draw_caller_ || eon_ega_draw_caller_->generation != expected_generation
        || !eon_ega_draw_caller_->eon_function_six_port_write_executed
        || eon_ega_draw_caller_->eon_function_six_next_instruction != 0x08cf
        || eon_ega_draw_caller_->eon_function_six_code_segment != exact_ega_driver_segment
        || exact_ega_driver_segment == 0 || exact_ega_driver.size() != 4'632) {
        throw std::runtime_error("Detached Eon EGA function-six address setup");
    }
    constexpr std::string_view expected_driver_sha =
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
    if (to_hex(sha256(exact_ega_driver)) != expected_driver_sha) {
        throw std::runtime_error("Unsupported Eon EGA function-six address setup driver");
    }

    auto next = *this;
    auto memory = runtime_memory;
    const auto read_word = [&](const std::uint16_t segment, const std::uint16_t offset)
        -> std::optional<std::uint16_t> {
        const auto low = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment, offset});
        const auto high = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment, static_cast<std::uint16_t>(offset + 1U)});
        if (!low || !high) return std::nullopt;
        return static_cast<std::uint16_t>(*low
            | (static_cast<std::uint16_t>(*high) << 8U));
    };

    const auto& caller = *next.eon_ega_draw_caller_;
    const auto descriptor_es = caller.required_source_segment;
    constexpr std::uint16_t descriptor_bx = 0x1349;
    const auto handler_sp = caller.eon_function_six_handler_initial_sp;
    const auto stack_after_pushf = static_cast<std::uint16_t>(handler_sp - 2U);
    const auto attribute = read_word(descriptor_es, static_cast<std::uint16_t>(descriptor_bx + 0x12U));
    if (!attribute || static_cast<std::uint8_t>(*attribute) != caller.eon_function_six_attribute
        || read_word(descriptor_es, descriptor_bx) != 0x133d
        || read_word(descriptor_es, static_cast<std::uint16_t>(descriptor_bx + 2U)) != descriptor_es) {
        throw std::runtime_error("Eon EGA function-six descriptor changed before address setup");
    }
    const auto even_parity = (std::popcount(caller.eon_function_six_attribute) % 2) == 0;
    auto flags = static_cast<std::uint16_t>(0x0202U);
    if (caller.eon_function_six_attribute == 0) flags |= 0x0040U;
    if (even_parity) flags |= 0x0004U;
    if ((caller.eon_function_six_attribute & 0x80U) != 0) flags |= 0x0080U;
    if (flags != caller.eon_function_six_flags_push || handler_sp - 2U != stack_after_pushf)
        throw std::runtime_error("Eon EGA function-six PUSHF contract changed");
    MillenniumDosVideoFunctionSixEgaRegisterSelectSession register_select(
        exact_ega_driver, descriptor_es, descriptor_bx, descriptor_es, handler_sp);
    register_select.observe_attribute_byte({1,0x08be,descriptor_es,
        static_cast<std::uint16_t>(descriptor_bx + 0x12U),caller.eon_function_six_attribute});
    register_select.observe_flags_push({2,0x08c4,descriptor_es,stack_after_pushf,flags});
    if (!register_select.outcome()
        || register_select.outcome()->port_value != caller.eon_function_six_port_value) {
        throw std::runtime_error("Eon EGA function-six register-select preimage changed");
    }
    const auto flags_applied = memory.apply({
        "millennium-dos-title-eon-ega-function-six-pushf-"
            + std::to_string(expected_generation) + "-"
            + std::to_string(eon_ega_draw_rows_.size()),true,{{1,
            {NativeRuntimeAddressSpace::dos_segmented,descriptor_es,stack_after_pushf},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,flags}}});
    if (!flags_applied.accepted) throw std::runtime_error(flags_applied.error);
    next.memory_effects_.push_back({0x08c4,stack_after_pushf,
        MillenniumDosTitleInitializationEffectWidth::word,flags,descriptor_es,true});

    MillenniumDosVideoFunctionSixEgaPrepareSession prepare(exact_ega_driver,
        *register_select.outcome(), descriptor_es, descriptor_bx,
        exact_ega_driver_segment, exact_ega_driver_segment, descriptor_es, handler_sp);
    while (const auto boundary = prepare.boundary()) {
        const auto low = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            boundary->segment, boundary->offset});
        if (!low) throw std::runtime_error("Eon EGA function-six source operand is uninitialized");
        std::uint16_t value = *low;
        std::uint16_t far_segment = 0;
        if (boundary->width == MillenniumDosVideoFunctionSixEgaReadWidth::word
            || boundary->width == MillenniumDosVideoFunctionSixEgaReadWidth::far_pointer) {
            const auto high = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                boundary->segment, static_cast<std::uint16_t>(boundary->offset + 1U)});
            if (!high) throw std::runtime_error("Eon EGA function-six source word is incomplete");
            value = static_cast<std::uint16_t>(value | (static_cast<std::uint16_t>(*high) << 8U));
        }
        if (boundary->width == MillenniumDosVideoFunctionSixEgaReadWidth::far_pointer) {
            const auto segment_low = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                boundary->segment, static_cast<std::uint16_t>(boundary->offset + 2U)});
            const auto segment_high = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                boundary->segment, static_cast<std::uint16_t>(boundary->offset + 3U)});
            if (!segment_low || !segment_high)
                throw std::runtime_error("Eon EGA function-six source far pointer is incomplete");
            far_segment = static_cast<std::uint16_t>(*segment_low
                | (static_cast<std::uint16_t>(*segment_high) << 8U));
        }
        prepare.observe_read({boundary->sequence,boundary->instruction_address,
            boundary->segment,boundary->offset,boundary->width,value,far_segment});
    }
    if (!prepare.outcome()) throw std::runtime_error("Eon EGA function-six prepare prefix is incomplete");
    const auto& prepared = *prepare.outcome();
    NativeRuntimeEffectBatch setup_writes{
        "millennium-dos-title-eon-ega-function-six-prepare-"
            + std::to_string(expected_generation) + "-"
            + std::to_string(eon_ega_draw_rows_.size()),true,{}};
    for (const auto& write : prepared.stack_writes) {
        setup_writes.effects.push_back({setup_writes.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented,write.segment,write.offset},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,write.value});
    }
    setup_writes.effects.push_back({setup_writes.effects.size()+1U,
        {NativeRuntimeAddressSpace::dos_segmented,prepared.cs_byte_count_write.segment,
            prepared.cs_byte_count_write.offset},MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian,prepared.cs_byte_count_write.value});
    const auto setup_applied = memory.apply(setup_writes);
    if (!setup_applied.accepted) throw std::runtime_error(setup_applied.error);
    for (const auto& read : prepared.reads) {
        next.effects_.push_back({read.instruction_address,"MEMORY_READ",
            static_cast<std::uint16_t>(read.value)});
        if (read.width == MillenniumDosVideoFunctionSixEgaReadWidth::far_pointer) {
            next.effects_.push_back({read.instruction_address,"MEMORY_READ_SEGMENT",
                read.far_segment});
        }
    }
    for (const auto& write : prepared.stack_writes) {
        next.memory_effects_.push_back({write.instruction_address,write.offset,
            MillenniumDosTitleInitializationEffectWidth::word,write.value,write.segment,true});
    }
    next.memory_effects_.push_back({prepared.cs_byte_count_write.instruction_address,
        prepared.cs_byte_count_write.offset,MillenniumDosTitleInitializationEffectWidth::word,
        prepared.cs_byte_count_write.value,prepared.cs_byte_count_write.segment,true});

    MillenniumDosVideoFunctionSixEgaAddressCallSession address_call(
        exact_ega_driver, prepared);
    const auto push = address_call.call_boundary();
    if (!push) throw std::runtime_error("Eon EGA function-six address helper call is absent");
    const auto push_applied = memory.apply({
        "millennium-dos-title-eon-ega-address-helper-call-"
            + std::to_string(expected_generation) + "-"
            + std::to_string(eon_ega_draw_rows_.size()),true,{{1,
            {NativeRuntimeAddressSpace::dos_segmented,push->ss,push->offset},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,push->value}}});
    if (!push_applied.accepted) throw std::runtime_error(push_applied.error);
    address_call.observe_call_push({push->sequence,push->instruction_address,push->ss,
        push->offset,push->value});
    const auto ret = address_call.ret_boundary();
    if (!ret) throw std::runtime_error("Eon EGA function-six helper RET read is absent");
    const auto ret_word = read_word(ret->ss,ret->offset);
    if (!ret_word || *ret_word != ret->value)
        throw std::runtime_error("Eon EGA function-six helper RET word disagrees with owned stack");
    address_call.observe_helper_ret({ret->sequence,ret->instruction_address,ret->ss,
        ret->offset,*ret_word});
    if (!address_call.outcome()) throw std::runtime_error("Eon EGA function-six address helper did not return");

    constexpr std::size_t lookup_caller_offset = 0x090b;
    constexpr std::size_t lookup_caller_size = 15;
    constexpr std::string_view expected_lookup_caller_sha =
        "a94ae96808668aaf5570e35fedfdd8052b7f06357e7435aa0fa21af66d6fc2ce";
    if (exact_ega_driver.size() - lookup_caller_offset < lookup_caller_size
        || to_hex(sha256(exact_ega_driver.subspan(lookup_caller_offset,
            lookup_caller_size))) != expected_lookup_caller_sha) {
        throw std::runtime_error("Unsupported Eon EGA function-six lookup caller span");
    }
    const auto descriptor_lookup_word = read_word(descriptor_es,
        static_cast<std::uint16_t>(descriptor_bx + 0x10U));
    const auto descriptor_lookup_bp = read_word(descriptor_es,
        static_cast<std::uint16_t>(descriptor_bx + 0x0eU));
    const auto descriptor_lookup_al = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        descriptor_es, static_cast<std::uint16_t>(descriptor_bx + 0x04U)});
    if (!descriptor_lookup_word || !descriptor_lookup_bp || !descriptor_lookup_al) {
        throw std::runtime_error("Eon EGA lookup caller operand is not initialized");
    }
    const auto lookup_sp = static_cast<std::uint16_t>(address_call.outcome()->final_sp - 2U);
    const auto width_push_applied = memory.apply({
        "millennium-dos-title-eon-ega-lookup-width-push-"
            + std::to_string(expected_generation) + "-"
            + std::to_string(eon_ega_draw_rows_.size()),true,{{1,
            {NativeRuntimeAddressSpace::dos_segmented,descriptor_es,lookup_sp},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,
            *descriptor_lookup_word}}});
    if (!width_push_applied.accepted) throw std::runtime_error(width_push_applied.error);
    next.memory_effects_.push_back({0x090b,lookup_sp,
        MillenniumDosTitleInitializationEffectWidth::word,*descriptor_lookup_word,
        descriptor_es,true});
    const auto lookup_ax = static_cast<std::uint16_t>(
        (address_call.outcome()->registers.final_ax & 0xff00U) | *descriptor_lookup_al);
    const auto lookup_bx = descriptor_bx;
    // The active title caller follows the admitted function-$13 handler at
    // $1937. Its hash-bound EGA routine returns with DX=$03da, and the
    // function-$06 prefix through $0917 preserves DX.
    MillenniumDosVideoFunctionSixEgaLookupSession lookup(exact_ega_driver,
        lookup_ax, lookup_bx, next.eon_ega_retrace_result_->interrupt.dx,
        {exact_ega_driver_segment}, descriptor_es, lookup_sp);
    auto call_push = lookup.call_boundary();
    if (!call_push) throw std::runtime_error("Eon EGA lookup CALL boundary is absent");
    const auto lookup_call_applied = memory.apply({
        "millennium-dos-title-eon-ega-lookup-call-"
            + std::to_string(expected_generation) + "-"
            + std::to_string(eon_ega_draw_rows_.size()),true,{{1,
            {NativeRuntimeAddressSpace::dos_segmented,call_push->ss,call_push->offset},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,
            call_push->value}}});
    if (!lookup_call_applied.accepted) throw std::runtime_error(lookup_call_applied.error);
    lookup.observe_call_push(*call_push);
    next.memory_effects_.push_back({0x0917,call_push->offset,
        MillenniumDosTitleInitializationEffectWidth::word,call_push->value,
        call_push->ss,true});
    const auto read_lookup_byte = [&](
        const MillenniumDosVideoFunctionSixEgaLookupByteRead& boundary) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            boundary.ds.value,boundary.offset});
        if (!value) throw std::runtime_error("Eon EGA lookup byte is not driver-owned");
        next.effects_.push_back({boundary.instruction_address,"DS_READ8",*value});
        lookup.observe_byte_read({boundary.sequence,boundary.instruction_address,
            boundary.ds,boundary.offset,*value});
    };
    if (const auto threshold = lookup.threshold_boundary()) read_lookup_byte(*threshold);
    while (!lookup.outcome()) {
        if (const auto byte_read = lookup.xlat_boundary()) {
            read_lookup_byte(*byte_read);
            continue;
        }
        if (const auto word_read = lookup.table_boundary()) {
            const auto value = read_word(word_read->ds.value,word_read->offset);
            if (!value) throw std::runtime_error("Eon EGA lookup table word is uninitialized");
            next.effects_.push_back({word_read->instruction_address,"DS_READ16",*value});
            lookup.observe_table_read({word_read->sequence,word_read->instruction_address,
                word_read->ds,word_read->offset,*value});
            continue;
        }
        const auto stack_effect = lookup.stack_boundary();
        if (!stack_effect) throw std::runtime_error("Eon EGA lookup has no admitted next boundary");
        if (stack_effect->instruction_address == 0x067e) {
            const auto applied = memory.apply({
                "millennium-dos-title-eon-ega-lookup-bx-push-"
                    + std::to_string(expected_generation) + "-"
                    + std::to_string(eon_ega_draw_rows_.size()),true,{{1,
                    {NativeRuntimeAddressSpace::dos_segmented,stack_effect->ss,
                        stack_effect->offset},MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian,stack_effect->value}}});
            if (!applied.accepted) throw std::runtime_error(applied.error);
            next.memory_effects_.push_back({0x067e,stack_effect->offset,
                MillenniumDosTitleInitializationEffectWidth::word,stack_effect->value,
                stack_effect->ss,true});
            lookup.observe_bx_push(*stack_effect);
        } else {
            const auto value = read_word(stack_effect->ss,stack_effect->offset);
            if (!value || *value != stack_effect->value) {
                throw std::runtime_error("Eon EGA lookup stack word disagrees with owned memory");
            }
            next.effects_.push_back({stack_effect->instruction_address,"SS_READ16",*value});
            lookup.observe_stack_effect({stack_effect->sequence,
                stack_effect->instruction_address,stack_effect->ss,
                stack_effect->offset,*value});
        }
    }

    MillenniumDosVideoFunctionSixEgaAlignmentSession alignment(exact_ega_driver,
        *lookup.outcome(), descriptor_es, descriptor_bx, exact_ega_driver_segment,
        address_call.outcome()->registers.final_di);
    while (const auto read = alignment.boundary()) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            read->es,read->offset});
        if (!value) throw std::runtime_error("Eon EGA alignment descriptor byte is uninitialized");
        next.effects_.push_back({read->instruction_address,"ES_READ8",*value});
        alignment.observe_read({read->sequence,read->instruction_address,
            read->es,read->offset,*value});
    }
    if (!alignment.outcome()) throw std::runtime_error("Eon EGA alignment prefix did not complete");
    const auto apply_alignment_write = [&](
        const MillenniumDosVideoFunctionSixEgaAlignmentByteWrite& write,
        const std::string_view suffix) {
        const auto applied = memory.apply({
            "millennium-dos-title-eon-ega-alignment-" + std::string(suffix) + "-"
                + std::to_string(expected_generation) + "-"
                + std::to_string(eon_ega_draw_rows_.size()),true,{{1,
                {NativeRuntimeAddressSpace::dos_segmented,write.cs,write.offset},
                MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,
                write.value}}});
        if (!applied.accepted) throw std::runtime_error(applied.error);
        next.memory_effects_.push_back({write.instruction_address,write.offset,
            MillenniumDosTitleInitializationEffectWidth::byte,write.value,write.cs,true});
    };
    if (alignment.outcome()->first_mask_write)
        apply_alignment_write(*alignment.outcome()->first_mask_write,"first-mask");
    if (alignment.outcome()->second_mask_write)
        apply_alignment_write(*alignment.outcome()->second_mask_write,"second-mask");

    std::uint16_t active_next_instruction = alignment.outcome()->next_instruction_address;
    std::optional<MillenniumDosVideoFunctionSixEgaSetupOutcome> aligned_setup;
    std::optional<MillenniumDosEgaUnalignedEntryOutcome> unaligned_entry;
    if (alignment.outcome()->endpoint
            == MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary) {
        const auto stack_pointer = lookup.outcome()->final_sp;
        const auto stack_width = read_word(descriptor_es, stack_pointer);
        const auto stack_source_segment = read_word(descriptor_es,
            static_cast<std::uint16_t>(stack_pointer + 2U));
        const auto stack_width_groups = read_word(descriptor_es,
            static_cast<std::uint16_t>(stack_pointer + 4U));
        const auto first_mask = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            exact_ega_driver_segment,0x01c5});
        const auto second_mask = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            exact_ega_driver_segment,0x01c6});
        if (!stack_width || !stack_source_segment || !stack_width_groups
            || !first_mask || !second_mask) {
            throw std::runtime_error("Eon EGA aligned setup inputs are not initialized");
        }
        if (*stack_width != prepared.source_width
            || *stack_source_segment != prepared.source_segment
            || *stack_width_groups != prepared.width_groups) {
            throw std::runtime_error("Eon EGA aligned setup stack disagrees with its caller");
        }
        next.effects_.insert(next.effects_.end(), {
            {0x095b,"SS_READ16",*stack_width},
            {0x0962,"SS_READ16",*stack_source_segment},
            {0x0963,"SS_READ16",*stack_width_groups}});
        const auto popf_stack_pointer = static_cast<std::uint16_t>(stack_pointer + 6U);
        const auto popf_stack_word = read_word(descriptor_es,popf_stack_pointer);
        if (!popf_stack_word || *popf_stack_word != caller.eon_function_six_flags_push) {
            throw std::runtime_error("Eon EGA POPF stack word disagrees with saved FLAGS");
        }
        next.effects_.push_back({0x0990,"SS_READ16",*popf_stack_word});
        std::optional<std::uint8_t> driver_branch_byte;
        if ((*popf_stack_word & 0x0040U) != 0) {
            driver_branch_byte = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                exact_ega_driver_segment,0x0193});
            if (!driver_branch_byte)
                throw std::runtime_error("Eon EGA branch-control byte is uninitialized");
            next.effects_.push_back({0x0993,"CS_READ8",*driver_branch_byte});
        }
        MillenniumDosVideoFunctionSixEgaSetupSession setup(exact_ega_driver,
            *alignment.outcome(),prepared,lookup.outcome()->final_dx,stack_pointer,
            *stack_width,*stack_source_segment,*stack_width_groups,
            caller.eon_function_six_flags_push,*popf_stack_word,driver_branch_byte,
            *first_mask,*second_mask);
        aligned_setup = setup.outcome();
        if (aligned_setup->cleanup_path) {
            const auto writes_applied = memory.apply({
                "millennium-dos-title-eon-ega-aligned-mask-cleanup-"
                    + std::to_string(expected_generation) + "-"
                    + std::to_string(eon_ega_draw_rows_.size()),true,{{1,
                    {NativeRuntimeAddressSpace::dos_segmented,exact_ega_driver_segment,0x01c5},
                    MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,
                    aligned_setup->first_mask},{2,
                    {NativeRuntimeAddressSpace::dos_segmented,exact_ega_driver_segment,0x01c6},
                    MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,
                    aligned_setup->second_mask}}});
            if (!writes_applied.accepted) throw std::runtime_error(writes_applied.error);
            next.memory_effects_.push_back({0x0985,0x01c5,
                MillenniumDosTitleInitializationEffectWidth::byte,
                aligned_setup->first_mask,exact_ega_driver_segment,true});
            next.memory_effects_.push_back({0x098c,0x01c6,
                MillenniumDosTitleInitializationEffectWidth::byte,
                aligned_setup->second_mask,exact_ega_driver_segment,true});
        }
        next.effects_.insert(next.effects_.end(), {
            {0x0959,"ES",aligned_setup->destination_segment},
            {0x0959,"DS",aligned_setup->source_segment},
            {0x0959,"DI",aligned_setup->destination_offset},
            {0x0959,"SI",aligned_setup->source_row_offset},
            {0x096b,"DX_ROW_ADVANCE",aligned_setup->destination_row_advance},
            {0x0970,"BX_ROW_ADVANCE",aligned_setup->source_row_advance},
            {0x0990,"FLAGS",aligned_setup->saved_flags},
            {0x0990,"SP",aligned_setup->stack_pointer},
            {0x0990,"NEXT_IP",aligned_setup->next_instruction_address}});
        active_next_instruction = aligned_setup->next_instruction_address;
    } else if (alignment.outcome()->endpoint
            == MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::unaligned_route) {
        unaligned_entry = MillenniumDosEgaUnalignedEntrySession::derive(
            exact_ega_driver,memory,exact_ega_driver_segment,descriptor_es,descriptor_bx,
            descriptor_es,lookup.outcome()->final_sp,lookup.outcome()->final_dx,
            alignment.outcome()->final_di,lookup.outcome()->final_ax,
            caller.eon_function_six_flags_push,prepared,
            *alignment.outcome());
    }

    auto& next_caller = *next.eon_ega_draw_caller_;
    next_caller.eon_function_six_prepare_completed = true;
    next_caller.eon_function_six_address_helper_completed = true;
    next_caller.eon_function_six_source_segment = prepared.source_segment;
    next_caller.eon_function_six_source_offset = prepared.source_buffer_offset;
    next_caller.eon_function_six_source_width = prepared.source_width;
    next_caller.eon_function_six_source_width_groups = prepared.width_groups;
    next_caller.eon_function_six_source_height = prepared.source_height;
        next_caller.eon_function_six_source_plane_stride = prepared.image_byte_count_low;
    next_caller.eon_function_six_row_offset = prepared.bp_source_row_offset;
    next_caller.eon_function_six_stride = prepared.source_stride;
    next_caller.eon_function_six_lookup_ax = lookup.outcome()->final_ax;
    next_caller.eon_function_six_lookup_initial_ax = lookup.outcome()->initial_ax;
    next_caller.eon_function_six_lookup_bx = lookup.outcome()->final_bx;
    next_caller.eon_function_six_lookup_initial_dx = lookup.outcome()->initial_dx;
    next_caller.eon_function_six_lookup_dx = lookup.outcome()->final_dx;
    next_caller.eon_function_six_lookup_table_offset = lookup.outcome()->table_offset.value_or(0);
    next_caller.eon_function_six_lookup_final_sp = lookup.outcome()->final_sp;
    next_caller.eon_function_six_lookup_di = address_call.outcome()->registers.final_di;
    next_caller.eon_function_six_alignment_di = alignment.outcome()->final_di;
    if (!alignment.outcome()->first_mask_write || !alignment.outcome()->second_mask_write)
        throw std::runtime_error("Eon EGA alignment masks are absent");
    next_caller.eon_function_six_first_mask = alignment.outcome()->first_mask_write->value;
    next_caller.eon_function_six_second_mask = alignment.outcome()->second_mask_write->value;
    next_caller.eon_function_six_alignment_next_instruction =
        alignment.outcome()->next_instruction_address;
    next_caller.eon_function_six_unaligned_entry = std::move(unaligned_entry);
    if (aligned_setup) {
        next_caller.eon_function_six_destination_segment = aligned_setup->destination_segment;
        next_caller.eon_function_six_destination_offset = aligned_setup->destination_offset;
        next_caller.eon_function_six_destination_row_advance =
            aligned_setup->destination_row_advance;
        next_caller.eon_function_six_source_row_advance = aligned_setup->source_row_advance;
        next_caller.eon_function_six_setup_stack_pointer = aligned_setup->stack_pointer;
        next_caller.eon_function_six_setup_stack_pointer_before_popf =
            aligned_setup->stack_pointer_before_popf;
        next_caller.eon_function_six_setup_saved_flags = aligned_setup->saved_flags;
        next_caller.eon_function_six_setup_next_instruction =
            aligned_setup->next_instruction_address;
        next_caller.eon_function_six_setup_driver_branch_byte =
            aligned_setup->driver_branch_byte;
        next_caller.eon_function_six_first_mask = aligned_setup->first_mask;
        next_caller.eon_function_six_second_mask = aligned_setup->second_mask;
        next_caller.eon_function_six_copy_byte_count = aligned_setup->copy_byte_count;
        next_caller.eon_function_six_aligned_setup_completed = true;
        next_caller.eon_function_six_setup_popf_completed = aligned_setup->popf_completed;
        next_caller.eon_function_six_setup_driver_branch_byte_read =
            aligned_setup->driver_branch_byte_read;
        next_caller.eon_function_six_setup_cleanup_path = aligned_setup->cleanup_path;
    }
    next_caller.eon_function_six_lookup_dx_known = lookup.outcome()->dx_is_known;
    next_caller.eon_function_six_lookup_completed = true;
    next_caller.eon_function_six_lookup_carry = lookup.outcome()->carry;
    next_caller.eon_function_six_alignment_completed = true;
    next_caller.eon_function_six_next_instruction = active_next_instruction;
    next.effects_.insert(next.effects_.end(), {{0x08cf,"SOURCE_OFFSET",prepared.source_buffer_offset},
        {0x08cf,"SOURCE_SEGMENT",prepared.source_segment},
        {0x08cf,"SOURCE_WIDTH",prepared.source_width},
        {0x08cf,"SOURCE_HEIGHT",prepared.source_height},
        {0x08cf,"ROW_OFFSET",prepared.bp_source_row_offset},
        {0x08cf,"SOURCE_STRIDE",prepared.source_stride},
        {0x0908,"AX",address_call.outcome()->registers.final_ax},
        {0x0908,"DI",address_call.outcome()->registers.final_di},
        {0x0913,"AX",lookup_ax},{0x0913,"BP",*descriptor_lookup_bp},
        {0x0678,"AX",lookup.outcome()->final_ax},
        {0x0678,"BX",lookup.outcome()->final_bx},
        {0x0678,"DX_KNOWN",static_cast<std::uint16_t>(
            lookup.outcome()->dx_is_known ? 1U : 0U)},
        {0x091c,"DI",alignment.outcome()->final_di},
        {0x091c,"NEXT_IP",alignment.outcome()->next_instruction_address}});
    next.last_sequence_ = sequence;
    next.continuation_address_ = active_next_instruction;
    *this = std::move(next);
    runtime_memory = std::move(memory);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_planar_copy(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const std::span<const std::uint8_t> exact_ega_driver,
    NativeRuntimeMemory& runtime_memory) {
    if (expected_generation == 0 || !eon_ega_draw_caller_
        || eon_ega_draw_caller_->generation != expected_generation
        || !eon_ega_draw_caller_->eon_function_six_aligned_setup_completed
        || eon_ega_draw_caller_->eon_function_six_setup_next_instruction != 0x099a
        || eon_ega_draw_caller_->eon_function_six_planar_copy_completed) {
        throw std::runtime_error("Eon EGA copy is outside the active aligned full-byte branch");
    }
    auto next = *this;
    auto memory = runtime_memory;
    const auto& caller = *next.eon_ega_draw_caller_;
    const auto source_width_groups = static_cast<std::uint16_t>(
        (static_cast<std::uint32_t>(caller.eon_function_six_source_width) + 3U) / 4U);
    MillenniumDosVideoFunctionSixEgaPlaneCopySession copy(exact_ega_driver,memory,
        caller.eon_function_six_source_segment,caller.eon_function_six_row_offset,
        caller.eon_function_six_source_plane_stride,source_width_groups,
        caller.eon_function_six_source_row_advance,
        caller.eon_function_six_destination_segment,
        caller.eon_function_six_destination_offset,
        caller.eon_function_six_destination_row_advance,
        caller.eon_function_six_copy_byte_count,caller.descriptor_height,
        caller.eon_function_six_first_mask,caller.eon_function_six_second_mask,
        static_cast<std::uint8_t>(caller.eon_function_six_port_value >> 8U),
        caller.eon_function_six_setup_next_instruction,
        caller.eon_function_six_setup_driver_branch_byte);
    const auto& output = copy.outcome();
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-eon-ega-planar-copy-"
            + std::to_string(expected_generation) + "-"
            + std::to_string(eon_ega_draw_rows_.size()),true,{}};
    batch.effects.reserve(output.writes.size());
    for (const auto& write : output.writes) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar,write.plane,write.offset},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,
            write.value});
    }
    const auto applied = memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);

    auto& next_caller = *next.eon_ega_draw_caller_;
    next_caller.eon_function_six_planar_copy_completed = true;
    next_caller.eon_function_six_copy_height = output.height;
    next_caller.eon_function_six_plane_write_count =
        static_cast<std::uint32_t>(output.writes.size());
    next_caller.eon_function_six_unknown_masked_write_count =
        output.unknown_masked_write_count;
    next_caller.eon_function_six_plane_write_sha256 = output.copied_source_sha256;
    next_caller.eon_function_six_next_instruction = output.next_instruction_address;
    next.effects_.push_back({0x099a,"EGA_PLANAR_COPY_WRITES",
        static_cast<std::uint16_t>(output.writes.size())});
    next.effects_.push_back({0x09ec,"EGA_PLANAR_COPY_RETURN",output.next_instruction_address});
    next.last_sequence_ = sequence;
    next.continuation_address_ = output.next_instruction_address;
    *this = std::move(next);
    runtime_memory = std::move(memory);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_unaligned_first_xchg(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const std::span<const std::uint8_t> exact_ega_driver,
    MillenniumDosVirtualVgaEonCompatibilityService& virtual_vga,
    NativeRuntimeMemory& runtime_memory) {
    if (expected_generation == 0 || sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary
        || !eon_ega_draw_caller_
        || eon_ega_draw_caller_->generation != expected_generation
        || !eon_ega_draw_caller_->eon_function_six_prefix_completed
        || !eon_ega_draw_caller_->eon_function_six_alignment_completed
        || eon_ega_draw_caller_->eon_function_six_alignment_next_instruction != 0x0a5d
        || eon_ega_draw_caller_->eon_function_six_next_instruction != 0x0a5d
        || !eon_ega_draw_caller_->eon_function_six_unaligned_entry
        || eon_ega_draw_caller_->eon_function_six_unaligned_first_xchg
        || virtual_vga.checkpoint().generation != expected_generation
        || virtual_vga.checkpoint().current_mode != 0x0e
        || virtual_vga.checkpoint().ega_mode_register_profile
            != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (virtual_vga.checkpoint().ega_mode_graphics_controller_known_mask & 0x007fU)
            != 0x007fU
        || (virtual_vga.checkpoint().ega_sequencer_known_mask & (1U << 2U)) == 0) {
        throw std::runtime_error("Detached Eon EGA unaligned first-XCHG continuation");
    }
    auto next = *this;
    auto memory = runtime_memory;
    auto vga = virtual_vga.checkpoint();
    auto& caller = *next.eon_ega_draw_caller_;
    constexpr std::uint16_t descriptor_bx = 0x1349;
    const auto read_word = [&](const std::uint16_t segment, const std::uint16_t offset)
        -> std::optional<std::uint16_t> {
        const auto low = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment,offset});
        const auto high = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment,static_cast<std::uint16_t>(offset + 1U)});
        if (!low || !high) return std::nullopt;
        return static_cast<std::uint16_t>(*low
            | (static_cast<std::uint16_t>(*high) << 8U));
    };
    const auto x = read_word(caller.required_source_segment,
        static_cast<std::uint16_t>(descriptor_bx + 8U));
    const auto y = read_word(caller.required_source_segment,
        static_cast<std::uint16_t>(descriptor_bx + 0x0cU));
    if (!x || !y || *x != caller.eon_function_six_descriptor_x
        || (((*x ^ *y) & 3U) == 0)) {
        throw std::runtime_error("Eon EGA unaligned descriptor coordinates changed");
    }
    const auto x_phase = static_cast<std::uint8_t>(*x & 3U);
    const auto y_phase = static_cast<std::uint8_t>(*y & 3U);
    const auto shift_count = static_cast<std::uint8_t>(
        ((x_phase - y_phase) & 3U) * 2U);
    auto source_offset = caller.eon_function_six_row_offset;
    // $0a68 decrements SI; the borrow path at $0a6d increments it back.
    if (x_phase >= y_phase) {
        if (source_offset == 0)
            throw std::runtime_error("Eon EGA unaligned source adjustment underflows");
        --source_offset;
    }
    const auto first_mask = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        caller.eon_function_six_code_segment,0x01c5});
    const auto plane_bitmap = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        caller.eon_function_six_code_segment,0x0193});
    const auto& entry = *caller.eon_function_six_unaligned_entry;
    if (!first_mask || !plane_bitmap
        || *first_mask != static_cast<std::uint8_t>(0xffU >> (x_phase * 2U))) {
        throw std::runtime_error("Eon EGA unaligned first mask or plane bitmap is unknown");
    }
    // $0a8e initializes CH=1 and AX=$0102; the first $0abd OUT therefore
    // selects sequencer map mask 1. $0aae tests the same plane bit first.
    constexpr std::uint8_t first_plane_mask = 0x01;
    if (entry.entry_instruction_address != 0x0a5d
        || entry.next_instruction_address != 0x0aae
        || entry.mask_cleanup_taken
        || entry.destination_segment != caller.eon_function_six_lookup_dx
        || entry.destination_offset != caller.eon_function_six_alignment_di
        || entry.source_offset != source_offset
        || entry.shift_count != shift_count
        || entry.selected_plane_mask != first_plane_mask
        || !entry.selected_plane
        || (*plane_bitmap & first_plane_mask) == 0
        || caller.eon_function_six_lookup_dx != 0xa000
        || caller.eon_function_six_alignment_di >= 16'000U
        || vga.ega_graphics_controller_write_count
            == std::numeric_limits<std::uint64_t>::max()) {
        throw std::runtime_error("Eon EGA unaligned first plane is outside the owned mode-$0e path");
    }

    const auto map_mask_write = virtual_vga.execute_ega_unaligned_map_mask_write(
        exact_ega_driver,expected_generation,first_plane_mask);
    if (!map_mask_write.accepted)
        throw std::runtime_error(map_mask_write.error.empty()
            ? "Eon EGA unaligned sequencer map-mask write was rejected"
            : map_mask_write.error);
    if (*first_mask == 0xffU)
        throw std::runtime_error("Eon EGA unaligned first byte has no admitted first-edge write");
    const auto bit_mask_write = virtual_vga.execute_ega_unaligned_bit_mask_write(
        exact_ega_driver,expected_generation,0x0adc,*first_mask);
    if (!bit_mask_write.accepted)
        throw std::runtime_error(bit_mask_write.error.empty()
            ? "Eon EGA unaligned graphics bit-mask write was rejected"
            : bit_mask_write.error);
    vga = virtual_vga.checkpoint();

    MillenniumDosEgaLatchRegisterState registers;
    registers.graphics_controller = vga.ega_mode_graphics_controller_registers;
    registers.graphics_controller[8] = *first_mask == 0xffU ? 0xffU : *first_mask;
    registers.graphics_controller_known_mask = static_cast<std::uint16_t>(
        vga.ega_mode_graphics_controller_known_mask | (1U << 8U));
    registers.sequencer_map_mask = first_plane_mask;
    registers.sequencer_map_mask_known = true;
    const auto instruction = *first_mask == 0xffU ? std::uint16_t{0x0af8}
                                                   : std::uint16_t{0x0ae4};
    auto output = MillenniumDosEgaUnalignedCopySession::execute_first_xchg(
        exact_ega_driver,registers,memory,caller.eon_function_six_source_segment,
        source_offset,caller.eon_function_six_alignment_di,shift_count,instruction,
        "millennium-dos-title-eon-ega-unaligned-first-xchg-"
            + std::to_string(expected_generation) + "-"
            + std::to_string(caller.eon_draw_loop_outer_pass) + "-"
            + std::to_string(caller.eon_draw_loop_iteration));

    caller.eon_function_six_unaligned_first_xchg = output;
    caller.eon_function_six_next_instruction = output.next_instruction_address;
    next.effects_.insert(next.effects_.end(), {
        {0x0a5d,"UNALIGNED_X",*x},{0x0a5d,"UNALIGNED_Y",*y},
        {0x0a72,"SOURCE_SHIFT",shift_count},
        {0x0abe,"SEQUENCER_MAP_MASK",first_plane_mask},
        {output.xchg_instruction_address,"XCHG_AL_SOURCE",output.cpu_data_written},
        {output.xchg_instruction_address,"XCHG_AL_READ_RETURN",
            output.xchg.read_data_returned_in_al},
        {output.next_instruction_address,"NEXT_IP",output.next_instruction_address}});
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        if ((output.xchg.plane_write_mask & (1U << plane)) == 0) continue;
        next.memory_effects_.push_back({output.xchg_instruction_address,
            caller.eon_function_six_alignment_di,
            MillenniumDosTitleInitializationEffectWidth::byte,
            output.xchg.plane_values_after_write[plane],plane,true});
    }
    next.last_sequence_ = sequence;
    next.continuation_address_ = output.next_instruction_address;
    *this = std::move(next);
    runtime_memory = std::move(memory);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_unaligned_full_byte_xchg(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const std::span<const std::uint8_t> exact_ega_driver,
    MillenniumDosVirtualVgaEonCompatibilityService& virtual_vga,
    NativeRuntimeMemory& runtime_memory) {
    if (expected_generation == 0 || sequence != last_sequence_ + 1U
        || state_ != MillenniumDosTitleInitializationState::descriptor_loop_function_six_call_boundary
        || !eon_ega_draw_caller_
        || eon_ega_draw_caller_->generation != expected_generation
        || !eon_ega_draw_caller_->eon_function_six_unaligned_first_xchg
        || !eon_ega_draw_caller_->eon_function_six_unaligned_entry
        || eon_ega_draw_caller_->eon_function_six_unaligned_second_xchg
        || eon_ega_draw_caller_->eon_function_six_next_instruction != 0x0ae7
        || virtual_vga.checkpoint().generation != expected_generation
        || virtual_vga.checkpoint().current_mode != 0x0e
        || virtual_vga.checkpoint().ega_mode_register_profile
            != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (virtual_vga.checkpoint().ega_mode_graphics_controller_known_mask & 0x007fU)
            != 0x007fU
        || (virtual_vga.checkpoint().ega_sequencer_known_mask & (1U << 2U)) == 0) {
        throw std::runtime_error("Detached Eon EGA unaligned full-byte XCHG continuation");
    }

    auto next = *this;
    auto memory = runtime_memory;
    auto& caller = *next.eon_ega_draw_caller_;
    const auto& edge = *caller.eon_function_six_unaligned_first_xchg;
    const auto read_word = [&](const std::uint16_t segment, const std::uint16_t offset)
        -> std::optional<std::uint16_t> {
        const auto low = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment,offset});
        const auto high = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment,static_cast<std::uint16_t>(offset + 1U)});
        if (!low || !high) return std::nullopt;
        return static_cast<std::uint16_t>(*low
            | (static_cast<std::uint16_t>(*high) << 8U));
    };

    // The previous hash-bound setup consumed and validated the three caller
    // words at SS:$d9dc..$d9e2. Carry those owned values forward rather than
    // treating popped stack bytes as still initialized.
    const auto x = read_word(caller.required_source_segment,0x1351);
    const auto first_mask = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        caller.eon_function_six_code_segment,0x01c5});
    const auto second_mask = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        caller.eon_function_six_code_segment,0x01c6});
    const auto& entry = *caller.eon_function_six_unaligned_entry;
    if (!x || !first_mask || !second_mask
        || *x != caller.eon_function_six_descriptor_x
        || *first_mask != caller.eon_function_six_first_mask
        || *second_mask != caller.eon_function_six_second_mask
        || *first_mask == 0xffU
        || edge.xchg_instruction_address != 0x0ae4
        || edge.next_instruction_address != 0x0ae7
        || edge.source_offset == 0xfffeU
        || edge.destination_offset >= 15'999U
        || edge.shift_count > 7U) {
        throw std::runtime_error("Eon EGA unaligned full-byte caller inputs changed");
    }

    // $a80..$a85 computes ceil((source width + X phase) / 4). After
    // subtracting the first edge byte and any nonzero trailing edge mask,
    // $ae8's DEC BX leaves the JNG branch counter for the full-byte loop.
    const auto grouped_width = entry.grouped_width;
    const auto trailing_edge = static_cast<std::uint16_t>(entry.second_mask != 0 ? 1U : 0U);
    if (caller.eon_function_six_source_width_groups != entry.source_width_groups
        || grouped_width < static_cast<std::uint16_t>(trailing_edge + 1U))
        throw std::runtime_error("Eon EGA unaligned loop dimensions changed");
    const auto remaining_bx_after_ae8 = entry.interior_full_byte_count;
    const auto last_destination = static_cast<std::uint32_t>(edge.destination_offset) +
        remaining_bx_after_ae8 + trailing_edge;
    if (last_destination >= 16'000U
        || static_cast<std::uint32_t>(edge.source_offset) + 1U
            + remaining_bx_after_ae8 + trailing_edge >= 0x10000U) {
        throw std::runtime_error("Eon EGA unaligned full-byte loop exceeds its owned span");
    }

    auto next_virtual_vga = virtual_vga;
    if (remaining_bx_after_ae8 != 0) {
        const auto bit_mask_write = next_virtual_vga.execute_ega_unaligned_bit_mask_write(
            exact_ega_driver,expected_generation,0x0af0,0xffU);
        if (!bit_mask_write.accepted)
            throw std::runtime_error(bit_mask_write.error.empty()
                ? "Eon EGA unaligned full-byte bit-mask write was rejected"
                : bit_mask_write.error);
    }
    const auto vga = next_virtual_vga.checkpoint();
    if (vga.ega_sequencer_registers[2] != 0x01U)
        throw std::runtime_error("Eon EGA unaligned interior copy lost its plane-0 map mask");

    MillenniumDosEgaLatchRegisterState registers;
    registers.graphics_controller = vga.ega_mode_graphics_controller_registers;
    registers.graphics_controller_known_mask = static_cast<std::uint16_t>(
        vga.ega_mode_graphics_controller_known_mask | (1U << 8U));
    registers.sequencer_map_mask = vga.ega_sequencer_registers[2];
    registers.sequencer_map_mask_known = true;
    std::optional<MillenniumDosEgaUnalignedCopyOutcome> first_output;
    for (std::uint16_t byte_index = 0; byte_index < remaining_bx_after_ae8; ++byte_index) {
        auto output = MillenniumDosEgaUnalignedCopySession::execute_first_xchg(
            exact_ega_driver,registers,memory,edge.source_segment,
            static_cast<std::uint16_t>(edge.source_offset + 1U + byte_index),
            static_cast<std::uint16_t>(edge.destination_offset + 1U + byte_index),
            edge.shift_count,0x0af8,
            "millennium-dos-title-eon-ega-unaligned-full-byte-xchg-"
                + std::to_string(expected_generation) + "-"
                + std::to_string(caller.eon_draw_loop_outer_pass) + "-"
                + std::to_string(caller.eon_draw_loop_iteration) + "-"
                + std::to_string(byte_index));
        if (!first_output) first_output = output;
        next.effects_.insert(next.effects_.end(), {
            {0x0af1,"LODSB_SOURCE",output.second_source_byte},
            {0x0af8,"XCHG_AL_SOURCE",output.cpu_data_written},
            {0x0af8,"XCHG_AL_READ_RETURN",output.xchg.read_data_returned_in_al}});
        next.memory_effects_.reserve(next.memory_effects_.size() + 4U);
        for (std::uint8_t plane = 0; plane < 4U; ++plane) {
            if ((output.xchg.plane_write_mask & (1U << plane)) == 0) continue;
            next.memory_effects_.push_back({output.xchg_instruction_address,
                output.xchg.destination_offset,
                MillenniumDosTitleInitializationEffectWidth::byte,
                output.xchg.plane_values_after_write[plane],plane,true});
        }
    }

    std::optional<MillenniumDosEgaUnalignedCopyOutcome> trailing_output;
    if (trailing_edge != 0) {
        const auto bit_mask_write = next_virtual_vga.execute_ega_unaligned_bit_mask_write(
            exact_ega_driver,expected_generation,0x0b0a,
            caller.eon_function_six_second_mask);
        if (!bit_mask_write.accepted)
            throw std::runtime_error(bit_mask_write.error.empty()
                ? "Eon EGA unaligned trailing-edge bit-mask write was rejected"
                : bit_mask_write.error);
        const auto tail_vga = next_virtual_vga.checkpoint();
        MillenniumDosEgaLatchRegisterState tail_registers;
        tail_registers.graphics_controller = tail_vga.ega_mode_graphics_controller_registers;
        tail_registers.graphics_controller_known_mask = static_cast<std::uint16_t>(
            tail_vga.ega_mode_graphics_controller_known_mask | (1U << 8U));
        tail_registers.sequencer_map_mask = tail_vga.ega_sequencer_registers[2];
        tail_registers.sequencer_map_mask_known = true;
        trailing_output = MillenniumDosEgaUnalignedCopySession::execute_first_xchg(
            exact_ega_driver,tail_registers,memory,edge.source_segment,
            static_cast<std::uint16_t>(edge.source_offset + remaining_bx_after_ae8 + 1U),
            static_cast<std::uint16_t>(edge.destination_offset + remaining_bx_after_ae8 + 1U),
            edge.shift_count,0x0b10,
            "millennium-dos-title-eon-ega-unaligned-trailing-edge-xchg-"
                + std::to_string(expected_generation) + "-"
                + std::to_string(caller.eon_draw_loop_outer_pass) + "-"
                + std::to_string(caller.eon_draw_loop_iteration));
        next.effects_.insert(next.effects_.end(), {
            {0x0b0a,"GC8_TRAILING_MASK",caller.eon_function_six_second_mask},
            {0x0b0b,"LODSB_SOURCE",trailing_output->second_source_byte},
            {0x0b10,"XCHG_AL_SOURCE",trailing_output->cpu_data_written},
            {0x0b10,"XCHG_AL_READ_RETURN",
                trailing_output->xchg.read_data_returned_in_al}});
        next.memory_effects_.reserve(next.memory_effects_.size() + 4U);
        for (std::uint8_t plane = 0; plane < 4U; ++plane) {
            if ((trailing_output->xchg.plane_write_mask & (1U << plane)) == 0) continue;
            next.memory_effects_.push_back({trailing_output->xchg_instruction_address,
                trailing_output->xchg.destination_offset,
                MillenniumDosTitleInitializationEffectWidth::byte,
                trailing_output->xchg.plane_values_after_write[plane],plane,true});
        }
    }

    // At $0b14 the routine restores the per-row shadow registers, advances
    // DI/SI, and repeats for BP rows. It then advances the source by CS:$01c3,
    // tests CH against the four plane bits, and returns through $09ec. The
    // entry session owns the row/plane bounds and the exact code span.
    const auto& loop = *caller.eon_function_six_unaligned_entry;
    if (loop.height == 0 || loop.source_width_groups == 0
        || loop.destination_row_advance + loop.grouped_width != 80U
        || static_cast<std::uint16_t>(loop.source_row_advance_at_push
                + loop.grouped_width + 1U) != loop.source_width_groups
        || loop.destination_xchg_count != loop.grouped_width
        || loop.selected_plane_mask != 0x01U || !loop.selected_plane
        || loop.plane_bitmap == 0 || caller.eon_function_six_source_plane_stride == 0
        || *first_mask == 0xffU) {
        throw std::runtime_error("Eon EGA unaligned row/plane loop inputs are not owned");
    }
    const auto completed_xchg_count = static_cast<std::uint32_t>(
        loop.destination_xchg_count);
    const auto append_repeated_output = [&](
        const MillenniumDosEgaUnalignedCopyOutcome& output,
        const std::uint8_t plane_mask, const std::uint16_t row_index) {
        caller.eon_function_six_unaligned_repeated_xchgs.push_back(output);
        caller.eon_function_six_unaligned_repeated_plane_masks.push_back(plane_mask);
        caller.eon_function_six_unaligned_repeated_row_indices.push_back(row_index);
        next.effects_.insert(next.effects_.end(), {
            {output.xchg_instruction_address,"UNALIGNED_PLANE_MASK",plane_mask},
            {output.xchg_instruction_address,"UNALIGNED_ROW_INDEX",row_index},
            {output.xchg_instruction_address,"XCHG_AL_SOURCE",output.cpu_data_written},
            {output.xchg_instruction_address,"XCHG_AL_READ_RETURN",
                output.xchg.read_data_returned_in_al}});
        for (std::uint8_t plane = 0; plane < 4U; ++plane) {
            if ((output.xchg.plane_write_mask & (1U << plane)) == 0) continue;
            next.memory_effects_.push_back({output.xchg_instruction_address,
                output.xchg.destination_offset,
                MillenniumDosTitleInitializationEffectWidth::byte,
                output.xchg.plane_values_after_write[plane],plane,true});
        }
    };
    const auto execute_repeated_row = [&](const std::uint8_t plane_mask,
        const std::uint16_t plane_index, const std::uint16_t row_index) {
        const auto source_base = static_cast<std::uint32_t>(edge.source_offset)
            + static_cast<std::uint32_t>(plane_index)
                * caller.eon_function_six_source_plane_stride
            + static_cast<std::uint32_t>(row_index) * loop.source_width_groups;
        const auto destination_base = static_cast<std::uint32_t>(edge.destination_offset)
            + static_cast<std::uint32_t>(row_index) * 80U;
        const auto row_extent = completed_xchg_count;
        if (source_base + row_extent + 1U > 0xffffU
            || destination_base + row_extent >= 16'000U
            || destination_base % 80U + loop.grouped_width > 80U) {
            throw std::runtime_error("Eon EGA unaligned repeated row exceeds owned memory");
        }
        const auto write_first_mask = next_virtual_vga.execute_ega_unaligned_bit_mask_write(
            exact_ega_driver,expected_generation,0x0adc,*first_mask);
        if (!write_first_mask.accepted)
            throw std::runtime_error(write_first_mask.error.empty()
                ? "Eon EGA repeated first-edge mask write was rejected"
                : write_first_mask.error);
        auto current_vga = next_virtual_vga.checkpoint();
        MillenniumDosEgaLatchRegisterState row_registers;
        row_registers.graphics_controller = current_vga.ega_mode_graphics_controller_registers;
        row_registers.graphics_controller_known_mask = static_cast<std::uint16_t>(
            current_vga.ega_mode_graphics_controller_known_mask | (1U << 8U));
        row_registers.sequencer_map_mask = current_vga.ega_sequencer_registers[2];
        row_registers.sequencer_map_mask_known = true;
        auto first_row_output = MillenniumDosEgaUnalignedCopySession::execute_first_xchg(
            exact_ega_driver,row_registers,memory,edge.source_segment,
            static_cast<std::uint16_t>(source_base),
            static_cast<std::uint16_t>(destination_base),edge.shift_count,0x0ae4,
            "millennium-dos-title-eon-ega-repeat-first-edge-"
                + std::to_string(expected_generation) + "-"
                + std::to_string(caller.eon_draw_loop_outer_pass) + "-"
                + std::to_string(caller.eon_draw_loop_iteration) + "-"
                + std::to_string(plane_mask) + "-" + std::to_string(row_index));
        append_repeated_output(first_row_output,plane_mask,row_index);

        if (remaining_bx_after_ae8 != 0) {
            const auto write_full_mask = next_virtual_vga.execute_ega_unaligned_bit_mask_write(
                exact_ega_driver,expected_generation,0x0af0,0xffU);
            if (!write_full_mask.accepted)
                throw std::runtime_error(write_full_mask.error.empty()
                    ? "Eon EGA repeated full-byte mask write was rejected"
                    : write_full_mask.error);
            for (std::uint16_t byte_index = 0;
                byte_index < remaining_bx_after_ae8; ++byte_index) {
                current_vga = next_virtual_vga.checkpoint();
                row_registers.graphics_controller = current_vga.ega_mode_graphics_controller_registers;
                row_registers.graphics_controller_known_mask = static_cast<std::uint16_t>(
                    current_vga.ega_mode_graphics_controller_known_mask | (1U << 8U));
                row_registers.sequencer_map_mask = current_vga.ega_sequencer_registers[2];
                const auto output = MillenniumDosEgaUnalignedCopySession::execute_first_xchg(
                    exact_ega_driver,row_registers,memory,edge.source_segment,
                    static_cast<std::uint16_t>(source_base + 1U + byte_index),
                    static_cast<std::uint16_t>(destination_base + 1U + byte_index),
                    edge.shift_count,0x0af8,
                    "millennium-dos-title-eon-ega-repeat-full-byte-"
                        + std::to_string(expected_generation) + "-"
                        + std::to_string(caller.eon_draw_loop_outer_pass) + "-"
                        + std::to_string(caller.eon_draw_loop_iteration) + "-"
                        + std::to_string(plane_mask) + "-" + std::to_string(row_index)
                        + "-" + std::to_string(byte_index));
                append_repeated_output(output,plane_mask,row_index);
            }
        }
        if (trailing_edge != 0) {
            const auto write_tail_mask = next_virtual_vga.execute_ega_unaligned_bit_mask_write(
                exact_ega_driver,expected_generation,0x0b0a,*second_mask);
            if (!write_tail_mask.accepted)
                throw std::runtime_error(write_tail_mask.error.empty()
                    ? "Eon EGA repeated trailing-edge mask write was rejected"
                    : write_tail_mask.error);
            current_vga = next_virtual_vga.checkpoint();
            row_registers.graphics_controller = current_vga.ega_mode_graphics_controller_registers;
            row_registers.graphics_controller_known_mask = static_cast<std::uint16_t>(
                current_vga.ega_mode_graphics_controller_known_mask | (1U << 8U));
            row_registers.sequencer_map_mask = current_vga.ega_sequencer_registers[2];
            const auto output = MillenniumDosEgaUnalignedCopySession::execute_first_xchg(
                exact_ega_driver,row_registers,memory,edge.source_segment,
                static_cast<std::uint16_t>(source_base + remaining_bx_after_ae8 + 1U),
                static_cast<std::uint16_t>(destination_base + remaining_bx_after_ae8 + 1U),
                edge.shift_count,0x0b10,
                "millennium-dos-title-eon-ega-repeat-trailing-edge-"
                    + std::to_string(expected_generation) + "-"
                    + std::to_string(caller.eon_draw_loop_outer_pass) + "-"
                    + std::to_string(caller.eon_draw_loop_iteration) + "-"
                    + std::to_string(plane_mask) + "-" + std::to_string(row_index));
            append_repeated_output(output,plane_mask,row_index);
        }
    };

    std::uint16_t completed_rows = 1U;
    for (std::uint16_t row_index = 1U; row_index < loop.height; ++row_index) {
        execute_repeated_row(0x01U,0U,row_index);
        ++completed_rows;
    }
    std::uint8_t completed_planes = 1U;
    for (std::uint16_t plane_index = 1U; plane_index < 4U; ++plane_index) {
        const auto plane_mask = static_cast<std::uint8_t>(1U << plane_index);
        if ((loop.plane_bitmap & plane_mask) == 0) continue;
        const auto map_mask = next_virtual_vga.execute_ega_unaligned_map_mask_write(
            exact_ega_driver,expected_generation,plane_mask);
        if (!map_mask.accepted)
            throw std::runtime_error(map_mask.error.empty()
                ? "Eon EGA unaligned plane iteration was rejected"
                : map_mask.error);
        ++completed_planes;
        for (std::uint16_t row_index = 0; row_index < loop.height; ++row_index) {
            execute_repeated_row(plane_mask,plane_index,row_index);
            ++completed_rows;
        }
    }
    if (completed_planes != std::popcount(static_cast<std::uint8_t>(loop.plane_bitmap & 0x0fU))
        || completed_rows != static_cast<std::uint16_t>(completed_planes * loop.height)) {
        throw std::runtime_error("Eon EGA unaligned row/plane loop ended outside its bitmap");
    }
    const auto restored = next_virtual_vga.execute_ega_unaligned_restore_writes(
        exact_ega_driver,expected_generation);
    if (!restored.accepted)
        throw std::runtime_error(restored.error.empty()
            ? "Eon EGA unaligned return register writes were rejected"
            : restored.error);

    caller.eon_function_six_unaligned_remaining_bx = 0;
    caller.eon_function_six_unaligned_full_byte_xchg_count = remaining_bx_after_ae8;
    caller.eon_function_six_unaligned_second_xchg = first_output;
    caller.eon_function_six_unaligned_trailing_edge_xchg = trailing_output;
    caller.eon_function_six_unaligned_completed_row_count = completed_rows;
    caller.eon_function_six_unaligned_completed_plane_count = completed_planes;
    caller.eon_function_six_next_instruction = 0x09fd;
    next.effects_.insert(next.effects_.end(), {
        {0x0ae7,"INC_DI",static_cast<std::uint16_t>(edge.destination_offset + 1U)},
        {0x0ae8,"DEC_BX",remaining_bx_after_ae8},
        {0x0af0,"GC8_BIT_MASK",0xffU},
        {0x0b14,"EON_UNALIGNED_COMPLETED_ROWS",completed_rows},
        {0x0b22,"EON_UNALIGNED_COMPLETED_PLANES",completed_planes},
        {0x09ec,"GC3_RESTORE",0},
        {0x09f3,"GC8_RESTORE",0xffU},
        {0x09f7,"SEQUENCER_MAP_MASK_RESTORE",0x0fU},
        {0x09fd,"NEXT_IP",0x09fd}});
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x09fd;
    *this = std::move(next);
    runtime_memory = std::move(memory);
    virtual_vga = std::move(next_virtual_vga);
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_ega_draw_loop_tail(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const std::span<const std::uint8_t> exact_titles_executable,
    const std::span<const std::uint8_t> exact_ega_driver) {
    constexpr std::string_view expected_title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view draw_loop_sha =
        "d006afa900700e8775106dc025fb4efc8051ec789ad2ea74b62e98e3f29d7925";
    constexpr std::string_view outer_loop_tail_sha =
        "780b482cea1ea1015d840054b79cac974fe570382f49bc4abd93e2457544d2ca";
    constexpr std::string_view draw_helper_sha =
        "073684a388877e8cb3ffa5184e1dbd7d4a8e1d965487ea0e074106fd71fe61e1";
    constexpr std::string_view loading_helper_sha =
        "5dd6c91b71a610f979519a1e500f906aff34cdc707fabef9688ebb1526e83927";
    constexpr std::string_view loading_string_sha =
        "1db412f70481caefc39f1fd0d330b05cef0638ce34735f44d6ec56e7b2318594";
    constexpr std::string_view title_wrapper_sha =
        "5d17daad68e9062dc6852ae76740db4afdcb81555ba9fb7d15d4e4aa8d088175";
    constexpr std::string_view expected_ega_driver_sha =
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
    constexpr std::string_view ega_dispatcher_sha =
        "a7d507882cf6bfe5b51db64b2dfb3ea8dd66f9d032b52622af2edac0a5ba81aa";
    constexpr std::uint16_t initial_si = 0x1768;
    constexpr std::uint16_t initial_cx = 0x000f;
    const bool aligned_transfer_complete = eon_ega_draw_caller_
        && eon_ega_draw_caller_->eon_function_six_planar_copy_completed
        && eon_ega_draw_caller_->eon_function_six_next_instruction == 0x09fd;
    const bool unaligned_transfer_complete = eon_ega_draw_caller_
        && eon_ega_draw_caller_->eon_function_six_unaligned_entry
        && eon_ega_draw_caller_->eon_function_six_next_instruction == 0x09fd
        && eon_ega_draw_caller_->eon_function_six_unaligned_completed_plane_count != 0
        && eon_ega_draw_caller_->eon_function_six_unaligned_completed_row_count
            == static_cast<std::uint16_t>(
                eon_ega_draw_caller_->eon_function_six_unaligned_completed_plane_count
                * eon_ega_draw_caller_->eon_function_six_unaligned_entry->height);
    if (expected_generation == 0 || !eon_ega_draw_caller_)
        throw std::runtime_error("Eon EGA draw-loop caller is absent");
    const auto& active_caller = *eon_ega_draw_caller_;
    if (active_caller.generation != expected_generation
        || active_caller.eon_draw_loop_tail_completed)
        throw std::runtime_error("Eon EGA draw-loop generation or tail state is detached");
    const auto expected_call_sp = static_cast<std::uint16_t>(
        active_caller.loading_string_glyph || active_caller.eon_draw_loop_outer_pass >= 5U
            ? 0xd9f6U : 0xd9f8U);
    const auto expected_dispatch_sp = static_cast<std::uint16_t>(expected_call_sp - 18U);
    if (active_caller.eon_call_stack_segment != child_code_segment_
        || active_caller.eon_call_stack_pointer != expected_call_sp
        || active_caller.eon_dispatch_stack_pointer != expected_dispatch_sp
        || active_caller.eon_function_six_handler_initial_sp
            != static_cast<std::uint16_t>(expected_dispatch_sp - 2U))
        throw std::runtime_error("Eon EGA draw-loop shadow stack does not match the caller");
    if (active_caller.table_word_zero != static_cast<std::uint16_t>(
            0x001cU + 0x12U * active_caller.eon_draw_loop_iteration)
        || active_caller.table_word_two != 0x007c)
        throw std::runtime_error("Eon EGA draw-loop row descriptor is detached");
    if (sequence != last_sequence_ + 1U)
        throw std::runtime_error("Eon EGA draw-loop sequence is detached");
    if (!aligned_transfer_complete && !unaligned_transfer_complete)
        throw std::runtime_error("Eon EGA transfer did not reach the hash-bound RET at $09fd");
    if (exact_titles_executable.size() != 7'022
        || to_hex(sha256(exact_titles_executable)) != expected_title_sha
        || exact_titles_executable.size() < 0x1829U + 7U
        || exact_titles_executable.size() < 0x183dU + 4U
        || to_hex(sha256(exact_titles_executable.subspan(0x1817U, 0x1aU)))
            != draw_loop_sha
        || to_hex(sha256(exact_titles_executable.subspan(0x183dU, 4U)))
            != outer_loop_tail_sha
        || to_hex(sha256(exact_titles_executable.subspan(0x1612U, 0x56U)))
            != draw_helper_sha
        || (active_caller.loading_string_glyph
            && (to_hex(sha256(exact_titles_executable.subspan(0x17b7U,0x40U)))
                    != loading_helper_sha
                || to_hex(sha256(exact_titles_executable.subspan(0x1784U,0x10U)))
                    != loading_string_sha))
        || to_hex(sha256(exact_titles_executable.subspan(0x22U, 13U)))
            != title_wrapper_sha
        || exact_ega_driver.size() != 4'632
        || to_hex(sha256(exact_ega_driver)) != expected_ega_driver_sha
        || to_hex(sha256(exact_ega_driver.first(19U))) != ega_dispatcher_sha
        || exact_ega_driver[0x09fdU] != 0xc3U)
        throw std::runtime_error("Detached Eon EGA draw-loop media spans");

    // At $1764 the caller's exact pushes and CALLs determine SP. Track the
    // wrapper CALL, five saved registers, INT frame, dispatcher CALL, handler
    // RET, IRET, wrapper pops/RET, and helper RET as Eon shadow-stack effects.
    // No bytes are read from or written to guest stack memory here.
    auto next = *this;
    auto& caller = *next.eon_ega_draw_caller_;
    auto shadow_sp = caller.eon_call_stack_pointer;
    const auto apply_stack_delta = [&shadow_sp](const int delta) {
        const auto candidate = static_cast<int>(shadow_sp) + delta;
        if (candidate < 0 || candidate > 0xffff)
            throw std::runtime_error("Eon EGA shadow stack exceeds the DOS segment");
        shadow_sp = static_cast<std::uint16_t>(candidate);
    };
    apply_stack_delta(-2); // CALL $0122 stores return $1767.
    for (unsigned index = 0; index < 5; ++index) apply_stack_delta(-2);
    apply_stack_delta(-6); // INT $91 frame: IP, CS, FLAGS.
    if (shadow_sp != caller.eon_dispatch_stack_pointer)
        throw std::runtime_error("Eon EGA shadow INT frame misses dispatcher SP");
    apply_stack_delta(-2); // Dispatcher CALL [DI+$20] stores return $0012.
    if (shadow_sp != caller.eon_function_six_handler_initial_sp)
        throw std::runtime_error("Eon EGA shadow handler entry SP is inconsistent");
    apply_stack_delta(2); // Handler RET at $09fd.
    caller.eon_draw_loop_sp_at_handler_ret = shadow_sp;
    apply_stack_delta(6); // Dispatcher IRET at $0012.
    caller.eon_draw_loop_sp_at_dispatch_iret = shadow_sp;
    for (unsigned index = 0; index < 5; ++index) apply_stack_delta(2);
    apply_stack_delta(2); // Wrapper RET at $012e to $1767.
    caller.eon_draw_loop_sp_at_wrapper_ret = shadow_sp;
    apply_stack_delta(2); // RET at $1767 to its hash-bound caller continuation.
    caller.eon_draw_loop_sp_at_helper_ret = shadow_sp;
    if (shadow_sp != static_cast<std::uint16_t>(caller.eon_call_stack_pointer + 2U))
        throw std::runtime_error("Eon EGA shadow return chain did not reach its caller frame");
    caller.eon_draw_loop_sp_at_loop_tail = shadow_sp;
    caller.eon_draw_loop_tail_completed = true;
    caller.eon_draw_loop_return_chain_completed = true;
    caller.eon_draw_loop_shadow_stack_segment = child_code_segment_;
    caller.eon_draw_loop_saved_si_address = static_cast<std::uint16_t>(
        caller.eon_call_stack_pointer + 2U);
    if (active_caller.loading_string_glyph) {
        const auto glyph_index = static_cast<unsigned>(
            active_caller.loading_string_glyph_index);
        if (glyph_index >= 15U
            || glyph_index != eon_loading_string_next_glyph_index_
            || active_caller.eon_draw_loop_row_index != glyph_index
            || active_caller.loading_string_character
                != exact_titles_executable[0x1784U + glyph_index])
            throw std::runtime_error("Eon loading-string glyph return is detached from its character");
        const auto saved_si = static_cast<std::uint16_t>(0x1885U + glyph_index);
        const auto saved_bx = static_cast<std::uint16_t>(0x1768U + 4U * glyph_index);
        const auto saved_cx = static_cast<std::uint16_t>(15U - glyph_index);
        caller.eon_draw_loop_saved_bx_address = static_cast<std::uint16_t>(
            caller.eon_call_stack_pointer + 4U);
        caller.eon_draw_loop_saved_cx_address = static_cast<std::uint16_t>(
            caller.eon_call_stack_pointer + 6U);
        caller.eon_draw_loop_saved_si = saved_si;
        caller.eon_draw_loop_saved_bx = saved_bx;
        caller.eon_draw_loop_saved_cx = saved_cx;
        caller.eon_draw_loop_next_si = saved_si;
        caller.eon_draw_loop_next_bx = static_cast<std::uint16_t>(saved_bx + 4U);
        caller.eon_draw_loop_next_cx = static_cast<std::uint16_t>(saved_cx - 1U);
        caller.eon_draw_loop_next_sp = static_cast<std::uint16_t>(shadow_sp + 6U);
        caller.eon_draw_loop_next_instruction = glyph_index == 14U ? 0x18f0U : 0x18bdU;
        caller.eon_draw_loop_iteration = static_cast<std::uint16_t>(eon_ega_draw_rows_.size() + 1U);
        caller.eon_draw_loop_row_index = static_cast<std::uint16_t>(glyph_index);
        next.eon_ega_draw_rows_.push_back(caller);
        next.eon_ega_loading_glyphs_.push_back(caller);
        ++next.eon_loading_string_next_glyph_index_;
        next.effects_.insert(next.effects_.end(), {
            {0x18e8,"EON_SHADOW_POP_SI",saved_si},
            {0x18e9,"EON_SHADOW_POP_BX",saved_bx},
            {0x18ea,"BX",static_cast<std::uint16_t>(saved_bx + 4U)},
            {0x18ed,"EON_SHADOW_POP_CX",saved_cx},
            {0x18ee,"CX",caller.eon_draw_loop_next_cx},
            {0x18ee,"NEXT_IP",caller.eon_draw_loop_next_instruction}});
        next.last_sequence_ = sequence;
        next.continuation_address_ = caller.eon_draw_loop_next_instruction;
        next.state_ = glyph_index == 14U
            ? MillenniumDosTitleInitializationState::descriptor_loop_loading_string_terminator_boundary
            : MillenniumDosTitleInitializationState::descriptor_loop_loading_string_boundary;
        *this = std::move(next);
        return;
    }
    caller.eon_draw_loop_saved_bx_address = 0;
    caller.eon_draw_loop_saved_cx_address = static_cast<std::uint16_t>(
        caller.eon_call_stack_pointer + 4U);
    const auto row_index = active_caller.eon_draw_loop_row_index;
    if (row_index >= 15U || active_caller.eon_draw_loop_outer_pass
            != eon_draw_outer_pass_base_ + eon_draw_outer_pass_count_)
        throw std::runtime_error("Eon EGA inner draw row is detached from its outer pass");
    const auto iteration = static_cast<std::uint16_t>(eon_ega_draw_rows_.size() + 1U);
    const auto current_si = static_cast<std::uint16_t>(initial_si + 4U * row_index);
    const auto current_cx = static_cast<std::uint16_t>(initial_cx - row_index);
    caller.eon_draw_loop_saved_si = current_si;
    caller.eon_draw_loop_saved_cx = current_cx;
    caller.eon_draw_loop_row_index = row_index;
    caller.eon_draw_loop_outer_pass = static_cast<std::uint16_t>(
        eon_draw_outer_pass_base_ + eon_draw_outer_pass_count_);
    caller.eon_draw_loop_next_si = static_cast<std::uint16_t>(current_si + 4U);
    caller.eon_draw_loop_next_bx = 0;
    caller.eon_draw_loop_next_cx = static_cast<std::uint16_t>(current_cx - 1U);
    caller.eon_draw_loop_next_sp = static_cast<std::uint16_t>(shadow_sp + 4U);
    caller.eon_draw_loop_next_instruction =
        caller.eon_draw_loop_next_cx != 0 ? 0x191fU : 0x1930U;
    caller.eon_draw_loop_iteration = iteration;
    next.eon_ega_draw_rows_.push_back(caller);
    next.effects_.insert(next.effects_.end(), {
        {0x1929,"EON_SHADOW_POP_SI",current_si},
        {0x192a,"EON_SHADOW_POP_CX",current_cx},
        {0x192b,"SI",caller.eon_draw_loop_next_si},
        {0x192e,"CX",caller.eon_draw_loop_next_cx},
        {0x192e,"NEXT_IP",caller.eon_draw_loop_next_instruction}});
    next.last_sequence_ = sequence;
    if (row_index == 14U) {
        if (caller.eon_draw_loop_next_instruction != 0x1930U
            || next.eon_draw_outer_cx_initial_ == 0
            || next.eon_draw_outer_cx_remaining_ == 0
            || next.eon_draw_outer_cx_remaining_ > 32U
            || next.eon_draw_outer_pass_count_ >= next.eon_draw_outer_cx_initial_) {
            throw std::runtime_error("Eon EGA outer wait loop lacks a bounded owned CX");
        }
        const auto popped_cx = next.eon_draw_outer_cx_remaining_;
        const auto loop_cx = static_cast<std::uint16_t>(popped_cx - 1U);
        ++next.eon_draw_outer_pass_count_;
        next.eon_draw_outer_cx_remaining_ = loop_cx;
        next.effects_.insert(next.effects_.end(), {
            {0x193d,"EON_SHADOW_POP_OUTER_CX",popped_cx},
            {0x193e,"CX",loop_cx},
            {0x193e,"NEXT_IP",static_cast<std::uint16_t>(
                loop_cx != 0 ? 0x1933U : 0x1940U)}});
        if (loop_cx != 0) {
            next.eon_ega_draw_caller_.reset();
            next.state_ = MillenniumDosTitleInitializationState::
                descriptor_loop_wait_private_interrupt_boundary;
            next.boundary_ = {0x1937,0x0122,0x0127,0x91,0x0013,
                0,0,false,false};
            next.continuation_address_ = 0x0127;
        } else {
            next.eon_draw_outer_loop_completed_ = true;
            next.state_ = MillenniumDosTitleInitializationState::
                descriptor_loop_outer_wait_complete_boundary;
            next.continuation_address_ = next.eon_draw_outer_terminal_address_;
        }
    }
    *this = std::move(next);
}

void MillenniumDosTitleInitializationSession::advance_descriptor_mode_two_return() {
    const bool initial_eon_p00 = descriptor_loop_owned_
        && descriptor_loop_iteration_ == 0 && eon_p00_payload_decoded_
        && (selected_mode_ == 1 || selected_mode_ == 4);
    if (!((state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_returned
            && continuation_address_ == 0x16e8)
        ||(state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_returned
            && continuation_address_ == 0x163a)
        ||(state_ == MillenniumDosTitleInitializationState::descriptor_mode_one_return_boundary
            &&continuation_address_ == 0x14dc))
        || (!initial_eon_p00 && descriptor_loop_iteration_<1)
        || descriptor_loop_iteration_>37)
        throw std::runtime_error("Detached Millennium DOS descriptor loop return");
    if(!descriptor_loop_owned_&&descriptor_loop_iteration_==2){
        continuation_address_=0x1963;
        state_=MillenniumDosTitleInitializationState::post_descriptor_loop_return_boundary;
        return;
    }
    if(descriptor_loop_iteration_==37){
        effects_.insert(effects_.end(),{{0x1963,"DX",0x0170},{0x1964,"CX",1},{0x1965,"CX",0}});
        continuation_address_=0x1967;
        state_=MillenniumDosTitleInitializationState::descriptor_loop_complete_boundary;
        return;
    }
    // Each owned $1947/$1948 frame saves the remaining count and fixed stride.
    const auto saved_cx=static_cast<std::uint16_t>(38-descriptor_loop_iteration_);
    const auto next_index=static_cast<std::uint16_t>(descriptor_loop_iteration_+1);
    const auto table_displacement=static_cast<std::uint16_t>(next_index*12U);
    const auto first_pointer=latest_local_word(memory_effects_,0x010c);
    const auto second_pointer=latest_local_word(memory_effects_,0x0110);
    const auto source_offset=latest_local_word(memory_effects_,0x0e4a);
    const auto source_segment=latest_local_word(memory_effects_,0x0e4c);
    const auto destination_segment=latest_local_word(memory_effects_,0x0e48);
    if(!first_pointer||!second_pointer||!source_offset||!source_segment||!destination_segment)
        throw std::runtime_error("Missing Millennium DOS next descriptor loop state");
    const auto advanced_first=static_cast<std::uint16_t>(*first_pointer+0x0170);
    const auto advanced_second=static_cast<std::uint16_t>(*second_pointer+0x0170);
    memory_effects_.push_back({0x1950,0x010c,
        MillenniumDosTitleInitializationEffectWidth::word,advanced_first});
    memory_effects_.push_back({0x1959,0x0110,
        MillenniumDosTitleInitializationEffectWidth::word,advanced_second});
    effects_.insert(effects_.end(),{{0x1963,"DX",0x0170},{0x1964,"CX",saved_cx},
        {0x1965,"CX",static_cast<std::uint16_t>(saved_cx-1U)},{0x1949,"SI",0x010c},
        {0x194c,"AX",*first_pointer},{0x194e,"AX",advanced_first},
        {0x1952,"SI",0x0110},{0x1955,"AX",*second_pointer},
        {0x1957,"AX",advanced_second},{0x195b,"AX",0x0026},
        {0x195e,"AX",next_index},{0x1390,"CX",0x000c},
        {0x1393,"AX",table_displacement},{0x1395,"SI",static_cast<std::uint16_t>(*source_offset+table_displacement)},
        {0x1395,"DS",*source_segment},{0x139a,"DI",0},
        {0x139a,"ES",*destination_segment},{0x139f,"DX",*destination_segment},
        {0x13a1,"BX",0},{0x13a4,"ES",child_code_segment_},{0x13a5,"DI",0x138c}});
    far_read_boundary_={0x13aa,*source_segment,
        static_cast<std::uint16_t>(*source_offset+table_displacement),2,child_code_segment_,0x138c};
    continuation_address_=0x13aa;
    state_=MillenniumDosTitleInitializationState::post_descriptor_next_loop_far_read_boundary;
    descriptor_loop_iteration_=next_index;
}
bool MillenniumDosTitleInitializationSession::descriptor_loop_can_drive() const {
    if(selected_mode_!=1&&selected_mode_!=2&&selected_mode_!=4)return false;
    if(descriptor_loop_iteration_==0){
        if(!eon_p00_payload_decoded_ || (selected_mode_!=1 && selected_mode_!=4))return false;
        using S=MillenniumDosTitleInitializationState;
        return state_==S::post_descriptor_first_loop_mode_four_body_boundary
            || (selected_mode_==1 && (state_==S::post_descriptor_first_loop_mode_one_header_byte_boundary
                || state_==S::descriptor_mode_one_translation_boundary
                || state_==S::post_descriptor_next_loop_far_read_boundary));
    }
    if(descriptor_loop_iteration_>37)return false;
    if(!descriptor_loop_owned_){
        if(descriptor_loop_iteration_!=1)return false;
        using S=MillenniumDosTitleInitializationState;
        return state_==S::post_descriptor_first_loop_far_read_boundary
            ||state_==S::post_descriptor_first_loop_mode_one_header_byte_boundary
            ||state_==S::post_descriptor_first_loop_mode_two_header_byte_boundary
            ||state_==S::post_descriptor_first_loop_mode_two_header_second_byte_boundary
            ||state_==S::post_descriptor_first_loop_mode_two_header_word_boundary
            ||state_==S::post_descriptor_first_loop_mode_four_header_byte_boundary
            ||state_==S::post_descriptor_first_loop_mode_four_header_second_byte_boundary
            ||state_==S::post_descriptor_first_loop_mode_four_header_word_boundary
            ||state_==S::post_descriptor_first_loop_mode_four_body_boundary
            ||state_==S::post_descriptor_first_loop_other_header_byte_boundary;
    }
    using S=MillenniumDosTitleInitializationState;
    switch(state_){
    case S::post_descriptor_first_loop_mode_one_header_byte_boundary:
    case S::descriptor_mode_one_translation_boundary:
        return selected_mode_==1;
    case S::post_descriptor_first_loop_far_read_boundary:
    case S::post_descriptor_next_loop_far_read_boundary:
    case S::post_descriptor_first_loop_record_word_read_boundary:
    case S::post_descriptor_first_loop_second_word_read_boundary:
    case S::post_descriptor_first_loop_third_word_read_boundary:
    case S::post_descriptor_first_loop_byte_read_boundary:
    case S::post_descriptor_first_loop_second_byte_read_boundary:
    case S::post_descriptor_first_loop_encoded_payload_byte_boundary:
    case S::post_descriptor_first_loop_encoded_stream_byte_boundary:
    case S::post_descriptor_first_loop_encoded_high_nibble_byte_boundary:
    case S::post_descriptor_first_loop_encoded_xlat_byte_boundary:
    case S::post_descriptor_first_loop_encoded_high_xlat_byte_boundary:
    case S::post_descriptor_first_loop_encoded_escape_word_boundary:
    case S::post_descriptor_first_loop_encoded_high_escape_word_boundary:
    case S::post_descriptor_first_loop_encoded_mode_two_word_boundary:
    case S::post_descriptor_first_loop_encoded_high_mode_two_word_boundary:
    case S::post_descriptor_first_loop_encoded_mode_two_escape_word_boundary:
    case S::post_descriptor_first_loop_encoded_high_mode_two_escape_word_boundary:
    case S::post_descriptor_first_loop_encoded_mode_two_second_escape_word_boundary:
    case S::post_descriptor_first_loop_encoded_high_mode_two_second_escape_word_boundary:
    case S::post_descriptor_first_loop_mode_two_header_byte_boundary:
    case S::post_descriptor_first_loop_mode_two_header_second_byte_boundary:
    case S::post_descriptor_first_loop_mode_two_header_word_boundary:
    case S::post_descriptor_first_loop_mode_two_source_byte_boundary:
    case S::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary:
    case S::post_descriptor_first_loop_mode_two_second_source_byte_boundary:
    case S::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary:
        return true;
    case S::post_descriptor_first_loop_mode_four_header_byte_boundary:
    case S::post_descriptor_first_loop_mode_four_header_second_byte_boundary:
    case S::post_descriptor_first_loop_mode_four_header_word_boundary:
    case S::post_descriptor_first_loop_mode_four_body_boundary:
        return selected_mode_==4;
    default:return false;
    }
}

void MillenniumDosTitleInitializationSession::advance_eon_owned_graphics_far_read(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_title_library,
    const NativeRuntimeMemory& runtime_memory) {
    constexpr std::string_view library_sha =
        "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
    using S = MillenniumDosTitleInitializationState;
    const bool descriptor = state_ == S::graphics_descriptor_far_read_boundary;
    const bool mode_four_header_byte =
        state_ == S::post_descriptor_first_loop_mode_four_header_byte_boundary
        || state_ == S::post_descriptor_first_loop_mode_four_header_second_byte_boundary;
    const bool mode_four_header_word =
        state_ == S::post_descriptor_first_loop_mode_four_header_word_boundary;
    const bool word = state_ == S::graphics_record_word_read_boundary
        || state_ == S::graphics_record_second_word_read_boundary
        || state_ == S::graphics_record_third_word_read_boundary
        || mode_four_header_word;
    const bool byte = state_ == S::graphics_record_byte_read_boundary
        || state_ == S::graphics_record_second_byte_read_boundary
        || mode_four_header_byte;
    const auto source_segment = byte ? far_byte_boundary_.source_segment
                                     : far_read_boundary_.source_segment;
    const auto source_offset = byte ? far_byte_boundary_.source_offset
                                    : far_read_boundary_.source_offset;
    const auto instruction_address = byte ? far_byte_boundary_.instruction_address
                                          : far_read_boundary_.instruction_address;
    if ((!descriptor && !word && !byte) || sequence != last_sequence_ + 1U
        || exact_title_library.size() != 18907
        || to_hex(sha256(exact_title_library)) != library_sha) {
        throw std::runtime_error(
            "Eon graphics descriptor read lacks its exact loaded TITLE.LIB boundary");
    }
    const auto base_low = runtime_memory.read_byte({
        NativeRuntimeAddressSpace::dos_segmented, child_code_segment_, 0x0e48});
    const auto base_high = runtime_memory.read_byte({
        NativeRuntimeAddressSpace::dos_segmented, child_code_segment_, 0x0e49});
    if (!base_low || !base_high)
        throw std::runtime_error("Eon TITLE.LIB base is not initialized in title memory");
    const auto library_segment = static_cast<std::uint16_t>(*base_low
        | (static_cast<std::uint16_t>(*base_high) << 8U));
    const auto segment_delta = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(exact_title_library[4]) << 8U);
    const auto source_base = static_cast<std::uint32_t>(library_segment)
        + segment_delta;
    if (library_segment == 0 || source_segment < source_base
        || source_base > 0xffffU)
        throw std::runtime_error("Eon graphics descriptor source precedes the loaded TITLE.LIB base");
    const auto relative = static_cast<std::uint32_t>(
        source_segment - source_base) * 16U + source_offset;
    const std::size_t width = descriptor ? 4U : word ? 2U : 1U;
    if (relative > exact_title_library.size()
        || width > exact_title_library.size() - relative
        || relative > title_library_first_read_count_
        || width > title_library_first_read_count_ - relative) {
        throw std::runtime_error(
            "Eon graphics descriptor pointer is outside exact TITLE.LIB bytes");
    }
    for (std::size_t index = 0; index < width; ++index) {
        // The DOS allocator writes through canonical library-segment:offset
        // addresses.  The guest's relocated segment:offset can alias that
        // same real-mode byte, while NativeRuntimeMemory intentionally keeps
        // segmented keys distinct; resolve the proven alias into the owned
        // allocation before reading it.
        const auto actual = runtime_memory.read_byte({
            NativeRuntimeAddressSpace::dos_segmented,
            library_segment, static_cast<std::uint16_t>(relative + index)});
        if (!actual || *actual != exact_title_library[relative + index]) {
            throw std::runtime_error("Eon graphics descriptor source differs from hash-bound TITLE.LIB (relative="
                +std::to_string(relative)+", source="
                +std::to_string(source_segment)+":"
                +std::to_string(source_offset)+", base="
                +std::to_string(library_segment)+", delta="
                +std::to_string(segment_delta)+", index="
                +std::to_string(index)+", expected="
                +std::to_string(exact_title_library[relative+index])+", actual="
                +(actual?std::to_string(*actual):std::string("uninitialized"))+ ")");
        }
    }
    if (descriptor) {
        const auto low = runtime_memory.read_byte({
            NativeRuntimeAddressSpace::dos_segmented, child_code_segment_, 0x0e48});
        const auto high = runtime_memory.read_byte({
            NativeRuntimeAddressSpace::dos_segmented, child_code_segment_, 0x0e49});
        if (!low || !high) {
            throw std::runtime_error(
                "Eon graphics descriptor destination segment is not initialized");
        }
        const auto destination = static_cast<std::uint16_t>(*low
            | (static_cast<std::uint16_t>(*high) << 8U));
        if (destination != library_segment)
            throw std::runtime_error(
                "Eon graphics descriptor destination differs from its owned library allocation");
        eon_descriptor_destination_segment_ = destination;
        const auto word_at = [&](const std::size_t index) {
            return static_cast<std::uint16_t>(exact_title_library[relative + index]
                | (static_cast<std::uint16_t>(exact_title_library[relative + index + 1U])
                    << 8U));
        };
        observe_far_words({sequence, instruction_address,
            source_segment, source_offset,
            word_at(0), word_at(2)});
    } else if (word) {
        const auto value = static_cast<std::uint16_t>(exact_title_library[relative]
            | (static_cast<std::uint16_t>(exact_title_library[relative + 1U]) << 8U));
        observe_far_word({sequence, instruction_address,
            source_segment, source_offset, value});
    } else {
        try {
            observe_far_byte({sequence, instruction_address,
                source_segment, source_offset, exact_title_library[relative]});
        } catch (const std::exception& error) {
            throw std::runtime_error(std::string(error.what())
                +" (library-relative="+std::to_string(relative)
                +", byte="+std::to_string(exact_title_library[relative])+")");
        }
    }
    eon_owned_far_read_sequences_.push_back(sequence);
}

void MillenniumDosTitleInitializationSession::execute_eon_p00_payload_codec(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> exact_titles_executable,
    const std::span<const std::uint8_t> exact_title_library,
    const std::uint16_t owned_output_segment,
    const std::uint16_t owned_library_segment,
    NativeRuntimeMemory& runtime_memory) {
    constexpr std::string_view titles_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view library_sha =
        "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
    constexpr std::string_view decoder_sha =
        "a38148b66817871d8731829b2a0703e48b2e7fecb0fee51112be1e8e3b0332d0";
    constexpr std::string_view post_record_dispatch_sha =
        "7967c8650f118732cc5c884ea6d332a8dbe6dc060e5736088e7b5d0f1fb081ad";
    constexpr std::string_view pixels_sha =
        "85ec11c9f943672df2ba2a4e2837ce1f3158d61648ec07bcdc84b381bd24f4ee";
    constexpr std::size_t titles_load_bias = 0x100;
    constexpr std::size_t decoder_file_offset = 0x1406 - titles_load_bias;
    constexpr std::size_t decoder_size = 19;
    constexpr std::size_t p00_offset = 0x000006;
    constexpr std::size_t p00_size = 10555;
    constexpr std::uint32_t expected_pixel_count = 0xfa00;
    using State = MillenniumDosTitleInitializationState;
    if (eon_p00_payload_decoded_
        || state_ != State::graphics_record_payload_codec_boundary
        || (selected_mode_ != 1 && selected_mode_ != 4)
        || continuation_address_ != 0x1406 || sequence != last_sequence_ + 1U
        || owned_output_segment == 0 || owned_library_segment == 0
        || exact_titles_executable.size() != 7022
        || to_hex(sha256(exact_titles_executable)) != titles_sha
        || decoder_file_offset > exact_titles_executable.size()
        || decoder_size > exact_titles_executable.size() - decoder_file_offset
        || to_hex(sha256(exact_titles_executable.subspan(
            decoder_file_offset, decoder_size))) != decoder_sha
        || (0x1488U - titles_load_bias) > exact_titles_executable.size()
        || 23U > exact_titles_executable.size() - (0x1488U - titles_load_bias)
        || to_hex(sha256(exact_titles_executable.subspan(
            0x1488U - titles_load_bias, 23U))) != post_record_dispatch_sha
        || exact_title_library.size() != 18907
        || to_hex(sha256(exact_title_library)) != library_sha
        || p00_offset > exact_title_library.size()
        || p00_size > exact_title_library.size() - p00_offset) {
        throw std::runtime_error(
            "Eon P00 codec requires the exact English decoder, library and $1406 boundary");
    }

    const auto owned_word = [&](const std::uint16_t offset) {
        const auto low = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            child_code_segment_, offset});
        const auto high = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            child_code_segment_, static_cast<std::uint16_t>(offset + 1U)});
        if (!low || !high)
            throw std::runtime_error("Eon P00 codec requires initialized title memory at CS:"
                + std::to_string(offset));
        const auto value = static_cast<std::uint16_t>(*low
            | (static_cast<std::uint16_t>(*high) << 8U));
        const auto ledger = std::find_if(memory_effects_.rbegin(), memory_effects_.rend(),
            [offset](const auto& effect) {
                return !effect.explicit_segment && effect.segment == 0
                    && effect.offset == offset
                    && effect.width == MillenniumDosTitleInitializationEffectWidth::word;
            });
        if (ledger == memory_effects_.rend()) {
            if (offset == 0x0e48) {
                if (value != owned_library_segment)
                    throw std::runtime_error("Eon P00 library pointer differs from the owned DOS allocation"
                        + std::string(" (memory=") + std::to_string(value)
                        + ", allocation=" + std::to_string(owned_library_segment) + ")");
            } else if (offset < titles_load_bias
                || offset - titles_load_bias + 1U >= exact_titles_executable.size()
                || exact_titles_executable[offset - titles_load_bias] != *low
                || exact_titles_executable[offset - titles_load_bias + 1U] != *high)
                throw std::runtime_error("Eon P00 codec pointer lacks an exact initialized source at CS:"
                    + std::to_string(offset));
        } else if (ledger->value != value) {
            throw std::runtime_error("Eon P00 codec native memory differs from its write ledger at CS:"
                + std::to_string(offset) + " (memory=" + std::to_string(value)
                + ", ledger=" + std::to_string(ledger->value) + ")");
        }
        return value;
    };
    const auto selector = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        child_code_segment_, 0x1388});
    const auto selector_effect = std::find_if(memory_effects_.rbegin(), memory_effects_.rend(),
        [](const auto& effect) {
            return !effect.explicit_segment && effect.segment == 0 && effect.offset == 0x1388
                && effect.width == MillenniumDosTitleInitializationEffectWidth::byte;
        });
    if (!selector || selector_effect == memory_effects_.rend()
        || selector_effect->value != *selector || *selector != 2)
        throw std::runtime_error("Eon P00 codec selector is not the exact initialized codec-2 value");

    const auto output_offset = owned_word(0x010c);
    const auto output_segment = owned_word(0x010e);
    const auto library_segment = owned_word(0x0e48);
    const auto source_offset = owned_word(0x138c);
    const auto source_segment = owned_word(0x138e);
    const auto runtime_pixel_count = owned_word(0x138a);
    if (output_segment != owned_output_segment || output_offset != 0
        || runtime_pixel_count != expected_pixel_count
        || static_cast<std::uint32_t>(output_offset) + expected_pixel_count > 0x10000U
        || output_segment == child_code_segment_ || output_segment == library_segment) {
        throw std::runtime_error(
            "Eon P00 codec destination is not the owned 64 KiB first title buffer");
    }

    const auto segment_delta = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(exact_title_library[4]) << 8U);
    const auto source_base = static_cast<std::uint32_t>(library_segment) + segment_delta;
    if (library_segment == 0 || source_base > 0xffffU || source_segment < source_base)
        throw std::runtime_error("Eon P00 source pointer precedes the loaded TITLE.LIB mapping");
    const auto source_relative = static_cast<std::uint32_t>(source_segment - source_base) * 16U
        + source_offset;
    if (source_relative != p00_offset
        || p00_size > exact_title_library.size() - source_relative)
        throw std::runtime_error("Eon P00 source pointer does not resolve to TITLE.LIB+$000006");
    for (std::size_t index = 0; index < p00_size; ++index) {
        const auto actual = runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            library_segment, source_relative + index});
        if (!actual || *actual != exact_title_library[source_relative + index])
            throw std::runtime_error("Eon P00 source memory differs from the exact loaded TITLE.LIB");
    }

    const auto record = exact_title_library.subspan(p00_offset, p00_size);
    const auto bitmap = decode_millennium_dos_bitmap(record);
    if (bitmap.flags != 0x07 || bitmap.codec != 2 || bitmap.max_palette_index != 35
        || bitmap.width != 320 || bitmap.height != 200
        || bitmap.encoded_span != 0x25d7 || bitmap.pixels.size() != expected_pixel_count
        || to_hex(sha256(bitmap.pixels)) != pixels_sha)
        throw std::runtime_error("Eon P00 decoded pixels do not match the admitted title record");

    auto next = *this;
    auto next_memory = runtime_memory;
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-p00-codec-eon-"
            + std::to_string(sequence), true, {}};
    batch.effects.reserve(bitmap.pixels.size());
    for (std::size_t index = 0; index < bitmap.pixels.size(); ++index) {
        batch.effects.push_back({index + 1,
            {NativeRuntimeAddressSpace::dos_segmented, output_segment,
                static_cast<std::uint64_t>(output_offset) + index},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            bitmap.pixels[index]});
    }
    const auto applied = next_memory.apply(batch);
    if (!applied.accepted)
        throw std::runtime_error("Eon P00 codec output transaction failed: " + applied.error);
    std::vector<std::uint8_t> written_pixels;
    written_pixels.reserve(bitmap.pixels.size());
    for (std::size_t index = 0; index < bitmap.pixels.size(); ++index) {
        const auto value = next_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            output_segment, static_cast<std::uint64_t>(output_offset) + index});
        if (!value) throw std::runtime_error("Eon P00 output is missing from owned runtime memory");
        written_pixels.push_back(*value);
    }
    if (to_hex(sha256(written_pixels)) != pixels_sha)
        throw std::runtime_error("Eon P00 output memory hash differs from decoded pixel hash");

    next.effects_.insert(next.effects_.end(), {{0x1407,"ES",output_segment},
        {0x1407,"DI",output_offset}, {0x140c,"AH",0},
        {0x140e,"SI",static_cast<std::uint16_t>(source_offset + 0x001cU)},
        {0x140e,"DS",source_segment}, {0x1417,"CL",0},
        {0x1419,"AL",bitmap.pixels.front()},
        {0x141a,"DI",static_cast<std::uint16_t>(output_offset + 1U)},
        {0x141d,"DX",static_cast<std::uint16_t>(expected_pixel_count - 1U)},
        {0x1488,"IP",0x1488}});
    next.eon_p00_payload_decoded_ = true;
    next.eon_p00_output_segment_ = output_segment;
    next.eon_p00_output_offset_ = output_offset;
    next.eon_p00_pixel_count_ = expected_pixel_count;
    next.eon_p00_pixels_sha256_ = std::string(pixels_sha);
    next.last_sequence_ = sequence;
    next.continuation_address_ = 0x1488;
    next.state_ = State::post_descriptor_first_loop_encoded_record_complete;
    // The codec above is Eon-owned. Continue only the separately hash-bound
    // local mode dispatch, which selects the next typed library-header read.
    // This does not claim the original decoder returned or that a frame was
    // displayed.
    next.advance_encoded_record_complete();

    *this = std::move(next);
    runtime_memory = std::move(next_memory);
}

MillenniumDosTitleModeTwoDriveResult
MillenniumDosTitleInitializationSession::drive_descriptor_loop_from_title_library(
    NativeRuntimeMemory& runtime_memory,const std::span<const std::uint8_t> library,
    const MillenniumDosTitleModeTwoDriveRequest request){
    MillenniumDosTitleModeTwoDriveResult result;
    if(!descriptor_loop_can_drive()||title_library_segment_==0
        ||library.size()!=18907||to_hex(sha256(library))
            !="6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678"
        ||last_sequence_==std::numeric_limits<std::uint64_t>::max()
        ||request.first_sequence!=last_sequence_+1||request.maximum_observations==0
        ||request.maximum_observations>256
        ||request.first_sequence>std::numeric_limits<std::uint64_t>::max()-request.maximum_observations){
        result.error="Descriptor loop requires owned state, exact library, next sequence and finite budget";
        return result;
    }
    auto next=*this;
    auto memory=runtime_memory;
    next.descriptor_loop_owned_=true;
    next.descriptor_loop_driving_=true;
    next.descriptor_loop_local_cache_enabled_=true;
    next.descriptor_loop_local_words_.fill(std::nullopt);
    next.descriptor_loop_local_effects_.fill(std::nullopt);
    next.descriptor_loop_local_zero_segment_effects_.fill(std::nullopt);
    for (const auto& effect : next.memory_effects_) {
        if (effect.explicit_segment) continue;
        for (std::size_t index = 0; index < descriptor_cached_local_addresses.size(); ++index) {
            if (effect.offset != descriptor_cached_local_addresses[index]) continue;
            next.descriptor_loop_local_effects_[index] = effect.value;
            if (effect.segment == 0) {
                next.descriptor_loop_local_zero_segment_effects_[index] = effect.value;
                if (effect.width == MillenniumDosTitleInitializationEffectWidth::word) {
                    next.descriptor_loop_local_words_[index] = effect.value;
                }
            }
        }
    }
    const auto word=[&](const std::size_t offset){
        if(offset+1>=library.size()||offset+1>=title_library_first_read_count_)
            throw std::runtime_error("Descriptor library word outside loaded prefix");
        return static_cast<std::uint16_t>(library[offset]|static_cast<std::uint16_t>(library[offset+1])<<8U);
    };
    try{
        for(std::size_t count=0;count<request.maximum_observations;++count){
            const auto prior=next.memory_effects_.size();
            const auto directory=0x4813U+12U*next.descriptor_loop_iteration_;
            const auto first=word(directory),second=word(directory+2);
            const auto base=next.descriptor_cached_local_word(0x0e48);
            if(!base||*base!=title_library_segment_||second!=0
                ||static_cast<unsigned>(*base)+(first>>4U)>0xffffU)
                throw std::runtime_error("Unproven descriptor library base or directory segment");
            const auto segment=static_cast<std::uint16_t>(*base+(first>>4U));
            const auto offset=static_cast<std::uint16_t>(first&15U);
            const auto record=static_cast<std::size_t>(first);
            if(record+28>library.size()||record+28>title_library_first_read_count_)
                throw std::runtime_error("Descriptor header exceeds loaded prefix");
            const auto sequence=request.first_sequence+count;
            bool mode_four_body_applied=false;
            using S=MillenniumDosTitleInitializationState;
            if(next.state_==S::post_descriptor_first_loop_far_read_boundary
                ||next.state_==S::post_descriptor_next_loop_far_read_boundary){
                const auto& boundary=next.far_read_boundary_;
                if(next.continuation_address_!=0x13aa||boundary.instruction_address!=0x13aa
                    ||static_cast<unsigned>(*base)+0x481U>0xffffU
                    ||boundary.source_segment!=static_cast<std::uint16_t>(*base+0x481U)
                    ||boundary.source_offset!=3U+12U*next.descriptor_loop_iteration_)
                    throw std::runtime_error("Detached descriptor directory read");
                next.admitted_loop_pair_={{first,second}};
                next.observe_far_words({sequence,0x13aa,boundary.source_segment,boundary.source_offset,first,second});
                next.admitted_loop_pair_.reset();
            }else if(next.state_==S::post_descriptor_first_loop_mode_one_header_byte_boundary){
                const auto output=next.descriptor_cached_local_word(0x010c);
                const auto output_segment=next.descriptor_cached_local_word(0x010e);
                const auto length=next.descriptor_cached_local_word(0x133b);
                const auto table=record+word(record+26)+28U+((library[record]&1U)?0x300U:0U);
                if(next.selected_mode_!=1||next.continuation_address_!=0x14a9
                    ||next.far_byte_boundary_.source_segment!=segment
                    ||next.far_byte_boundary_.source_offset!=offset
                    ||!output||!output_segment||!length||(*length!=368 && *length!=64000)
                    ||static_cast<unsigned>(*output)+*length>0x10000U
                    ||table+256U>library.size()||table+256U>next.title_library_first_read_count_)
                    throw std::runtime_error("Mode-one translation requires owned record and bounded table: record="
                        +std::to_string(record)+" length="+std::to_string(length.value_or(0))
                        +" output="+std::to_string(output.value_or(0))+" segment="+std::to_string(output_segment.value_or(0))
                        +" table="+std::to_string(table)+" source="+std::to_string(segment)
                        +":"+std::to_string(offset)+" boundary="+std::to_string(next.far_byte_boundary_.source_segment)
                        +":"+std::to_string(next.far_byte_boundary_.source_offset));
                next.mode_one_table_file_offset_=table;
                next.mode_one_translation_offset_=*output;
                next.mode_one_translation_remaining_=*length;
                next.effects_.insert(next.effects_.end(),{
                    {0x14a9,"CL",library[record]}});
                if(library[record]&1U)next.effects_.push_back({0x14b0,"DX",0x0300});
                next.effects_.insert(next.effects_.end(),{
                    {0x14b5,"CL",library[record+1]},
                    {0x14b8,"CX",static_cast<std::uint16_t>(library[record+1]+1U)},
                    {0x14b9,"AX",word(record+26)},
                    {0x14bc,"SI",static_cast<std::uint16_t>(offset+word(record+26))},
                    {0x14bf,"SI",static_cast<std::uint16_t>(offset+word(record+26)+28U)},
                    {0x14c2,"SI",static_cast<std::uint16_t>(offset+table-record)},
                    {0x14c4,"ES",*output_segment},{0x14c4,"DI",*output},
                    {0x14c9,"BX",static_cast<std::uint16_t>(offset+table-record)},
                    {0x14cb,"CX",*length}});
                next.last_sequence_=sequence;
                next.continuation_address_=0x14d0;
                next.state_=S::descriptor_mode_one_translation_boundary;
            }else if(next.state_==S::descriptor_mode_one_translation_boundary){
                const auto output_segment=next.descriptor_cached_local_word(0x010e);
                if(next.selected_mode_!=1||!output_segment||next.mode_one_translation_remaining_==0)
                    throw std::runtime_error("Missing mode-one translation context");
                // XLAT reads a fixed table and STOSB advances through the
                // owned output. Translate the bounded run in one transaction.
                const auto count=next.mode_one_translation_remaining_;
                for(unsigned i=0;i<count;++i){
                    const auto value=memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                        *output_segment,next.mode_one_translation_offset_});
                    if(!value)throw std::runtime_error("Mode-one translation source is not initialized");
                    const auto translated=library[next.mode_one_table_file_offset_+*value];
                    next.memory_effects_.push_back({0x14d5,next.mode_one_translation_offset_,
                        MillenniumDosTitleInitializationEffectWidth::byte,translated,*output_segment,true});
                    ++next.mode_one_translation_offset_;
                }
                next.mode_one_translation_remaining_=0;
                next.effects_.insert(next.effects_.end(),{{0x14d5,"DI",next.mode_one_translation_offset_},
                    {0x14d6,"CX",next.mode_one_translation_remaining_}});
                next.last_sequence_=sequence;
                if(next.mode_one_translation_remaining_==0){
                    next.effects_.insert(next.effects_.end(),{{0x14d9,"DS",next.child_code_segment_},
                        {0x14db,"ES",next.child_code_segment_}});
                    next.state_=S::descriptor_mode_one_return_boundary;
                    next.continuation_address_=0x14dc;
                    next.advance_descriptor_mode_two_return();
                }
            }else if(next.state_==S::post_descriptor_first_loop_mode_four_body_boundary){
                const auto source_offset=next.descriptor_cached_local_word(0x010c);
                const auto source_segment=next.descriptor_cached_local_word(0x010e);
                const auto destination_offset=next.descriptor_cached_local_word(0x0110);
                const auto destination_segment=next.descriptor_cached_local_word(0x0112);
                const auto width=next.descriptor_cached_local_word(0x1357);
                const auto height=next.descriptor_cached_local_word(0x1359);
                const auto table_offset=next.descriptor_cached_local_word(0x14df);
                const auto table_segment=next.descriptor_cached_local_word(0x14e1);
                const auto register_value=[&](const std::string_view name){
                    const auto value=latest_register_value(next.effects_,name);
                    if(!value)throw std::runtime_error("Missing mode-four planar register context");
                    return *value;
                };
                if(next.selected_mode_!=4||next.continuation_address_!=0x15c5
                    ||!source_offset||!source_segment||!destination_offset||!destination_segment
                    ||!width||!height||!table_offset||!table_segment
                    ||*width==0||*height==0||static_cast<std::uint32_t>(*width)* *height>0xffffU
                    ||register_value("SI")!=*source_offset||register_value("DS")!=*source_segment
                    ||register_value("DI")!=*destination_offset||register_value("ES")!=*destination_segment
                    ||register_value("BX")!=*width||register_value("DX")!=*height)
                    throw std::runtime_error("Mode-four planar loop lacks its exact owned descriptor context");
                const auto source_size=static_cast<std::uint32_t>(*width)* *height;
                if(*height>0xfffcU)
                    throw std::runtime_error("Mode-four planar row-count adjustment overflows its 16-bit operand");
                const auto adjusted_height=static_cast<std::uint16_t>(*height+3U);
                const auto stride=static_cast<std::uint32_t>(*width)*(adjusted_height>>2U);
                const auto clear_bytes=4U*stride;
                const auto source_linear=static_cast<std::uint64_t>(*source_segment)*16U+*source_offset;
                const auto destination_linear=static_cast<std::uint64_t>(*destination_segment)*16U+*destination_offset;
                const auto local_stride_linear=static_cast<std::uint64_t>(next.child_code_segment_)*16U+0x14ddU;
                if(stride==0||stride>0xffffU||clear_bytes==0||clear_bytes>0x10000U
                    ||static_cast<std::uint32_t>(*source_offset)+source_size>0x10000U
                    ||static_cast<std::uint32_t>(*destination_offset)+clear_bytes>0x10000U
                    ||source_linear+source_size>0x10fff0U
                    ||destination_linear+clear_bytes>0x10fff0U
                    ||(source_linear<destination_linear+clear_bytes
                        &&destination_linear<source_linear+source_size)
                    ||(local_stride_linear<source_linear+source_size&&source_linear<local_stride_linear+2U)
                    ||(local_stride_linear<destination_linear+clear_bytes
                        &&destination_linear<local_stride_linear+2U))
                    throw std::runtime_error("Mode-four planar buffers wrap a bounded DOS segment");
                const auto table_file_offset=static_cast<std::size_t>(
                    static_cast<std::uint64_t>(*table_segment)*16U+*table_offset
                    -static_cast<std::uint64_t>(title_library_segment_)*16U);
                const auto computed_table=record+word(record+26)+28U
                    +((library[record]&1U)?0x300U:0U)
                    +static_cast<std::size_t>(library[record+1])+1U;
                if(table_file_offset!=computed_table||computed_table+256U>library.size()
                    ||computed_table+256U>next.title_library_first_read_count_)
                    throw std::runtime_error("Mode-four planar lookup pointer mismatch: actual="
                        +std::to_string(table_file_offset)+", expected="
                        +std::to_string(computed_table)+", record="
                        +std::to_string(record)+", source="
                        +std::to_string(*source_segment)+":"
                        +std::to_string(*source_offset)+", table="
                        +std::to_string(*table_segment)+":"
                        +std::to_string(*table_offset)+", header_word="
                        +std::to_string(word(record+26U))+", flag="
                        +std::to_string(library[record])+", count="
                        +std::to_string(library[record+1U]));

                std::vector<std::uint8_t> source_bytes;
                source_bytes.reserve(source_size);
                for(std::uint32_t index=0;index<source_size;++index){
                    const auto value=memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                        *source_segment,static_cast<std::uint64_t>(*source_offset)+index});
                    if(!value)throw std::runtime_error("Mode-four planar source byte is not initialized");
                    source_bytes.push_back(*value);
                }

                const auto clear_words=2U*stride;
                NativeRuntimeEffectBatch clear_batch{
                    "millennium-dos-owned-loop-"+std::to_string(sequence)+"-mode-four-clear",true,{}};
                const auto add_clear_effect=[&](const std::uint16_t segment_value,
                    const std::uint16_t offset_value,const MemoryTransferElementWidth element_width,
                    const std::uint32_t value){
                    clear_batch.effects.push_back({clear_batch.effects.size()+1,
                        {NativeRuntimeAddressSpace::dos_segmented,segment_value,offset_value},
                        element_width,NativeRuntimeByteOrder::little_endian,value});
                };
                next.memory_effects_.push_back({0x15d7,0x14dd,
                    MillenniumDosTitleInitializationEffectWidth::word,static_cast<std::uint16_t>(stride)});
                add_clear_effect(next.child_code_segment_,0x14dd,MemoryTransferElementWidth::word,stride);
                const auto add_register_effect=[&](const std::uint16_t instruction,
                    const std::string_view name,const std::uint16_t value){
                    next.effects_.push_back({instruction,name,value});
                };
                add_register_effect(0x15c5,"CX",*width);
                add_register_effect(0x15c7,"AX",*height);
                add_register_effect(0x15c9,"AX",adjusted_height);
                add_register_effect(0x15cc,"AX",static_cast<std::uint16_t>(adjusted_height>>1U));
                add_register_effect(0x15ce,"AX",static_cast<std::uint16_t>(adjusted_height>>2U));
                add_register_effect(0x15d0,"AX",static_cast<std::uint16_t>(stride));
                add_register_effect(0x15d2,"DX",*height);
                add_register_effect(0x15db,"CX",static_cast<std::uint16_t>(stride));
                add_register_effect(0x15dd,"AX",0);
                add_register_effect(0x15df,"CX",static_cast<std::uint16_t>(clear_words));
                for(std::uint32_t index=0;index<clear_words;++index){
                    const auto offset=static_cast<std::uint16_t>(*destination_offset+2U*index);
                    next.memory_effects_.push_back({0x15e3,offset,
                        MillenniumDosTitleInitializationEffectWidth::word,0,*destination_segment,true});
                    add_clear_effect(*destination_segment,offset,MemoryTransferElementWidth::word,0);
                }
                add_register_effect(0x15e3,"DI",static_cast<std::uint16_t>(*destination_offset+clear_bytes));
                add_register_effect(0x15e3,"CX",0);
                add_register_effect(0x15e5,"DI",*destination_offset);
                add_register_effect(0x15e6,"ES",*destination_segment);
                add_register_effect(0x15e7,"CL",0);
                const auto clear_applied=memory.apply(clear_batch);
                if(!clear_applied.accepted)throw std::runtime_error(clear_applied.error);

                std::vector<std::uint8_t> planar(clear_bytes,0);
                NativeRuntimeEffectBatch pixel_batch{
                    "millennium-dos-owned-loop-"+std::to_string(sequence)+"-mode-four-planar",true,{}};
                std::uint16_t di=*destination_offset;
                std::uint8_t cl=0,ah=0x80;
                std::size_t source_index=0;
                for(std::uint32_t column=0;column<*width;++column){
                    ah=0x80;
                    add_register_effect(0x15e9,"AH",ah);
                    for(std::uint32_t row=0;row<*height;++row){
                        const auto original_source=source_bytes[source_index++];
                        const auto lookup=library[computed_table+original_source];
                        const auto rotate=static_cast<unsigned>(cl&7U);
                        std::uint8_t al=rotate==0?lookup:static_cast<std::uint8_t>(
                            (lookup>>rotate)|(lookup<<(8U-rotate)));
                        add_register_effect(0x15ed,"AL",original_source);
                        add_register_effect(0x15ed,"SI",static_cast<std::uint16_t>(*source_offset+source_index));
                        add_register_effect(0x15ef,"DS",*table_segment);
                        add_register_effect(0x15ef,"BX",*table_offset);
                        add_register_effect(0x15f4,"AL",lookup);
                        add_register_effect(0x15f6,"DS",*source_segment);
                        add_register_effect(0x15f7,"AL",al);
                        const auto sample_base=di;
                        std::uint8_t ch=0x88;
                        add_register_effect(0x15f9,"DI",di);
                        add_register_effect(0x15fa,"CH",ch);
                        for(std::uint32_t bit=0;bit<8;++bit){
                            const bool sample_carry=(al&1U)!=0;
                            al=static_cast<std::uint8_t>(al>>1U);
                            add_register_effect(0x15fc,"AL",al);
                            add_register_effect(0x15fc,"FLAGS.CF",sample_carry?1:0);
                            if(sample_carry){
                                if(di<*destination_offset||static_cast<std::uint32_t>(di-*destination_offset)>=clear_bytes)
                                    throw std::runtime_error("Mode-four planar write escaped the cleared destination");
                                const auto index=static_cast<std::size_t>(di-*destination_offset);
                                planar[index]=static_cast<std::uint8_t>(planar[index]|ah);
                                next.memory_effects_.push_back({0x1600,di,
                                    MillenniumDosTitleInitializationEffectWidth::byte,planar[index],*destination_segment,true});
                            }
                            if(al==0){
                                di=sample_base;
                                if((ah&0xaaU)!=0)ah=static_cast<std::uint8_t>(ah>>1U);
                                add_register_effect(0x1618,"DI",di);
                                add_register_effect(0x161e,"AH",ah);
                                break;
                            }
                            di=static_cast<std::uint16_t>(di+stride);
                            const bool plane_carry=(ch&1U)!=0;
                            ch=static_cast<std::uint8_t>(ch>>1U);
                            add_register_effect(0x1607,"DI",di);
                            add_register_effect(0x160c,"CH",ch);
                            add_register_effect(0x160c,"FLAGS.CF",plane_carry?1:0);
                            if(plane_carry){
                                di=sample_base;
                                add_register_effect(0x1610,"DI",di);
                                if(ch==0)break;
                                ah=static_cast<std::uint8_t>(ah>>1U);
                                add_register_effect(0x1614,"AH",ah);
                            }
                        }
                        const bool rotate_carry=(ah&1U)!=0;
                        ah=static_cast<std::uint8_t>((ah>>1U)|(rotate_carry?0x80U:0U));
                        if(rotate_carry)di=static_cast<std::uint16_t>(di+1U);
                        add_register_effect(0x1620,"AH",ah);
                        add_register_effect(0x1622,"DI",di);
                        const auto remaining=static_cast<std::uint16_t>(*height-row-1U);
                        add_register_effect(0x1625,"DX",remaining);
                    }
                    const bool rotate_carry=(ah&0x80U)!=0;
                    ah=static_cast<std::uint8_t>((static_cast<unsigned>(ah)<<1U)|(rotate_carry?1U:0U));
                    const bool carry=!rotate_carry;
                    if(carry)di=static_cast<std::uint16_t>(di+1U);
                    add_register_effect(0x1628,"AH",ah);
                    add_register_effect(0x162a,"FLAGS.CF",carry?1:0);
                    add_register_effect(0x162b,"DI",di);
                    cl=static_cast<std::uint8_t>(cl^4U);
                    add_register_effect(0x162d,"DX",static_cast<std::uint16_t>(*height));
                    add_register_effect(0x162e,"CL",cl);
                    add_register_effect(0x1631,"BX",static_cast<std::uint16_t>(*width-column-1U));
                }
                if(source_index!=source_size)
                    throw std::runtime_error("Mode-four planar source traversal did not consume its complete descriptor");
                // The effect log preserves every instruction-level OR result,
                // including repeated writes to one byte. NativeRuntimeMemory
                // rejects duplicate destinations in a batch, so commit the
                // equivalent final byte image once per nonzero destination.
                for(std::uint32_t index=0;index<clear_bytes;++index){
                    if(planar[index]==0)continue;
                    const auto offset=static_cast<std::uint16_t>(*destination_offset+index);
                    pixel_batch.effects.push_back({pixel_batch.effects.size()+1,
                        {NativeRuntimeAddressSpace::dos_segmented,*destination_segment,offset},
                        MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,planar[index]});
                }
                if(!pixel_batch.effects.empty()){
                    const auto pixel_applied=memory.apply(pixel_batch);
                    if(!pixel_applied.accepted)throw std::runtime_error(pixel_applied.error);
                }
                next.eon_planar_output_present_=true;
                next.eon_planar_output_segment_=*destination_segment;
                next.eon_planar_output_offset_=*destination_offset;
                next.eon_planar_transform_width_=*width;
                next.eon_planar_transform_height_=*height;
                next.eon_planar_plane_stride_=static_cast<std::uint16_t>(stride);
                next.eon_planar_output_byte_count_=clear_bytes;
                next.eon_planar_descriptor_iteration_=next.descriptor_loop_iteration_;
                next.eon_planar_lookup_file_offset_=static_cast<std::uint32_t>(computed_table);
                next.eon_planar_output_sha256_=to_hex(sha256(planar));
                const MillenniumDosTitleInitializationCheckpoint::EgaPlanarOutput output{
                    *destination_segment, *destination_offset,
                    *width, *height, static_cast<std::uint16_t>(stride), clear_bytes,
                    next.descriptor_loop_iteration_, static_cast<std::uint32_t>(computed_table),
                    next.eon_planar_output_sha256_};
                const auto duplicate = std::find_if(next.eon_planar_outputs_.begin(),
                    next.eon_planar_outputs_.end(), [&](const auto& previous) {
                        return previous.descriptor_iteration == output.descriptor_iteration
                            && previous.segment == output.segment
                            && previous.offset == output.offset
                            && previous.bytes_sha256 == output.bytes_sha256;
                    });
                if (duplicate == next.eon_planar_outputs_.end())
                    next.eon_planar_outputs_.push_back(output);
                add_register_effect(0x1632,"BX",0);
                add_register_effect(0x1637,"DS",next.child_code_segment_);
                add_register_effect(0x1639,"ES",next.child_code_segment_);
                next.last_sequence_=sequence;
                next.continuation_address_=0x163a;
                next.state_=S::post_descriptor_first_loop_mode_four_returned;
                next.advance_descriptor_mode_two_return();
                mode_four_body_applied=true;
            }else if(next.state_==S::post_descriptor_first_loop_mode_four_header_byte_boundary
                ||next.state_==S::post_descriptor_first_loop_mode_four_header_second_byte_boundary
                ||next.state_==S::post_descriptor_first_loop_mode_four_header_word_boundary){
                const bool byte=next.state_!=S::post_descriptor_first_loop_mode_four_header_word_boundary;
                const auto source_segment=byte?next.far_byte_boundary_.source_segment
                    :next.far_read_boundary_.source_segment;
                const auto source_offset=byte?next.far_byte_boundary_.source_offset
                    :next.far_read_boundary_.source_offset;
                if(source_segment!=segment||source_offset<offset)
                    throw std::runtime_error("Mode-four header lost exact normalized provenance");
                const auto file_offset=record+source_offset-offset;
                if(file_offset>=library.size()||(!byte&&file_offset+1>=library.size())
                    ||file_offset>=next.title_library_first_read_count_
                    ||(!byte&&file_offset+1>=next.title_library_first_read_count_))
                    throw std::runtime_error("Mode-four header exceeds loaded TITLE.LIB prefix");
                if(byte)next.observe_far_byte({sequence,next.far_byte_boundary_.instruction_address,
                    source_segment,source_offset,library[file_offset]});
                else next.observe_far_word({sequence,next.far_read_boundary_.instruction_address,
                    source_segment,source_offset,word(file_offset)});
            }else{
                const bool source=next.state_==S::post_descriptor_first_loop_mode_two_source_byte_boundary
                    ||next.state_==S::post_descriptor_first_loop_mode_two_second_source_byte_boundary;
                const bool lookup=next.state_==S::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary
                    ||next.state_==S::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary;
                const bool byte=next.continuation_address_==next.far_byte_boundary_.instruction_address;
                if(source){
                    const auto boundary=next.far_byte_boundary_;
                    const auto expected_segment=next.descriptor_cached_local_word(0x010e);
                    const auto expected_offset=next.descriptor_cached_local_word(0x010c);
                    if(!expected_segment||!expected_offset||boundary.source_segment!=*expected_segment
                        ||boundary.source_offset<*expected_offset
                        ||static_cast<unsigned>(boundary.source_offset-*expected_offset)>=368U)
                        throw std::runtime_error("Mode-two source outside owned descriptor output");
                    const auto value=memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                        boundary.source_segment,boundary.source_offset});
                    if(!value)throw std::runtime_error("Mode-two source is not initialized");
                    next.observe_far_byte({sequence,boundary.instruction_address,boundary.source_segment,boundary.source_offset,*value});
                }else{
                    const auto read_segment=byte?next.far_byte_boundary_.source_segment:next.far_read_boundary_.source_segment;
                    const auto read_offset=byte?next.far_byte_boundary_.source_offset:next.far_read_boundary_.source_offset;
                    if(read_segment!=segment||read_offset<offset)
                        throw std::runtime_error("Descriptor read lost exact normalized provenance");
                    const auto file_offset=record+read_offset-offset;
                    if(file_offset>=library.size()||(!byte&&file_offset+1>=library.size())
                        ||file_offset>=title_library_first_read_count_
                        ||(!byte&&file_offset+1>=title_library_first_read_count_))
                        throw std::runtime_error("Descriptor operand exceeds library");
                    if(lookup){
                        const auto table=record+word(record+26)+28U
                            +((library[record]&1U)?0x300U:0U)+library[record+1]+1U;
                        if(file_offset<table||file_offset>=table+256U||table+256U>library.size()
                            ||table+256U>title_library_first_read_count_)
                            throw std::runtime_error("Descriptor lookup exceeds verified table");
                    }
                    if(byte)next.observe_far_byte({sequence,next.far_byte_boundary_.instruction_address,
                        read_segment,read_offset,library[file_offset]});
                    else next.observe_far_word({sequence,next.far_read_boundary_.instruction_address,
                        read_segment,read_offset,word(file_offset)});
                }
            }
            if(!mode_four_body_applied){
                NativeRuntimeEffectBatch batch{"millennium-dos-owned-loop-"+std::to_string(sequence),true,{}};
                for(std::size_t i=prior;i<next.memory_effects_.size();++i){
                    const auto& effect=next.memory_effects_[i];
                    batch.effects.push_back({batch.effects.size()+1,
                        {NativeRuntimeAddressSpace::dos_segmented,effect.explicit_segment?effect.segment:next.child_code_segment_,effect.offset},
                        effect.width==MillenniumDosTitleInitializationEffectWidth::word?MemoryTransferElementWidth::word:MemoryTransferElementWidth::byte,
                        NativeRuntimeByteOrder::little_endian,effect.value});
                }
                if(!batch.effects.empty()){
                    const auto applied=memory.apply(batch);
                    if(!applied.accepted)throw std::runtime_error(applied.error);
                }
            }
            for (std::size_t index = prior; index < next.memory_effects_.size(); ++index) {
                const auto& effect = next.memory_effects_[index];
                if (effect.explicit_segment) continue;
                for (std::size_t cache_index = 0;
                     cache_index < descriptor_cached_local_addresses.size(); ++cache_index) {
                    if (effect.offset != descriptor_cached_local_addresses[cache_index]) continue;
                    next.descriptor_loop_local_effects_[cache_index] = effect.value;
                    if (effect.segment == 0) {
                        next.descriptor_loop_local_zero_segment_effects_[cache_index] = effect.value;
                        if (effect.width == MillenniumDosTitleInitializationEffectWidth::word) {
                            next.descriptor_loop_local_words_[cache_index] = effect.value;
                        }
                    }
                }
            }
            result.observation_count=count+1;
            if(next.state_==S::descriptor_loop_complete_boundary){result.returned=true;break;}
            if(!next.descriptor_loop_can_drive())throw std::runtime_error("Descriptor loop reached unadmitted operation state="
                +std::to_string(static_cast<int>(next.state_))+" iteration="+std::to_string(next.descriptor_loop_iteration_));
        }
    }catch(const std::exception& error){result.error=error.what();result.observation_count=0;return result;}
    result.accepted=true;
    next.descriptor_loop_driving_=false;
    next.descriptor_loop_local_cache_enabled_=false;
    *this=std::move(next);runtime_memory=std::move(memory);
    return result;
}

MillenniumDosTitleModeTwoDriveResult
MillenniumDosTitleInitializationSession::drive_mode_two_from_owned_memory(
    NativeRuntimeMemory& runtime_memory,
    const MillenniumDosTitleModeTwoDriveRequest request) {
    MillenniumDosTitleModeTwoDriveResult result;
    // This is deliberately resumable at each one-byte ownership boundary.
    // A frame-budgeted caller must not need to either fabricate the next byte
    // or discard an already verified observation just because its cap falls
    // between the source and lookup halves of the mode-two pair.
    const auto resumable_boundary =
        (state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary
            && continuation_address_ == 0x16b3)
        || (state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary
            && continuation_address_ == 0x16bb)
        || (state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_source_byte_boundary
            && continuation_address_ == 0x16c8)
        || (state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary
            && continuation_address_ == 0x16d0);
    if (!resumable_boundary || last_sequence_ == std::numeric_limits<std::uint64_t>::max()
        || request.first_sequence != last_sequence_ + 1
        || request.maximum_observations == 0 || request.maximum_observations > 262144
        || request.first_sequence > std::numeric_limits<std::uint64_t>::max()
            - request.maximum_observations) {
        result.error = "Mode-two owned-memory drive requires an exact resumable boundary, next sequence, and finite observation cap";
        return result;
    }

    auto next = *this;
    auto memory = runtime_memory;
    for (std::size_t count = 0; count < request.maximum_observations; ++count) {
        if (next.state_ == MillenniumDosTitleInitializationState::post_descriptor_next_loop_far_read_boundary
            || next.state_ == MillenniumDosTitleInitializationState::post_descriptor_loop_return_boundary) {
            result.accepted = true;
            result.returned = true;
            result.observation_count = count;
            *this = std::move(next);
            runtime_memory = std::move(memory);
            return result;
        }
        const auto mode_two_boundary =
            next.state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary
            || next.state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary
            || next.state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_source_byte_boundary
            || next.state_ == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary;
        if (!mode_two_boundary) {
            result.error = "Mode-two owned-memory drive reached an unadmitted boundary";
            return result;
        }
        const auto boundary = next.far_byte_boundary_;
        const auto value=memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            boundary.source_segment,boundary.source_offset});
        if (!value) {
            result.error = "Mode-two owned-memory drive requires initialized source byte at segment "
                + std::to_string(boundary.source_segment) + " offset "
                + std::to_string(boundary.source_offset);
            return result;
        }
        const auto prior_effect_count = next.memory_effects_.size();
        try {
            next.observe_far_byte({request.first_sequence + count,boundary.instruction_address,
                boundary.source_segment,boundary.source_offset,*value});
        } catch (const std::exception& error) {
            result.error = error.what();
            return result;
        }
        if (next.memory_effects_.size() > prior_effect_count) {
            NativeRuntimeEffectBatch batch{"millennium-dos-title-mode-two-owned-"
                + std::to_string(request.first_sequence + count),true,{}};
            for (std::size_t index=prior_effect_count;index<next.memory_effects_.size();++index) {
                const auto& effect=next.memory_effects_[index];
                batch.effects.push_back({batch.effects.size()+1,
                    {NativeRuntimeAddressSpace::dos_segmented,
                        effect.explicit_segment?effect.segment:next.child_code_segment_,effect.offset},
                    effect.width==MillenniumDosTitleInitializationEffectWidth::byte
                        ?MemoryTransferElementWidth::byte:MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian,effect.value});
            }
            const auto applied=memory.apply(batch);
            if(!applied.accepted){result.error=applied.error;return result;}
        }
        if (next.state_ == MillenniumDosTitleInitializationState::post_descriptor_next_loop_far_read_boundary
            || next.state_ == MillenniumDosTitleInitializationState::post_descriptor_loop_return_boundary) {
            result.accepted = true;
            result.returned = true;
            result.observation_count = count + 1;
            *this = std::move(next);
            runtime_memory = std::move(memory);
            return result;
        }
    }
    // Like the TITLE.LIB stream driver, successful bounded progress is a
    // native result in its own right.  `returned` distinguishes a completed
    // caller invocation from a checkpoint that needs another explicit frame
    // drive.  Both session and owned memory commit atomically only after all
    // observations below were admitted.
    result.accepted = true;
    result.observation_count = request.maximum_observations;
    *this = std::move(next);
    runtime_memory = std::move(memory);
    return result;
}

MillenniumDosTitleDescriptorStreamDriveResult
MillenniumDosTitleInitializationSession::drive_next_descriptor_stream_from_title_library(
    const std::span<const std::uint8_t> title_library,
    const MillenniumDosTitleDescriptorStreamDriveRequest request) {
    MillenniumDosTitleDescriptorStreamDriveResult result;
    constexpr std::string_view expected_title_library_sha =
        "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
    constexpr std::uint16_t relocated_stream_segment = 0x32a1;
    constexpr std::uint16_t expected_library_segment = 0x3000;
    // Use the same exact state/address contract before and within a quantum.
    // A budget may end between a stream byte and its lookup or word operand.
    const auto operand_width=[](const MillenniumDosTitleInitializationSession& session){
        using State=MillenniumDosTitleInitializationState;
        std::uint16_t instruction=0;
        unsigned width=0;
        switch(session.state_){
        case State::post_descriptor_next_loop_stream_byte_boundary:
        case State::post_descriptor_first_loop_encoded_stream_byte_boundary:
        case State::post_descriptor_first_loop_encoded_high_nibble_byte_boundary:
            instruction=0x1428;width=1;break;
        case State::post_descriptor_first_loop_encoded_xlat_byte_boundary:
        case State::post_descriptor_first_loop_encoded_high_xlat_byte_boundary:
            instruction=0x1470;width=1;break;
        case State::post_descriptor_first_loop_encoded_escape_word_boundary:
        case State::post_descriptor_first_loop_encoded_high_escape_word_boundary:
            instruction=0x1437;width=2;break;
        case State::post_descriptor_first_loop_encoded_mode_two_word_boundary:
        case State::post_descriptor_first_loop_encoded_high_mode_two_word_boundary:
            instruction=0x144a;width=2;break;
        case State::post_descriptor_first_loop_encoded_mode_two_escape_word_boundary:
        case State::post_descriptor_first_loop_encoded_high_mode_two_escape_word_boundary:
            instruction=0x1452;width=2;break;
        case State::post_descriptor_first_loop_encoded_mode_two_second_escape_word_boundary:
        case State::post_descriptor_first_loop_encoded_high_mode_two_second_escape_word_boundary:
            instruction=0x1458;width=2;break;
        default:return 0U;
        }
        if(session.continuation_address_!=instruction)return 0U;
        if(width==1)return session.far_byte_boundary_.instruction_address==instruction?width:0U;
        return session.far_read_boundary_.instruction_address==instruction
            &&session.far_read_boundary_.word_count==1?width:0U;
    };
    if (operand_width(*this)==0
        || title_library_segment_ != expected_library_segment
        || title_library.size() != 18907 || to_hex(sha256(title_library)) != expected_title_library_sha
        || last_sequence_ == std::numeric_limits<std::uint64_t>::max()
        || request.first_sequence != last_sequence_ + 1 || request.maximum_observations == 0
        || request.maximum_observations > 256
        || request.first_sequence > std::numeric_limits<std::uint64_t>::max()
            - request.maximum_observations) {
        result.error = "TITLE.LIB stream drive requires an exact relocated descriptor operand boundary";
        return result;
    }

    auto next = *this;
    const auto title_library_base = static_cast<std::uint32_t>(expected_library_segment) * 16U;
    for (std::size_t count = 0; count < request.maximum_observations; ++count) {
        const auto width=operand_width(next);
        const auto byte_boundary=width==1;
        const auto word_boundary=width==2;
        if (!byte_boundary && !word_boundary) {
            // The next operation lies outside the admitted stream decoder.
            result.accepted = count != 0;
            result.stopped_at_boundary = count != 0;
            result.observation_count = count;
            if (result.accepted) *this = std::move(next);
            else result.error = "TITLE.LIB stream drive reached an unadmitted decoder boundary";
            return result;
        }
        const auto source_segment = byte_boundary
            ? next.far_byte_boundary_.source_segment : next.far_read_boundary_.source_segment;
        const auto source_offset = byte_boundary
            ? next.far_byte_boundary_.source_offset : next.far_read_boundary_.source_offset;
        // This is the single relocation established by the preceding verified
        // TITLE.LIB descriptor: $3000:0000 -> $32a1:0000 at file +$2a10.
        // Do not accept physical-equivalent segment aliases here.
        if (source_segment != relocated_stream_segment) {
            result.error = "TITLE.LIB stream drive rejected a non-canonical source segment";
            return result;
        }
        const auto physical = static_cast<std::uint32_t>(source_segment) * 16U
            + source_offset;
        if (physical < title_library_base) {
            result.error = "TITLE.LIB stream drive source precedes the admitted library";
            return result;
        }
        const auto file_offset = physical - title_library_base;
        if (file_offset < 0x2a16U || file_offset >= title_library.size()
            || (word_boundary && file_offset + 1U >= title_library.size())) {
            result.error = "TITLE.LIB stream drive source is outside the admitted second descriptor";
            return result;
        }
        try {
            if (byte_boundary) {
                const auto boundary = next.far_byte_boundary_;
                next.observe_far_byte({request.first_sequence + count,
                    boundary.instruction_address, source_segment,
                    source_offset, title_library[file_offset]});
            } else {
                const auto boundary = next.far_read_boundary_;
                const auto word = static_cast<std::uint16_t>(title_library[file_offset]
                    | static_cast<std::uint16_t>(title_library[file_offset + 1U]) << 8U);
                next.observe_far_word({request.first_sequence + count,
                    boundary.instruction_address, source_segment, source_offset, word});
            }
        } catch (const std::exception& error) {
            result.error = error.what();
            return result;
        }
    }
    result.accepted = true;
    result.stopped_at_boundary = operand_width(next)==0;
    result.observation_count = request.maximum_observations;
    *this = std::move(next);
    return result;
}

void MillenniumDosTitleInitializationSession::advance_encoded_record_complete(){
    if(state_!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_record_complete
        ||continuation_address_!=0x1488)
        throw std::runtime_error("Detached Millennium DOS post-record dispatch");
    if(second_descriptor_payload_){
        state_=MillenniumDosTitleInitializationState::post_descriptor_second_loop_decoded_record_boundary;
        return;
    }
    std::uint16_t source_offset=0,source_segment=0; bool found_offset=false,found_segment=false;
    for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it){
        if(!it->explicit_segment&&it->width==MillenniumDosTitleInitializationEffectWidth::word){
            if(!found_offset&&it->offset==0x138c){source_offset=it->value;found_offset=true;}
            if(!found_segment&&it->offset==0x138e){source_segment=it->value;found_segment=true;}
        }
        if(found_offset&&found_segment)break;
    }
    if(!found_offset||!found_segment)
        throw std::runtime_error("Missing Millennium DOS post-record source pointer");
    effects_.insert(effects_.end(),{{0x1489,"DS",child_code_segment_},
        {0x148c,"ES",child_code_segment_},{0x148d,"AL",selected_mode_}});
    if(selected_mode_==1){
        effects_.insert(effects_.end(),{{0x149f,"SI",source_offset},{0x149f,"DS",source_segment},
            {0x14a4,"FLAGS.DF",0},{0x14a5,"CH",0},{0x14a7,"DX",0}});
        far_byte_boundary_={0x14a9,source_segment,source_offset,0};
        continuation_address_=0x14a9;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_one_header_byte_boundary;
    }else if(selected_mode_==2){
        effects_.insert(effects_.end(),{{0x163c,"ES",child_code_segment_},
            {0x163d,"SI",source_offset},{0x163d,"DS",source_segment},
            {0x1642,"FLAGS.DF",0},{0x1643,"CH",0},{0x1645,"DX",0}});
        far_byte_boundary_={0x1647,source_segment,source_offset,0};
        continuation_address_=0x1647;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_byte_boundary;
    }else{
        effects_.insert(effects_.end(),{{0x14e5,"ES",child_code_segment_},
            {0x14e6,"SI",source_offset},{0x14e6,"DS",source_segment},
            {0x14eb,"FLAGS.DF",0},{0x14ec,"CH",0},{0x14ee,"DX",0}});
        far_byte_boundary_={0x14f0,source_segment,source_offset,0};
        continuation_address_=0x14f0;
        state_=selected_mode_==4
            ?MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_byte_boundary
            :MillenniumDosTitleInitializationState::post_descriptor_first_loop_other_header_byte_boundary;
    }
}
namespace {
constexpr auto titles_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr auto startup_sha =
    "6bb7c15471e42155d44449cf6e814a538f3a0ee686126f7c2befa91cfb0d08d7";
constexpr auto wrapper_request_sha =
    "f7dee937ac756b0aa6c9b287ba8dcf985d7a6fe539612de66cd4871184d85680";
constexpr auto result_continuation_sha =
    "4ffa7a86b6e398183f251b7de848cefe76ed4e10fd9ddd95b5c8548539fb2704";
constexpr auto mode_one_callee_sha =
    "a4db63f6cc6d8ba1004340b3f25b1d21299bd14a3466189d0bb495434c5849a2";
constexpr auto other_mode_callee_sha =
    "0dab61c355813642910e49ec8fecc80def19a584a51a8323b3ad0e644468a5fe";
constexpr auto mode_one_followup_sha =
    "1c2afa83de99564ceb8e9168f7d6fa586ef7ba21ec2b7d1bdaad9291ec3efc0a";
constexpr auto other_mode_followup_sha =
    "111aabbae0194a132060f1acd6cc5d6c100ccb9c64facdb64c90785a845e6c6b";
constexpr auto mode_one_palette_sha =
    "9d1fdeadf710e7f0a6736f172415e15d7db87480588ec771327f30128afb43e9";
constexpr auto other_mode_palette_sha =
    "ce46bce999708ea5109a857b0b6ecc02ece34eaf431cd148ef1aa1c0e80aed0a";
constexpr auto allocation_path_sha =
    "62bb857bf927ca3392900f9a8f26b9ab23f0780cd84c0ccf248f084e17c02ba7";
constexpr auto file_open_wrapper_sha =
    "06a31ffeae96544b136159050eabb961328023c749e073cd9e9e0b752a905884";
constexpr auto allocation_failure_sha =
    "d0f75b0f97509ff14ce1308b5a829de214523523b3fdc6ea7270df3a13e0ea5b";
constexpr auto allocation_caller_sha =
    "8f78c75697fe56993706c0b6ea69df78c90922b27775feaccb9f40071abbff1f";
constexpr auto title_library_name_sha =
    "62bfc3e4275f23097edf305a3e1144d3eac79b4a4c75cc35cfbb3eb0b9255aed";
constexpr auto file_helper_sha =
    "4fd3a9694c9ea36d7baf33607ed0b70ac764bb1f27bb6b686c3401bce5ef6b3d";
constexpr auto sized_allocation_prefix_sha =
    "b24d8fd1fa6200c9ea1cf43cfdd413e90089b63d0608efb3866beb8b782b5f3a";
constexpr auto allocation_tail_sha =
    "aa3738ee068dcdc02e63c90b3021d9da8672878ef0bae3af7a6ac35f50a3a578";
constexpr auto caller_to_library_sha =
    "e46d29382663f4876715eaf8aa2808956def21c90460f7b629c2adb213696f7c";
constexpr auto library_loader_sha =
    "63d5b5a645879a0a79ed0a7c880051e98ddf62b91f07616c0a72d035ee9581cf";
constexpr auto dos_io_helpers_sha =
    "d74f413ecf61f099d786f957f3f7a17e0044a78027bac844912b087e33d27b27";
constexpr auto non_mode_one_return_sha =
    "66c5cf6c6a51f92ec93650c960546e562bd382e96d85f93ab15df8b5a82982b0";
constexpr auto post_library_call_sha =
    "802c3d3da0e9eebe7f5ccfaac938d6c4eba76d4dc6ffb190ef9d719d0a0c4044";
constexpr auto post_library_callee_sha =
    "687219b5f60eaec217f38860abfc29c8c407b95cb809caa61878e6db3a4ce454";
constexpr auto vector_query_prefix_sha =
    "a00fdf978777b8b563efc5c4d39f3e3fbafea0ef764f134c6ee308d9927b6e73";
constexpr auto vector_zero_install_sha =
    "2b274ecea07db05da2e4f091e648ba5bbec8132d34d60668d47fd57681ae854b";
constexpr auto vector_four_query_sha =
    "918d021be641065df0e5519ec984e3d556fb7300e6db321a79cc6b591a54c933";
constexpr auto vector_four_install_sha =
    "b78f3be0ba4b6067faaf00309ac1bf821468fae7ef2ec46e43c575de8f95860e";
constexpr auto vector_setup_return_sha =
    "f32140aa070695a63e56de66fdcdb32c78b2d378318715dc2d8da83a349f0787";
constexpr auto first_bios_setup_sha =
    "5531aa8efe777cde6344e051bee61deb3e45e685e91c345006caf34bf306b0a7";
constexpr auto setup_return_sha =
    "ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e";
constexpr auto next_setup_call_sha =
    "8e9933fc8751a312d2c247e94987439ae91db1d7e288c14190035b2d6c3da1c8";
constexpr auto next_setup_callee_sha =
    "9c04e42a78762c9c76a807afa61b40ffc12e61e5aa5408fa11a252bdb81dba54";
constexpr auto followup_setup_prefix_sha =
    "00c5baf9b1d28d3216e6375b48f79ace14faac8b8037e6689703c6b510941d9d";
constexpr auto vector_hook_suffix_sha =
    "7744cad5e7d132e889a6b64095bd9a8c0d61726b46399e549c923ffa459603ff";
constexpr auto video_hook_prefix_sha =
    "31e40c32854737bd7eb5e63cfdf1da8d6a4b592793993f02ae1eef102f0d85b4";
constexpr auto video_hook_suffix_sha =
    "5f72f7b8f67574d774c5ba8e480cd8257accfab90651d94836d356edbe738861";
constexpr auto post_video_hook_branch_sha =
    "a111bf870ff60815e5d9f6a8c5d3a765335dcc8d77e1b0034b185b0872a3ec4d";
constexpr auto post_video_setup_sha =
    "c35f93db0d58443d76374684ed2c54ce78ddb7fc8e01ffa809026382450b4868";
constexpr auto post_video_setup_caller_sha =
    "b4b7b699e4630db6451b59ae2fe1eb6515b4c441ab5e60f2205746036efdf7fb";
constexpr auto graphics_request_sha =
    "d17cc200504c832c3062e1c6951c753a8819c0fd1255b7273c28b3fcf1f3e363";
constexpr auto descriptor_caller_sha =
    "646ada76ab8f0b370cd3e1f3001cf2e21a5105bbcf650cf6239bf801853754dd";
constexpr auto descriptor_prefix_sha =
    "f6be40d902e1d36bd640df417e6a3b8e813b4fce0c7bbf7801a33ae44d60a897";
constexpr auto descriptor_pointer_suffix_sha =
    "e8b21803c3739aac65b59a9919f03c97d0d55daf7fd2a35e7567973765724921";
constexpr auto descriptor_dimensions_sha =
    "787613791d00d3ae372e3ec9b7b02d56a0704b9e14b44e2d6874b125927befe6";
constexpr auto descriptor_product_adjust_sha =
    "0653c7fb33f8d3c60d973b7c038f4c724ffd194abd7f21990762340477246ed4";
constexpr auto descriptor_first_byte_sha =
    "ed46676eb54a03e725cbb96371e4fd13852a350ba5b027e5c59dda07c78b8ecf";
constexpr auto descriptor_second_byte_sha =
    "172d30853354efec879699618dd36f3fbda28ddd07d8ea66bc2a23ace6ee6753";
constexpr auto descriptor_request_caller_sha =
    "d095399b2a968131f10112f1895b1449f6d1572052c032e48289218e5d07355b";
constexpr auto descriptor_loop_tail_sha =
    "84ec36cbf00b01304cfbd75024c0ac7571a5776b4e364049f3b84ebfe3315612";
constexpr auto next_descriptor_payload_prefix_sha =
    "912d067ef688829815594e9fdf4e2ae8f03051cd3be882dc482a02dae032d39b";
constexpr auto descriptor_stream_decoder_sha =
    "6486e029d2b5a8a720d7fab7c7e675fb56e267a3d7cfc9e328014a153b545a07";
constexpr auto private_wrapper_epilogue_sha =
    "a6e3a351304f487a18bc22e460403bfcdb5e702831b037aa0a90a56bf3cf7baf";
constexpr auto post_descriptor_return_sha =
    "ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e";
constexpr auto post_descriptor_caller_sha =
    "dcf069067320f72293bfab75c541e1685ad422f1f1270e5ef5f49543b0ca4a10";
constexpr auto first_title_loop_prefix_sha =
    "8ae5339224f631de9dbf852ab43c5553849b37ef00289e0a34055e73a760357a";
constexpr auto title_output_pointer_seed_sha =
    "b0f66adc83641586656866813fd9dd0b8ebb63796075661ba45d1aa8089e1d44";
constexpr auto function_001a_record_region_sha =
    "87bcb84e04957f217a47bf3c3b5fa19228ff60585fd60721daf861325a60227a";
constexpr auto encoded_record_prefix_sha =
    "a38148b66817871d8731829b2a0703e48b2e7fecb0fee51112be1e8e3b0332d0";
constexpr auto encoded_payload_prefix_sha =
    "912d067ef688829815594e9fdf4e2ae8f03051cd3be882dc482a02dae032d39b";
constexpr auto encoded_nibble_dispatch_sha =
    "dd7abdeaa64d537ee31fb6c4dffe319a7f824226ca44bb33e0f4cb3986560be7";
constexpr auto mode_four_dispatch_sha =
    "7967c8650f118732cc5c884ea6d332a8dbe6dc060e5736088e7b5d0f1fb081ad";
constexpr auto mode_four_pointer_setup_sha =
    "357174e7e223bf63d4e8ed46e9bacd844d3d453889a8a583dad137caf4f3416f";
constexpr auto mode_four_setup_suffix_sha =
    "a2fb9b438c29eb19e2b381499ea611e1af7c160fdb5d6975aff0fd9b28266c40";
constexpr auto mode_four_normalizer_sha =
    "515520598575ae941301a7206f70bc7505f0799acbd74ba83ed7f1a17f001a6d";
constexpr auto mode_four_planar_body_sha =
    "416385b5fd03b0fec92663dea3d60f6d556c6310a4af97db9d5bd52874abba49";
}

MillenniumDosTitleInitializationSession::MillenniumDosTitleInitializationSession(
    const std::span<const std::uint8_t> titles_executable,
    const std::uint16_t child_code_segment, const std::uint64_t entry_sequence)
    : last_sequence_(entry_sequence), child_code_segment_(child_code_segment) {
    constexpr std::size_t startup_offset = 0x1a80;
    constexpr std::size_t startup_size = 24;
    constexpr std::size_t wrapper_offset = 0x22;
    constexpr std::size_t wrapper_request_size = 7;
    constexpr std::size_t result_continuation_offset = 0x1a98;
    constexpr std::size_t result_continuation_size = 29;
    constexpr std::size_t mode_one_callee_offset = 0x19c6;
    constexpr std::size_t other_mode_callee_offset = 0x19da;
    constexpr std::size_t selected_callee_prefix_size = 11;
    constexpr std::size_t mode_one_followup_offset = 0x034c;
    constexpr std::size_t mode_one_followup_size = 35;
    constexpr std::size_t other_mode_followup_offset = 0x0387;
    constexpr std::size_t other_mode_followup_size = 18;
    if (titles_executable.size() != 7022
        || to_hex(sha256(titles_executable.subspan(0x139f,62)))
            != "42a404d94066eaf9e459169575427bb04a594c88fc1b683db6e3574e32b39e5a"
        || to_hex(sha256(titles_executable.subspan(0x1afb,15)))
            != "b4c5b260c0b7061bc5c179aafb00bdf53a6be8252985cea8d305ed389724d663"
        || to_hex(sha256(titles_executable.subspan(0x0e6b,116)))
            != "06323277c5dc901ffa5fa711f7e85ba1f4b27c71552f84440c5f4ba1f285b91e"
        || to_hex(sha256(titles_executable.subspan(0x1b20,8)))
            != "941449ea637d026bfe0a0f813b5da7ce8848291f05ef524889cb8b09df0830a6"
        || to_hex(sha256(titles_executable.subspan(0x1831,9)))
            != "93d8217ed5b2fbb49ff65b6591d99dae23e84d40ae262e8e5060c18421eafc75"
        || to_hex(sha256(titles_executable)) != titles_sha
        || child_code_segment == 0 || entry_sequence == 0
        || to_hex(sha256(titles_executable.subspan(startup_offset, startup_size)))
            != startup_sha
        || to_hex(sha256(titles_executable.subspan(
               wrapper_offset, wrapper_request_size))) != wrapper_request_sha
        || to_hex(sha256(titles_executable.subspan(result_continuation_offset,
               result_continuation_size))) != result_continuation_sha
        || to_hex(sha256(titles_executable.subspan(mode_one_callee_offset,
               selected_callee_prefix_size))) != mode_one_callee_sha
        || to_hex(sha256(titles_executable.subspan(other_mode_callee_offset,
               selected_callee_prefix_size))) != other_mode_callee_sha
        || to_hex(sha256(titles_executable.subspan(mode_one_followup_offset,
               mode_one_followup_size))) != mode_one_followup_sha
        || to_hex(sha256(titles_executable.subspan(other_mode_followup_offset,
               other_mode_followup_size))) != other_mode_followup_sha
        || to_hex(sha256(titles_executable.subspan(0x004c,48)))
            != mode_one_palette_sha
        || to_hex(sha256(titles_executable.subspan(0x0377,16)))
            != other_mode_palette_sha
        || to_hex(sha256(titles_executable.subspan(0x1a1f,67)))
            != allocation_path_sha
        || to_hex(sha256(titles_executable.subspan(0x19f6,5)))
            != file_open_wrapper_sha
        || to_hex(sha256(titles_executable.subspan(0x1a7c,4)))
            != allocation_failure_sha
        || to_hex(sha256(titles_executable.subspan(0x1abb,10)))
            != allocation_caller_sha
        || to_hex(sha256(titles_executable.subspan(0x0d4e,10)))
            != title_library_name_sha
        || to_hex(sha256(titles_executable.subspan(0x19f6,41)))
            != file_helper_sha
        || to_hex(sha256(titles_executable.subspan(0x1a62,6)))
            != sized_allocation_prefix_sha
        || to_hex(sha256(titles_executable.subspan(0x1a62,30)))
            != allocation_tail_sha
        || to_hex(sha256(titles_executable.subspan(0x1abb,52)))
            != caller_to_library_sha
        || to_hex(sha256(titles_executable.subspan(0x0d5f,268)))
            != library_loader_sha
        || to_hex(sha256(titles_executable.subspan(0x0436,109)))
            != dos_io_helpers_sha
        || to_hex(sha256(titles_executable.subspan(0x0e5d,14)))
            != non_mode_one_return_sha
        || to_hex(sha256(titles_executable.subspan(0x1aef,3)))
            != post_library_call_sha
        || to_hex(sha256(titles_executable.subspan(0x19ac,7)))
            != post_library_callee_sha
        || to_hex(sha256(titles_executable.subspan(0x0fec,10)))
            != vector_query_prefix_sha
        || to_hex(sha256(titles_executable.subspan(0x0ff6,18)))
            != vector_zero_install_sha
        || to_hex(sha256(titles_executable.subspan(0x1008,5)))
            != vector_four_query_sha
        || to_hex(sha256(titles_executable.subspan(0x100d,18)))
            != vector_four_install_sha
        || to_hex(sha256(titles_executable.subspan(0x101f,5)))
            != vector_setup_return_sha
        || to_hex(sha256(titles_executable.subspan(0x19b3,8)))
            != first_bios_setup_sha
        || to_hex(sha256(titles_executable.subspan(0x19c3,1)))
            != setup_return_sha
        || to_hex(sha256(titles_executable.subspan(0x1af2,3)))
            != next_setup_call_sha
        || to_hex(sha256(titles_executable.subspan(0x10a7,49)))
            != next_setup_callee_sha
        || to_hex(sha256(titles_executable.subspan(0x104e,15)))
            != followup_setup_prefix_sha
        || to_hex(sha256(titles_executable.subspan(0x105d,27)))
            != vector_hook_suffix_sha
        || to_hex(sha256(titles_executable.subspan(0x11a0,13)))
            != video_hook_prefix_sha
        || to_hex(sha256(titles_executable.subspan(0x11ad,19)))
            != video_hook_suffix_sha
        || to_hex(sha256(titles_executable.subspan(0x1afb,10)))
            != post_video_hook_branch_sha
        || to_hex(sha256(titles_executable.subspan(0x125e,42)))
            != post_video_setup_sha
        || to_hex(sha256(titles_executable.subspan(0x1b0a,10)))
            != post_video_setup_caller_sha
        || to_hex(sha256(titles_executable.subspan(0x0ef3,16)))
            != graphics_request_sha
        || to_hex(sha256(titles_executable.subspan(0x1625,27)))
            != descriptor_caller_sha
        || to_hex(sha256(titles_executable.subspan(0x1290,26)))
            != descriptor_prefix_sha
        || to_hex(sha256(titles_executable.subspan(0x12aa,35)))
            != descriptor_pointer_suffix_sha
        || to_hex(sha256(titles_executable.subspan(0x12d0,18)))
            != descriptor_dimensions_sha
        || to_hex(sha256(titles_executable.subspan(0x12e2,7)))
            != descriptor_product_adjust_sha
        || to_hex(sha256(titles_executable.subspan(0x12e9,9)))
            != descriptor_first_byte_sha
        || to_hex(sha256(titles_executable.subspan(0x12f2,20)))
            != descriptor_second_byte_sha
        || to_hex(sha256(titles_executable.subspan(0x1640,39)))
            != descriptor_request_caller_sha
        || to_hex(sha256(titles_executable.subspan(0x1863,4)))
            != descriptor_loop_tail_sha
        || to_hex(sha256(titles_executable.subspan(0x1319,15)))
            != next_descriptor_payload_prefix_sha
        || to_hex(sha256(titles_executable.subspan(0x1328,96)))
            != descriptor_stream_decoder_sha
        || to_hex(sha256(titles_executable.subspan(0x0029,6)))
            != private_wrapper_epilogue_sha
        || to_hex(sha256(titles_executable.subspan(0x0f14,1)))
            != post_descriptor_return_sha
        || to_hex(sha256(titles_executable.subspan(0x1b1d,3)))
            != post_descriptor_caller_sha
        || to_hex(sha256(titles_executable.subspan(0x1841,34)))
            != first_title_loop_prefix_sha
        || to_hex(sha256(titles_executable.subspan(0x000c,6)))
            != title_output_pointer_seed_sha
        || to_hex(sha256(titles_executable.subspan(0x0edf,20)))
            != function_001a_record_region_sha
        || to_hex(sha256(titles_executable.subspan(0x1306,19)))
            != encoded_record_prefix_sha
        || to_hex(sha256(titles_executable.subspan(0x1319,15)))
            != encoded_payload_prefix_sha
        || to_hex(sha256(titles_executable.subspan(0x1328,31)))
            != encoded_nibble_dispatch_sha
        || to_hex(sha256(titles_executable.subspan(0x1388,23)))
            != mode_four_dispatch_sha
        || to_hex(sha256(titles_executable.subspan(0x13e3,49)))
            != mode_four_pointer_setup_sha
        || to_hex(sha256(titles_executable.subspan(0x1414,41)))
            != mode_four_setup_suffix_sha
        || to_hex(sha256(titles_executable.subspan(0x003c,17)))
            != mode_four_normalizer_sha
        || to_hex(sha256(titles_executable.subspan(0x14c5,0x76)))
            != mode_four_planar_body_sha) {
        throw std::runtime_error("Unsupported Millennium DOS title initialization media");
    }
}

void MillenniumDosTitleInitializationSession::
observe_selected_callee_private_interrupt_result(
    const MillenniumDosTitleSelectedCalleeResultObservation& observation) {
    const auto expected_return=static_cast<std::uint16_t>(
        selected_call_target_==0x1ac6?0x1ad1:0x1ae5);
    if(state_!=MillenniumDosTitleInitializationState::
            selected_callee_private_interrupt_result_boundary
        ||observation.sequence!=last_sequence_+1
        ||observation.interrupt_address!=0x0127
        ||observation.wrapper_return_address!=0x0129
        ||observation.selected_callee_return_address!=expected_return){
        throw std::runtime_error(
            "Detached Millennium DOS selected-callee private-interrupt result");
    }
    selected_callee_observed_ax_=observation.ax;
    selected_callee_observed_flags_=observation.flags;
    selected_followup_call_address_=expected_return;
    selected_followup_call_target_=static_cast<std::uint16_t>(
        selected_call_target_==0x1ac6?0x044c:0x0487);
    selected_callee_boundary_.result_observed=true;
    last_sequence_=observation.sequence;
    state_=MillenniumDosTitleInitializationState::selected_followup_call_boundary;
}

void MillenniumDosTitleInitializationSession::execute_selected_followup_start(
    const std::uint64_t sequence,
    const std::uint16_t selected_followup_call_address,
    const std::uint16_t selected_followup_call_target) {
    if(state_!=MillenniumDosTitleInitializationState::selected_followup_call_boundary
        ||sequence!=last_sequence_+1
        ||selected_followup_call_address!=selected_followup_call_address_
        ||selected_followup_call_target!=selected_followup_call_target_){
        throw std::runtime_error("Detached Millennium DOS title BIOS continuation");
    }
    if(selected_followup_call_target_==0x044c){
        const auto red=post_video_repeat_?owned_palette_byte(memory_effects_,child_code_segment_,0x014c):0;
        const auto green=post_video_repeat_?owned_palette_byte(memory_effects_,child_code_segment_,0x014d):0;
        const auto blue=post_video_repeat_?owned_palette_byte(memory_effects_,child_code_segment_,0x014e):0;
        memory_effects_.push_back({0x044e,0x0107,
            MillenniumDosTitleInitializationEffectWidth::byte,1});
        effects_.insert(effects_.end(),{
            {0x044c,"AL",1},{0x0452,"DS",child_code_segment_},
            {0x0454,"SI",0x014c},{0x0457,"CX",0x0010},
            {0x045b,"BX",0x0010},{0x045e,"BX",0x0000},
            {0x0461,"DH",static_cast<std::uint16_t>(red)},
            {0x0464,"CH",static_cast<std::uint16_t>(green)},
            {0x0467,"CL",static_cast<std::uint16_t>(blue)},
            {0x0469,"AH",0x10},{0x046b,"AL",0x10}});
        bios_boundary_={selected_followup_call_address_,0x044c,0x046d,0x10,
            0x1010,0,static_cast<std::uint16_t>((green<<8U)|blue),0xff00,
            static_cast<std::uint16_t>(red<<8U),0x014c,false};
    } else if(selected_followup_call_target_==0x0487){
        effects_.insert(effects_.end(),{
            {0x0487,"DS",child_code_segment_},{0x0489,"SI",0x0477},
            {0x048c,"CX",0x0010},{0x048f,"BL",0},
            {0x0492,"BH",0},{0x0494,"AX",0x1000}});
        bios_boundary_={selected_followup_call_address_,0x0487,0x0497,0x10,
            0x1000,0,0x0010,0,0,0x0477,false};
    } else {
        throw std::runtime_error("Unsupported Millennium DOS title BIOS continuation");
    }
    last_sequence_=sequence;
    continuation_address_=bios_boundary_.interrupt_address;
    state_=MillenniumDosTitleInitializationState::bios_palette_interrupt_boundary;
}

void MillenniumDosTitleInitializationSession::observe_bios_palette_result(
    const MillenniumDosTitleBiosResultObservation& observation,
    const std::span<const std::uint8_t> titles_executable) {
    complete_bios_palette_result(observation, titles_executable, false);
}

void MillenniumDosTitleInitializationSession::execute_native_palette_bios_service(
    const std::span<const std::uint8_t> titles_executable) {
    if (state_ != MillenniumDosTitleInitializationState::bios_palette_interrupt_boundary
        && state_ != MillenniumDosTitleInitializationState::library_palette_bios_interrupt_boundary) {
        throw std::runtime_error("Millennium DOS native palette service has no active INT 10h call");
    }
    if (last_sequence_ == std::numeric_limits<std::uint64_t>::max()
        || titles_executable.size() != 7022
        || to_hex(sha256(titles_executable)) != titles_sha) {
        throw std::runtime_error("Millennium DOS native palette service source identity mismatch");
    }

    const auto sequence = last_sequence_ + 1;
    const auto ax = bios_boundary_.ax;
    const auto source = bios_boundary_.source_address;
    std::vector<MillenniumDosTitlePaletteWrite> writes;
    const auto read_source_byte = [&](const std::uint16_t address) {
        if (post_video_repeat_) {
            if (const auto value = find_owned_palette_byte(
                    memory_effects_, child_code_segment_, address))
                return *value;
            // The title image is the initial owned process image. If no
            // admitted instruction has written this cell, its exact byte is
            // still the immutable hash-identified TITLES.EXE source.
        }
        const auto file_offset = static_cast<std::size_t>(address - 0x0100U);
        if (address < 0x0100U || file_offset >= titles_executable.size())
            throw std::runtime_error("Millennium DOS palette source is outside TITLES.EXE");
        return titles_executable[file_offset];
    };

    if (ax == 0x1000) {
        if (bios_boundary_.interrupt_address != 0x0497
            || bios_boundary_.bx > 0x0f00U
            || (bios_boundary_.bx & 0x00ffU) >= 16U) {
            throw std::runtime_error("Unsupported Millennium DOS EGA palette-register call");
        }
        const auto value = read_source_byte(source);
        if (value != static_cast<std::uint8_t>(bios_boundary_.bx >> 8U))
            throw std::runtime_error("Millennium DOS EGA palette operand contradicts its source byte");
        writes.push_back({sequence, bios_boundary_.interrupt_address, source,
            static_cast<std::uint16_t>(bios_boundary_.bx & 0xffU),
            MillenniumDosTitlePaletteWriteKind::ega_palette_register, value, 0, 0, 0});
    } else if (ax == 0x1010) {
        if (bios_boundary_.interrupt_address != 0x046d || bios_boundary_.bx >= 256U
            || (bios_boundary_.dx_known_mask & 0xff00U) != 0xff00U) {
            throw std::runtime_error("Unsupported Millennium DOS DAC color-register call");
        }
        const auto red = read_source_byte(source);
        const auto green = read_source_byte(static_cast<std::uint16_t>(source + 1U));
        const auto blue = read_source_byte(static_cast<std::uint16_t>(source + 2U));
        if (red > 63U || green > 63U || blue > 63U
            || static_cast<std::uint8_t>(bios_boundary_.dx_known_value >> 8U) != red
            || static_cast<std::uint8_t>(bios_boundary_.cx >> 8U) != green
            || static_cast<std::uint8_t>(bios_boundary_.cx) != blue) {
            throw std::runtime_error("Millennium DOS DAC operands contradict their source bytes");
        }
        writes.push_back({sequence, bios_boundary_.interrupt_address, source,
            bios_boundary_.bx, MillenniumDosTitlePaletteWriteKind::dac_color_register,
            0, red, green, blue});
    } else if (ax == 0x1012) {
        if (bios_boundary_.interrupt_address != 0x0fd8
            || bios_boundary_.dx_known_mask != 0xffffU
            || bios_boundary_.dx_known_value != source
            || bios_boundary_.cx == 0 || bios_boundary_.cx > 256U
            || static_cast<std::size_t>(bios_boundary_.bx) + bios_boundary_.cx > 256U) {
            throw std::runtime_error("Unsupported Millennium DOS DAC block call");
        }
        const auto required = static_cast<std::size_t>(bios_boundary_.cx) * 3U;
        if (source > std::numeric_limits<std::uint16_t>::max() - required)
            throw std::runtime_error("Millennium DOS DAC block source wraps its segment");
        for (std::size_t index = 0; index < bios_boundary_.cx; ++index) {
            const auto color_source = static_cast<std::uint16_t>(source + index * 3U);
            const auto red = owned_palette_byte(memory_effects_, child_code_segment_, color_source);
            const auto green = owned_palette_byte(memory_effects_, child_code_segment_,
                static_cast<std::uint16_t>(color_source + 1U));
            const auto blue = owned_palette_byte(memory_effects_, child_code_segment_,
                static_cast<std::uint16_t>(color_source + 2U));
            if (red > 63U || green > 63U || blue > 63U)
                throw std::runtime_error("Millennium DOS DAC block contains an invalid RGB6 component");
            writes.push_back({sequence, bios_boundary_.interrupt_address, color_source,
                static_cast<std::uint16_t>(bios_boundary_.bx + index),
                MillenniumDosTitlePaletteWriteKind::dac_color_register, 0, red, green, blue});
        }
    } else {
        throw std::runtime_error("Unsupported Millennium DOS native INT 10h palette function");
    }

    // These original paths overwrite FLAGS before testing them and do not
    // consume AX after INT 10h. Eon's palette service therefore returns a
    // canonical zero result; it is kept distinct from observed BIOS data.
    complete_bios_palette_result({sequence, bios_boundary_.interrupt_address,
        static_cast<std::uint16_t>(bios_boundary_.interrupt_address + 2U), 0, 0},
        titles_executable, true);
    palette_writes_.insert(palette_writes_.end(), writes.begin(), writes.end());
}

void MillenniumDosTitleInitializationSession::complete_bios_palette_result(
    const MillenniumDosTitleBiosResultObservation& observation,
    const std::span<const std::uint8_t> titles_executable,
    const bool native_compatibility_result) {
    if(state_==MillenniumDosTitleInitializationState::library_palette_bios_interrupt_boundary){
        if(last_sequence_==std::numeric_limits<std::uint64_t>::max()
            ||observation.sequence!=last_sequence_+1
            ||observation.interrupt_address!=0x0fd8||observation.return_address!=0x0fda
            ||titles_executable.size()!=7022||to_hex(sha256(titles_executable))!=titles_sha)
            throw std::runtime_error("Detached Millennium DOS library palette BIOS result");
        auto next=*this;
        next.bios_results_.push_back({observation.sequence,0x0fd8,0x0fda,
            observation.ax,observation.flags,native_compatibility_result});
        next.bios_boundary_.result_observed=true;
        next.effects_.insert(next.effects_.end(),{{0x0fdb,"DS",child_code_segment_},
            {0x0fdd,"ES",child_code_segment_}});
        next.last_sequence_=observation.sequence;
        next.continuation_address_=0x1bef;
        next.state_=MillenniumDosTitleInitializationState::post_library_setup_call_boundary;
        *this=std::move(next);
        return;
    }
    std::size_t palette_loop_results=0;
    for(const auto& result:bios_results_)
        if(result.interrupt_address!=0x0fd8)++palette_loop_results;
    const auto title_byte = [&](const std::uint16_t address) {
        if (post_video_repeat_) {
            if (const auto value = find_owned_palette_byte(
                    memory_effects_, child_code_segment_, address))
                return *value;
        }
        return titles_executable[static_cast<std::size_t>(address - 0x0100U)];
    };
    if(state_!=MillenniumDosTitleInitializationState::bios_palette_interrupt_boundary
        ||observation.sequence!=last_sequence_+1
        ||observation.interrupt_address!=bios_boundary_.interrupt_address
        ||observation.return_address
            !=static_cast<std::uint16_t>(
                selected_followup_call_target_==0x044c?0x046f:0x0499)
        ||titles_executable.size()!=7022
        ||to_hex(sha256(titles_executable))!=titles_sha
        ||palette_loop_results>=(post_video_repeat_?32U:16U)){
        throw std::runtime_error("Detached Millennium DOS title BIOS result");
    }
    bios_results_.push_back({observation.sequence,observation.interrupt_address,
        observation.return_address,observation.ax,observation.flags,native_compatibility_result});
    bios_boundary_.result_observed=true;
    last_sequence_=observation.sequence;
    const auto next_index=(palette_loop_results+1U)%16U;
    if(next_index!=0){
        if(selected_followup_call_target_==0x044c){
            const auto source=static_cast<std::uint16_t>(0x014c+next_index*3);
            const auto red=title_byte(source);
            const auto green=title_byte(static_cast<std::uint16_t>(source+1));
            const auto blue=title_byte(static_cast<std::uint16_t>(source+2));
            bios_boundary_={selected_followup_call_address_,0x044c,0x046d,0x10,
                0x1010,static_cast<std::uint16_t>(next_index),
                static_cast<std::uint16_t>((green<<8U)|blue),0xff00,
                static_cast<std::uint16_t>(red<<8U),source,false};
        } else {
            const auto source=static_cast<std::uint16_t>(0x0477+next_index);
            const auto value=titles_executable[source-0x0100];
            bios_boundary_={selected_followup_call_address_,0x0487,0x0497,0x10,
                0x1000,static_cast<std::uint16_t>((static_cast<std::uint16_t>(value)<<8U)
                    |static_cast<std::uint16_t>(next_index)),
                static_cast<std::uint16_t>(16-next_index),0,0,source,false};
        }
        return;
    }

    if(selected_followup_call_target_==0x044c){
        effects_.push_back({0x0472,"BL",0x000f});
        effects_.push_back({0x1ad4,"AL",1});
        memory_effects_.push_back({0x1ad6,0x0107,
            MillenniumDosTitleInitializationEffectWidth::byte,1});
    } else {
        effects_.push_back({0x0499,"BL",0x0010});
        effects_.push_back({0x1ae8,"AL",selected_mode_});
        if(selected_mode_==2){
            effects_.push_back({0x1aef,"AX",0xb800});
            memory_effects_.push_back({0x1af2,0x010a,
                MillenniumDosTitleInitializationEffectWidth::word,0xb800});
        }
    }
    if(post_video_repeat_){
        effects_.insert(effects_.end(),{{0x1c0b,"DS",child_code_segment_},
            {0x1c0d,"ES",child_code_segment_}});
        last_sequence_=observation.sequence;
        continuation_address_=0x1c0e;
        state_=MillenniumDosTitleInitializationState::post_video_setup_call_boundary;
        return;
    }
    effects_.push_back({0x1bb6,"DS",child_code_segment_});
    title_main_call_address_=0x1bb8;
    title_main_call_target_=0x1b1f;
    last_sequence_=observation.sequence;
    state_=MillenniumDosTitleInitializationState::title_main_allocation_call_boundary;
}

void MillenniumDosTitleInitializationSession::execute_title_main_allocation_start(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target){
    if(state_!=MillenniumDosTitleInitializationState::title_main_allocation_call_boundary
        ||sequence!=last_sequence_+1||call_address!=0x1bb8||call_target!=0x1b1f
        ||call_address!=title_main_call_address_||call_target!=title_main_call_target_){
        throw std::runtime_error("Detached Millennium DOS title allocation entry");
    }
    effects_.insert(effects_.end(),{{0x1b1f,"ES",child_code_segment_},
        {0x1b21,"BX",0x1000},{0x1b24,"AH",0x004a}});
    const auto initial_al=static_cast<std::uint16_t>(
        selected_mode_==2?0:selected_mode_);
    dos_boundary_={0x1b26,0x1b28,0x21,0x4a,0xffff,
        static_cast<std::uint16_t>(0x4a00|initial_al),0x1000,
        child_code_segment_,0,false};
    last_sequence_=sequence;
    state_=MillenniumDosTitleInitializationState::dos_resize_result_boundary;
}

void MillenniumDosTitleInitializationSession::observe_dos_memory_result(
    const MillenniumDosTitleDosResultObservation& observation){
    const auto memory_boundary=
        state_>=MillenniumDosTitleInitializationState::dos_resize_result_boundary
            &&state_<=MillenniumDosTitleInitializationState::
                dos_second_buffer_allocation_result_boundary;
    const auto library_allocation_boundary=
        state_==MillenniumDosTitleInitializationState::
                dos_file_sized_allocation_result_boundary
            ||state_==MillenniumDosTitleInitializationState::
                dos_single_paragraph_allocation_result_boundary
            ||state_==MillenniumDosTitleInitializationState::
                dos_scratch_allocation_result_boundary
            ||state_==MillenniumDosTitleInitializationState::
                dos_scratch_free_result_boundary;
    if((!memory_boundary&&!library_allocation_boundary)
        ||observation.sequence!=last_sequence_+1
        ||observation.interrupt_address!=dos_boundary_.interrupt_address
        ||observation.return_address!=dos_boundary_.return_address
        ||observation.carry!=((observation.flags&0x0001U)!=0)){
        throw std::runtime_error("Detached Millennium DOS title DOS-memory result");
    }
    dos_results_.push_back({observation.sequence,observation.interrupt_address,
        observation.return_address,observation.carry,observation.ax,
        observation.bx,observation.flags});
    dos_boundary_.result_observed=true;
    last_sequence_=observation.sequence;
    const auto low=static_cast<std::uint16_t>(observation.ax&0x00ff);
    switch(state_){
    case MillenniumDosTitleInitializationState::dos_resize_result_boundary:
        effects_.push_back({0x1b28,"BX",0xfa00});
        effects_.push_back({0x1b2b,"AH",0x0048});
        dos_boundary_={0x1b2d,0x1b2f,0x21,0x48,0xffff,
            static_cast<std::uint16_t>(0x4800|low),0xfa00,0,0,false};
        state_=MillenniumDosTitleInitializationState::
            dos_large_allocation_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_large_allocation_result_boundary:
        memory_effects_.push_back({0x1b2f,0x1aa2,
            MillenniumDosTitleInitializationEffectWidth::word,observation.bx});
        effects_.push_back({0x1b34,"ES",observation.ax});
        effects_.push_back({0x1b36,"AH",0x0049});
        dos_boundary_={0x1b38,0x1b3a,0x21,0x49,0xffff,
            static_cast<std::uint16_t>(0x4900|low),observation.bx,
            observation.ax,0,false};
        state_=MillenniumDosTitleInitializationState::dos_free_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_free_result_boundary:
        effects_.push_back({0x1b3a,"BX",0x1000});
        effects_.push_back({0x1b3d,"AH",0x0048});
        dos_boundary_={0x1b3f,0x1b41,0x21,0x48,0xffff,
            static_cast<std::uint16_t>(0x4800|low),0x1000,0,0,false};
        state_=MillenniumDosTitleInitializationState::
            dos_first_buffer_allocation_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_first_buffer_allocation_result_boundary:
        memory_effects_.push_back({0x1b44,0x010e,
            MillenniumDosTitleInitializationEffectWidth::word,observation.ax});
        if(observation.carry){
            effects_.push_back({0x1b7c,"DX",1});
            memory_effects_.push_back({0x1bbb,0x1a9c,
                MillenniumDosTitleInitializationEffectWidth::word,observation.ax});
            failure_address_=0x1c6a;
            state_=MillenniumDosTitleInitializationState::allocation_failure_boundary;
            return;
        }
        effects_.push_back({0x1b4a,"BX",0x0fa1});
        effects_.push_back({0x1b4d,"AH",0x0048});
        dos_boundary_={0x1b4f,0x1b51,0x21,0x48,0xffff,
            static_cast<std::uint16_t>(0x4800|low),0x0fa1,0,0,false};
        state_=MillenniumDosTitleInitializationState::
            dos_second_buffer_allocation_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_second_buffer_allocation_result_boundary:
        memory_effects_.push_back({0x1b54,0x0112,
            MillenniumDosTitleInitializationEffectWidth::word,observation.ax});
        if(observation.carry){
            effects_.push_back({0x1b7c,"DX",1});
            memory_effects_.push_back({0x1bbb,0x1a9c,
                MillenniumDosTitleInitializationEffectWidth::word,observation.ax});
            failure_address_=0x1c6a;
            state_=MillenniumDosTitleInitializationState::allocation_failure_boundary;
            return;
        }
        effects_.push_back({0x1b5a,"DS",child_code_segment_});
        effects_.push_back({0x1b5c,"DX",0x0e4e});
        effects_.push_back({0x1af6,"AX",0x3d00});
        dos_boundary_={0x1af9,0x1afb,0x21,0x3d,0xffff,0x3d00,
            observation.bx,child_code_segment_,0x0e4e,false};
        dos_boundary_.source_address=0x0e4e;
        dos_boundary_.source_size=10;
        state_=MillenniumDosTitleInitializationState::dos_file_open_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_file_sized_allocation_result_boundary:
        if(observation.carry){
            effects_.push_back({0x1b7c,"DX",1});
            memory_effects_.push_back({0x1bbb,0x1a9c,
                MillenniumDosTitleInitializationEffectWidth::word,observation.ax});
            failure_address_=0x1c6a;
            state_=MillenniumDosTitleInitializationState::allocation_failure_boundary;
            return;
        }
        title_library_segment_=observation.ax;
        title_library_paragraphs_=dos_boundary_.bx;
        memory_effects_.push_back({0x1b6b,0x0e48,
            MillenniumDosTitleInitializationEffectWidth::word,observation.ax});
        effects_.push_back({0x1b6f,"BX",1});
        effects_.push_back({0x1b72,"AH",0x0048});
        dos_boundary_={0x1b74,0x1b76,0x21,0x48,0xffff,
            static_cast<std::uint16_t>(0x4800|low),1,
            child_code_segment_,0,false};
        state_=MillenniumDosTitleInitializationState::
            dos_single_paragraph_allocation_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_single_paragraph_allocation_result_boundary:
        memory_effects_.push_back({0x1b76,0x1a9e,
            MillenniumDosTitleInitializationEffectWidth::word,observation.ax});
        effects_.push_back({0x1b79,"DX",0});
        memory_effects_.push_back({0x1bbb,0x1a9c,
            MillenniumDosTitleInitializationEffectWidth::word,observation.ax});
        effects_.push_back({0x1bc5,"BX",0xfa00});
        effects_.push_back({0x1bc8,"AH",0x0048});
        dos_boundary_={0x1bca,0x1bcc,0x21,0x48,0xffff,
            static_cast<std::uint16_t>(0x4800|low),0xfa00,
            child_code_segment_,0,false};
        state_=MillenniumDosTitleInitializationState::
            dos_scratch_allocation_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_scratch_allocation_result_boundary:
        memory_effects_.push_back({0x1bcc,0x1aa4,
            MillenniumDosTitleInitializationEffectWidth::word,observation.bx});
        effects_.push_back({0x1bd1,"ES",observation.ax});
        effects_.push_back({0x1bd3,"AH",0x0049});
        dos_boundary_={0x1bd5,0x1bd7,0x21,0x49,0xffff,
            static_cast<std::uint16_t>(0x4900|low),observation.bx,
            observation.ax,0,false};
        state_=MillenniumDosTitleInitializationState::dos_scratch_free_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_scratch_free_result_boundary:
        effects_.insert(effects_.end(),{{0x1bd7,"DS",child_code_segment_},
            {0x1bda,"DS",title_library_segment_},{0x1bda,"DX",0},
            {0x1bde,"CX",0xffff},{0x1be2,"DS",child_code_segment_},
            {0x1be3,"DS",title_library_segment_},{0x1be3,"SI",0},
            {0x1be7,"AX",0x0a00},{0x1bea,"DS",child_code_segment_},
            {0x0e5f,"FLAGS.DF",0},{0x0e60,"DX",0x0e4e},
            {0x0545,"AL",2},{0x0547,"AH",0x003d}});
        dos_boundary_={0x0549,0x054b,0x21,0x3d,0xffff,0x3d02,
            observation.bx,child_code_segment_,0x0e4e,false};
        dos_boundary_.source_address=0x0e4e;
        dos_boundary_.source_size=10;
        state_=MillenniumDosTitleInitializationState::dos_library_open_result_boundary;
        return;
    default: break;
    }
    throw std::runtime_error("Unsupported Millennium DOS title DOS-memory state");
}

void MillenniumDosTitleInitializationSession::observe_dos_file_result(
    const MillenniumDosTitleDosFileResultObservation& observation,
    const std::span<const std::uint8_t> title_library){
    if((state_!=MillenniumDosTitleInitializationState::dos_file_open_result_boundary
            &&state_!=MillenniumDosTitleInitializationState::dos_file_seek_result_boundary
            &&state_!=MillenniumDosTitleInitializationState::dos_file_close_result_boundary
            &&state_!=MillenniumDosTitleInitializationState::dos_library_open_result_boundary
            &&state_!=MillenniumDosTitleInitializationState::dos_library_read_result_boundary
            &&state_!=MillenniumDosTitleInitializationState::dos_library_close_result_boundary)
        ||observation.sequence!=last_sequence_+1
        ||observation.interrupt_address!=dos_boundary_.interrupt_address
        ||observation.return_address!=dos_boundary_.return_address
        ||observation.carry!=((observation.flags&0x0001U)!=0)){
        throw std::runtime_error("Detached Millennium DOS title file result");
    }
    const auto library_state=
        state_==MillenniumDosTitleInitializationState::dos_library_open_result_boundary
        ||state_==MillenniumDosTitleInitializationState::dos_library_read_result_boundary
        ||state_==MillenniumDosTitleInitializationState::dos_library_close_result_boundary;
    if(library_state&&(title_library.size()!=18907
        ||to_hex(sha256(title_library))
            !="6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678")){
        throw std::runtime_error("Exact Millennium DOS TITLE.LIB is unavailable");
    }
    if(state_==MillenniumDosTitleInitializationState::dos_library_read_result_boundary
        &&!observation.carry){
        const auto count=static_cast<std::uint32_t>(observation.ax);
        const auto capacity=static_cast<std::uint32_t>(title_library_paragraphs_)*16U;
        const auto displacement=
            static_cast<std::uint32_t>(dos_boundary_.segment-title_library_segment_)*16U
            +dos_boundary_.dx;
        if(count>dos_boundary_.cx||title_library_cursor_+count>title_library.size()
            ||(count!=0&&displacement+count>capacity)){
            throw std::runtime_error("Millennium DOS TITLE.LIB read exceeds source or buffer");
        }
    }
    if(state_==MillenniumDosTitleInitializationState::dos_library_close_result_boundary
        &&title_library_first_read_count_<6){
        throw std::runtime_error("Millennium DOS TITLE.LIB header was not loaded");
    }
    dos_file_results_.push_back({observation.sequence,observation.interrupt_address,
        observation.return_address,observation.carry,observation.ax,observation.bx,
        observation.cx,observation.dx,observation.flags});
    dos_boundary_.result_observed=true;
    last_sequence_=observation.sequence;
    switch(state_){
    case MillenniumDosTitleInitializationState::dos_file_open_result_boundary:
        if(observation.carry){
            failure_address_=0x05a3;
            state_=MillenniumDosTitleInitializationState::dos_file_failure_boundary;
            return;
        }
        dos_file_handle_=observation.ax;
        effects_.insert(effects_.end(),{{0x1b01,"BX",observation.ax},
            {0x1b02,"DX",0},{0x1b04,"CX",0},{0x1b06,"AX",0x4202}});
        dos_boundary_={0x1b09,0x1b0b,0x21,0x42,0xffff,0x4202,
            dos_file_handle_,child_code_segment_,0,false};
        state_=MillenniumDosTitleInitializationState::dos_file_seek_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_file_seek_result_boundary:
        if(observation.carry){
            failure_address_=0x05a3;
            state_=MillenniumDosTitleInitializationState::dos_file_failure_boundary;
            return;
        }
        dos_file_length_low_=observation.ax;
        effects_.push_back({0x1b0d,"BX",dos_file_handle_});
        effects_.push_back({0x1b0f,"AX",0x3e00});
        dos_boundary_={0x1b12,0x1b14,0x21,0x3e,0xffff,0x3e00,
            dos_file_handle_,child_code_segment_,observation.dx,false};
        dos_boundary_.cx=observation.cx;
        state_=MillenniumDosTitleInitializationState::dos_file_close_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_file_close_result_boundary: {
        const auto rounded=static_cast<std::uint16_t>(dos_file_length_low_+0x000f);
        const auto paragraphs=static_cast<std::uint16_t>(rounded>>4U);
        effects_.insert(effects_.end(),{{0x1b14,"AX",dos_file_length_low_},
            {0x1b15,"AX",rounded},{0x1b18,"CL",4},
            {0x1b1a,"AX",paragraphs},{0x1b1c,"BX",paragraphs},
            {0x1b62,"AH",0x0048}});
        dos_boundary_={0x1b64,0x1b66,0x21,0x48,0xffff,
            static_cast<std::uint16_t>(0x4800|(paragraphs&0x00ff)),
            paragraphs,child_code_segment_,observation.dx,false};
        dos_boundary_.cx=static_cast<std::uint16_t>(
            (observation.cx&0xff00U)|0x0004U);
        state_=MillenniumDosTitleInitializationState::
            dos_file_sized_allocation_result_boundary;
        return;
    }
    case MillenniumDosTitleInitializationState::dos_library_open_result_boundary:
        memory_effects_.push_back({0x054b,0x19c6,
            MillenniumDosTitleInitializationEffectWidth::word,observation.ax});
        if(observation.carry){
            failure_address_=0x0e6a;
            state_=MillenniumDosTitleInitializationState::dos_file_failure_boundary;
            return;
        }
        title_library_handle_=observation.ax;
        effects_.insert(effects_.end(),{{0x0e80,"CX",0x8000},
            {0x0e83,"DS",title_library_segment_},{0x0e83,"DX",0},
            {0x0575,"BX",title_library_handle_},{0x057a,"AH",0x003f}});
        dos_boundary_={0x057c,0x057e,0x21,0x3f,0xff00,0x3f00,
            title_library_handle_,title_library_segment_,0,false};
        dos_boundary_.cx=0x8000;
        title_library_cursor_=0;
        title_library_read_index_=0;
        state_=MillenniumDosTitleInitializationState::dos_library_read_result_boundary;
        return;
    case MillenniumDosTitleInitializationState::dos_library_read_result_boundary: {
        if(!observation.carry){
            if(title_library_read_index_==0)
                title_library_first_read_count_=observation.ax;
            for(std::uint32_t index=0;index<observation.ax;++index){
                memory_effects_.push_back({0x057c,
                    static_cast<std::uint16_t>(dos_boundary_.dx+index),
                    MillenniumDosTitleInitializationEffectWidth::byte,
                    title_library[title_library_cursor_+index],dos_boundary_.segment,true});
            }
            title_library_cursor_+=observation.ax;
        }
        ++title_library_read_index_;
        if(title_library_read_index_<9){
            constexpr std::array<std::uint16_t,9> segment_add{{
                0,0,0x1000,0x1000,0x2000,0x2000,0x3000,0x3000,0x4000}};
            constexpr std::array<std::uint16_t,9> offsets{{
                0,0x8000,0,0x8000,0,0x8000,0,0x8000,0}};
            const auto index=title_library_read_index_;
            const auto segment=static_cast<std::uint16_t>(
                title_library_segment_+segment_add[index]);
            const auto count=static_cast<std::uint16_t>(index==8?0xa000:0x8000);
            effects_.insert(effects_.end(),{{0x0575,"BX",title_library_handle_},
                {0x057a,"AH",0x003f}});
            dos_boundary_={0x057c,0x057e,0x21,0x3f,0xff00,0x3f00,
                title_library_handle_,segment,offsets[index],false};
            dos_boundary_.cx=count;
            return;
        }
        effects_.push_back({0x0597,"BX",title_library_handle_});
        effects_.push_back({0x059c,"AH",0x003e});
        dos_boundary_={0x059e,0x05a0,0x21,0x3e,0xffff,
            static_cast<std::uint16_t>(0x3e00|(observation.ax&0x00ffU)),
            title_library_handle_,child_code_segment_,observation.dx,false};
        dos_boundary_.cx=observation.cx;
        state_=MillenniumDosTitleInitializationState::dos_library_close_result_boundary;
        return;
    }
    case MillenniumDosTitleInitializationState::dos_library_close_result_boundary: {
        const auto word=[](const std::span<const std::uint8_t> bytes,
                           const std::size_t offset){
            return static_cast<std::uint16_t>(bytes[offset]
                |static_cast<std::uint16_t>(bytes[offset+1])<<8U);
        };
        const auto entry_count=word(title_library,0);
        const auto directory_offset=word(title_library,2);
        const auto segment_delta=static_cast<std::uint16_t>(
            static_cast<std::uint16_t>(title_library[4])<<8U);
        const auto unnormalised=static_cast<std::uint16_t>(directory_offset);
        const auto relocated_offset=static_cast<std::uint16_t>(unnormalised&0x000fU);
        const auto relocated_segment=static_cast<std::uint16_t>(
            title_library_segment_+segment_delta+(unnormalised>>4U));
        memory_effects_.push_back({0x0f2c,0x0e5d,
            MillenniumDosTitleInitializationEffectWidth::word,entry_count});
        memory_effects_.push_back({0x0f56,0x0e4a,
            MillenniumDosTitleInitializationEffectWidth::word,relocated_offset});
        memory_effects_.push_back({0x0f59,0x0e4c,
            MillenniumDosTitleInitializationEffectWidth::word,relocated_segment});
        effects_.insert(effects_.end(),{{0x0f25,"DS",title_library_segment_},
            {0x0f25,"SI",0},{0x0f2a,"AX",entry_count},
            {0x0f30,"CX",0},{0x0f32,"DX",title_library_segment_},
            {0x0f37,"AX",directory_offset},{0x0f3d,"BX",directory_offset},
            {0x0f3f,"AX",title_library[4]},
            {0x0f4c,"DX",static_cast<std::uint16_t>(title_library_segment_+segment_delta)},
            {0x0f4e,"CX",directory_offset},{0x0f5d,"DS",child_code_segment_},
            {0x0f60,"ES",child_code_segment_},{0x0f62,"DS",child_code_segment_}});
        continuation_address_=selected_mode_==1?0x0f6b:0x0f6a;
        state_=MillenniumDosTitleInitializationState::library_relocation_complete;
        return;
    }
    default: break;
    }
    throw std::runtime_error("Unsupported Millennium DOS title file state");
}

void MillenniumDosTitleInitializationSession::execute_post_relocation(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> title_library){
    if(state_!=MillenniumDosTitleInitializationState::library_relocation_complete
        ||last_sequence_==std::numeric_limits<std::uint64_t>::max()
        ||sequence!=last_sequence_+1||title_library.size()!=18907
        ||to_hex(sha256(title_library))
            !="6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678")
        throw std::runtime_error("Detached Millennium DOS TITLE.LIB palette setup");
    if(selected_mode_!=1){
        if(continuation_address_!=0x0f6a)
            throw std::runtime_error("Detached Millennium DOS TITLE.LIB return");
        effects_.insert(effects_.end(),{{0x0f5d,"DS",child_code_segment_},
            {0x0f60,"ES",child_code_segment_},{0x0f62,"DS",child_code_segment_},
            {0x0f63,"AL",selected_mode_}});
        last_sequence_=sequence;
        continuation_address_=0x1bef;
        state_=MillenniumDosTitleInitializationState::post_library_setup_call_boundary;
        return;
    }
    if(continuation_address_!=0x0f6b)
        throw std::runtime_error("Detached Millennium DOS TITLE.LIB palette setup");
    constexpr std::size_t directory=0x4813;
    // Later DOS reads target subsequent $8000-byte windows, not holes left
    // by a short first read in the base-segment prefix.
    if(title_library_first_read_count_<directory+4)
        throw std::runtime_error("Millennium DOS palette directory was not loaded");
    const auto directory_delta=static_cast<std::uint16_t>(
        title_library[directory]|title_library[directory+1]<<8U);
    const auto directory_segment=static_cast<std::uint16_t>(
        title_library[directory+2]|title_library[directory+3]<<8U);
    if(directory_delta!=6||directory_segment!=0)
        throw std::runtime_error("Unsupported Millennium DOS palette record pointer");
    // $0f9e reloads the constructed record pointer, replacing directory SI.
    const auto record=static_cast<std::size_t>(directory_delta)
        +static_cast<std::size_t>(directory_segment&0xffU)*0x1000U;
    if(record>title_library.size()||title_library.size()-record<0x1c)
        throw std::runtime_error("Millennium DOS palette record exceeds library");
    const auto palette_delta=static_cast<std::uint16_t>(
        title_library[record+0x1a]|title_library[record+0x1b]<<8U);
    const auto source=record+palette_delta+0x1cU;
    if(source>title_library.size()||title_library.size()-source<0x300
        ||title_library_first_read_count_<source+0x300
        ||directory_delta+static_cast<std::size_t>(palette_delta)+0x31cU>0x10000U)
        throw std::runtime_error("Millennium DOS palette copy exceeds source");
    auto next=*this;
    next.memory_effects_.push_back({0x0f81,0x0e59,
        MillenniumDosTitleInitializationEffectWidth::word,directory_delta});
    next.memory_effects_.push_back({0x0f8e,0x0e5b,
        MillenniumDosTitleInitializationEffectWidth::word,title_library_segment_});
    for(std::size_t index=0;index<0x300;++index)
        next.memory_effects_.push_back({0x0f9c,static_cast<std::uint16_t>(0x014c+index),
            MillenniumDosTitleInitializationEffectWidth::byte,0});
    for(std::size_t index=0;index<0x300;++index)
        next.memory_effects_.push_back({0x0fc6,static_cast<std::uint16_t>(0x014c+index),
            MillenniumDosTitleInitializationEffectWidth::byte,title_library[source+index]});
    next.effects_.insert(next.effects_.end(),{{0x0f93,"DI",0x014c},{0x0f96,"FLAGS.DF",0},{0x0f97,"AX",0},
        {0x0f99,"CX",0x0180},{0x0f9c,"CX",0},{0x0f9c,"DI",0x044c},
        {0x0f9e,"DS",title_library_segment_},{0x0f9e,"SI",directory_delta},
        {0x0fa3,"DI",0x014c},
        {0x0fac,"CX",static_cast<std::uint16_t>(title_library[record+2]+1U)},
        {0x0fb1,"DX",static_cast<std::uint16_t>((title_library[record+2]+1U)*3U)},
        {0x0fb9,"CX",static_cast<std::uint16_t>(title_library[record+1]+1U)},
        {0x0fba,"AX",palette_delta},
        {0x0fbe,"SI",static_cast<std::uint16_t>(directory_delta+palette_delta)},
        {0x0fc0,"SI",static_cast<std::uint16_t>(source)},
        {0x0fc3,"CX",0x0180},{0x0fc6,"CX",0},{0x0fc6,"DI",0x044c},
        {0x0fc6,"SI",static_cast<std::uint16_t>(source+0x300)},
        {0x0fc9,"DS",child_code_segment_},{0x0fca,"AX",0x1012},
        {0x0fce,"ES",child_code_segment_},{0x0fcf,"DX",0x014c},
        {0x0fd2,"BX",0},{0x0fd5,"CX",0x00ff}});
    next.bios_boundary_={0x1bec,0x0e5f,0x0fd8,0x10,0x1012,0,0x00ff,
        0xffff,0x014c,0x014c,false};
    next.last_sequence_=sequence;
    next.continuation_address_=0x0fd8;
    next.state_=MillenniumDosTitleInitializationState::library_palette_bios_interrupt_boundary;
    *this=std::move(next);
}

void MillenniumDosTitleInitializationSession::execute_post_library_setup(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target){
    if(state_!=MillenniumDosTitleInitializationState::post_library_setup_call_boundary
        ||sequence!=last_sequence_+1||call_address!=0x1bef||call_target!=0x1aac
        ||continuation_address_!=call_address)
        throw std::runtime_error("Detached Millennium DOS post-library setup");
    effects_.insert(effects_.end(),{{0x1aac,"DS",child_code_segment_},
        {0x1aae,"ES",child_code_segment_},{0x10f0,"FLAGS.DF",0},
        {0x10f1,"AX",0x3500}});
    dos_boundary_={0x10f4,0x10f6,0x21,0x35,0xffff,0x3500,
        0,child_code_segment_,0,false};
    last_sequence_=sequence;
    continuation_address_=0x10f4;
    state_=MillenniumDosTitleInitializationState::dos_get_vector_zero_result_boundary;
}

void MillenniumDosTitleInitializationSession::observe_dos_vector_result(
    const MillenniumDosTitleDosVectorResultObservation& observation){
    if((state_!=MillenniumDosTitleInitializationState::dos_get_vector_zero_result_boundary
            &&state_!=MillenniumDosTitleInitializationState::dos_set_vector_zero_result_boundary
            &&state_!=MillenniumDosTitleInitializationState::dos_get_vector_four_result_boundary
            &&state_!=MillenniumDosTitleInitializationState::dos_set_vector_four_result_boundary)
        ||observation.sequence!=last_sequence_+1
        ||observation.interrupt_address!=dos_boundary_.interrupt_address
        ||observation.return_address!=dos_boundary_.return_address)
        throw std::runtime_error("Detached Millennium DOS vector-zero result");
    dos_vector_results_.push_back({observation.sequence,observation.interrupt_address,
        observation.return_address,observation.ax,observation.bx,observation.es,
        observation.flags});
    last_sequence_=observation.sequence;
    if(state_==MillenniumDosTitleInitializationState::dos_set_vector_four_result_boundary){
        effects_.insert(effects_.end(),{{0x1ab3,"AH",1},{0x1ab5,"AL",0x1b},
            {0x1ab7,"BL",0x46}});
        setup_bios_boundary_={0x1ab9,0x1abb,0x15,0xffff,0x011b,0xffff,
            static_cast<std::uint16_t>((observation.bx&0xff00U)|0x0046U),false};
        continuation_address_=0x1ab9;
        state_=MillenniumDosTitleInitializationState::bios_int15_first_result_boundary;
        return;
    }
    if(state_==MillenniumDosTitleInitializationState::dos_get_vector_four_result_boundary){
        memory_effects_.push_back({0x110d,0x10e8,
            MillenniumDosTitleInitializationEffectWidth::word,observation.bx});
        memory_effects_.push_back({0x1111,0x10ea,
            MillenniumDosTitleInitializationEffectWidth::word,observation.es});
        effects_.insert(effects_.end(),{{0x1115,"DS",child_code_segment_},
            {0x1117,"AX",0x2504},{0x111a,"DX",0x1124}});
        dos_boundary_={0x111d,0x111f,0x21,0x25,0xffff,0x2504,
            observation.bx,child_code_segment_,0x1124,false};
        continuation_address_=0x111d;
        state_=MillenniumDosTitleInitializationState::dos_set_vector_four_result_boundary;
        return;
    }
    if(state_==MillenniumDosTitleInitializationState::dos_set_vector_zero_result_boundary){
        effects_.push_back({0x1108,"AX",0x3504});
        dos_boundary_={0x110b,0x110d,0x21,0x35,0xffff,0x3504,
            observation.bx,observation.es,0,false};
        continuation_address_=0x110b;
        state_=MillenniumDosTitleInitializationState::dos_get_vector_four_result_boundary;
        return;
    }
    memory_effects_.push_back({0x10f6,0x10e4,
        MillenniumDosTitleInitializationEffectWidth::word,observation.bx});
    memory_effects_.push_back({0x10fa,0x10e6,
        MillenniumDosTitleInitializationEffectWidth::word,observation.es});
    effects_.insert(effects_.end(),{{0x10fe,"DS",child_code_segment_},
        {0x1100,"AX",0x2500},{0x1103,"DX",0x1124}});
    dos_boundary_={0x1106,0x1108,0x21,0x25,0xffff,0x2500,
        observation.bx,child_code_segment_,0x1124,false};
    continuation_address_=0x1106;
    state_=MillenniumDosTitleInitializationState::dos_set_vector_zero_result_boundary;
}

void MillenniumDosTitleInitializationSession::observe_setup_bios_result(
    const MillenniumDosTitleSetupBiosResultObservation& observation){
    if((state_!=MillenniumDosTitleInitializationState::bios_int15_first_result_boundary
            &&state_!=MillenniumDosTitleInitializationState::bios_int15_second_result_boundary)
        ||observation.sequence!=last_sequence_+1
        ||observation.interrupt_address!=setup_bios_boundary_.interrupt_address
        ||observation.return_address!=setup_bios_boundary_.return_address)
        throw std::runtime_error("Detached Millennium DOS setup BIOS result");
    setup_bios_results_.push_back(observation);
    setup_bios_boundary_.result_observed=true;
    last_sequence_=observation.sequence;
    if(state_==MillenniumDosTitleInitializationState::bios_int15_second_result_boundary){
        continuation_address_=0x1bf2;
        state_=MillenniumDosTitleInitializationState::post_library_next_setup_call_boundary;
        return;
    }
    effects_.insert(effects_.end(),{{0x1abb,"AH",1},{0x1abd,"AL",0x1c},
        {0x1abf,"BL",0x46}});
    setup_bios_boundary_={0x1ac1,0x1ac3,0x15,0xffff,0x011c,0xffff,
        static_cast<std::uint16_t>((observation.bx&0xff00U)|0x0046U),false};
    continuation_address_=0x1ac1;
    state_=MillenniumDosTitleInitializationState::bios_int15_second_result_boundary;
}

void MillenniumDosTitleInitializationSession::execute_eon_setup_no_cassette_policy(
    const std::uint64_t sequence,
    const MillenniumDosTitleInt15EonNoCassetteResult& policy,
    const MillenniumDosTitleVirtualDosVectorPolicyEonCheckpoint& vectors) {
    if (state_ == MillenniumDosTitleInitializationState::private_interrupt_result_boundary
        && sequence > last_sequence_
        && boundary_.interrupt == 0x91 && !boundary_.result_observed
        && vectors.title_segment == child_code_segment_
        && vectors.completed_call_count == 4
        && vectors.exact_handler_loaded_and_hash_bound
        && vectors.vector0_set_applied && vectors.vector4_set_applied
        && vectors.ah25_preserves_bx_eon_contract
        && vectors.next_boundary
        && vectors.next_boundary->instruction_address == 0x1ab9
        && vectors.next_boundary->ax == 0x011b
        && vectors.next_boundary->bx == 0x1146
        && !vectors.bios_result_supplied) {
        setup_bios_boundary_ = {0x1ab9,0x1abb,0x15,0xffff,0x011b,
            0xffff,0x1146,false};
        continuation_address_ = 0x1ab9;
        state_ = MillenniumDosTitleInitializationState::bios_int15_first_result_boundary;
    }
    if (state_ != MillenniumDosTitleInitializationState::bios_int15_first_result_boundary)
        throw std::runtime_error("Eon no-cassette INT $15 policy is detached from the first request state (state="
            + std::to_string(static_cast<unsigned>(state_)) + ", sequence="
            + std::to_string(last_sequence_) + ", continuation="
            + std::to_string(continuation_address_) + ")");
    if (sequence <= last_sequence_)
        throw std::runtime_error("Eon no-cassette INT $15 policy sequence is detached");
    if (continuation_address_ != 0x1ab9
        || setup_bios_boundary_.interrupt_address != 0x1ab9
        || setup_bios_boundary_.return_address != 0x1abb
        || setup_bios_boundary_.ax_known_value != 0x011b)
        throw std::runtime_error("Eon no-cassette INT $15 policy request boundary is detached");
    if (policy.provenance
            != MillenniumDosTitleInt15EonProvenance::eon_absent_cassette_policy
        || !policy.accepted || policy.first_request_ax != 0x011b
        || policy.first_request_bx != 0x1146
        || policy.first_result_ax != 0x8600
        || policy.first_result_ax_known_mask != 0xff00
        || policy.first_result_flags_value != 1
        || policy.first_result_flags_known_mask != 1
        || policy.second_request_ax != 0x011c
        || policy.second_request_bx != 0x1146
        || policy.second_result_ax != 0x8600
        || policy.second_result_ax_known_mask != 0xff00
        || policy.second_result_flags_value != 1
        || policy.second_result_flags_known_mask != 1
        || policy.eon_result_bx != 0x1146
        || policy.eon_result_bx_known_mask != 0xffff
        || policy.returned_ip != 0x1bf2 || policy.stop_before_call != 0x1bf2) {
        throw std::runtime_error("Eon no-cassette INT $15 policy result is invalid");
    }
    eon_setup_bios_policy_results_.push_back(policy);
    effects_.insert(effects_.end(), {{0x1abb,"AH",1},{0x1abd,"AL",0x1c},
        {0x1abf,"BL",0x46},{0x1ac3,"RET.IP",0x1bf2}});
    setup_bios_boundary_.result_observed = false;
    last_sequence_ = sequence;
    continuation_address_ = 0x1bf2;
    state_ = MillenniumDosTitleInitializationState::post_library_next_setup_call_boundary;
}

void MillenniumDosTitleInitializationSession::execute_next_setup(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target){
    if(state_!=MillenniumDosTitleInitializationState::post_library_next_setup_call_boundary
        ||sequence!=last_sequence_+1||call_address!=0x1bf2||call_target!=0x11a7
        ||continuation_address_!=call_address)
        throw std::runtime_error("Detached Millennium DOS next setup call");
    memory_effects_.push_back({0x11a7,0x118d,
        MillenniumDosTitleInitializationEffectWidth::byte,0});
    memory_effects_.push_back({0x11cd,0x1181,
        MillenniumDosTitleInitializationEffectWidth::word,0});
    memory_effects_.push_back({0x11d1,0x1183,
        MillenniumDosTitleInitializationEffectWidth::word,0x0444});
    memory_effects_.push_back({0x11d1,0x1185,
        MillenniumDosTitleInitializationEffectWidth::word,0x1178});
    effects_.insert(effects_.end(),{{0x11ac,"AX",0},{0x11af,"SI",0x1179},
        {0x11c5,"DS",child_code_segment_},{0x11c7,"ES",child_code_segment_},
        {0x11c9,"FLAGS.DF",0},{0x11ca,"DI",0x1181},{0x11ce,"CX",2}});
    last_sequence_=sequence;
    continuation_address_=0x1bf5;
    state_=MillenniumDosTitleInitializationState::post_library_followup_call_boundary;
}

void MillenniumDosTitleInitializationSession::execute_followup_setup(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target){
    if(state_!=MillenniumDosTitleInitializationState::post_library_followup_call_boundary
        ||sequence!=last_sequence_+1||call_address!=0x1bf5||call_target!=0x114e
        ||continuation_address_!=call_address)
        throw std::runtime_error("Detached Millennium DOS followup setup call");
    effects_.insert(effects_.end(),{{0x1152,"DS",child_code_segment_},
        {0x1154,"ES",child_code_segment_},{0x1156,"DI",0x10dc},
        {0x1159,"DS",0},{0x1159,"SI",0x0070}});
    far_read_boundary_={0x115d,0,0x0070,2,child_code_segment_,0x10dc};
    last_sequence_=sequence;
    continuation_address_=0x115d;
    state_=MillenniumDosTitleInitializationState::timer_vector_far_read_boundary;
}

void MillenniumDosTitleInitializationSession::execute_eon_timer_vector_policy(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> titles_executable,
    NativeRuntimeMemory& memory) {
    constexpr std::string_view title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view timer_sha =
        "4823038dbdaa1fa5db9792968882757807766e982dcccb2757c5c58290e7211e";
    constexpr std::string_view callback_sha =
        "ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e";
    constexpr std::size_t load_bias = 0x100;
    constexpr std::size_t timer_offset = 0x11d8 - load_bias;
    constexpr std::size_t timer_size = 106;
    constexpr std::size_t callback_offset = 0x1178 - load_bias;
    const auto admitted_image = titles_executable.size() == 7022
        && to_hex(sha256(titles_executable)) == title_sha
        && to_hex(sha256(titles_executable.subspan(timer_offset, timer_size)))
            == timer_sha
        && to_hex(sha256(titles_executable.subspan(callback_offset, 1)))
            == callback_sha;
    const auto read_word = [&](const std::uint16_t segment,
        const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto low = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment, offset});
        const auto high = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            segment, static_cast<std::uint16_t>(offset + 1U)});
        if (!low || !high) return std::nullopt;
        return static_cast<std::uint16_t>(*low
            | (static_cast<std::uint16_t>(*high) << 8U));
    };
    const auto handler_counter = read_word(child_code_segment_, 0x1181);
    const auto handler_threshold = read_word(child_code_segment_, 0x1183);
    const auto handler_callback = read_word(child_code_segment_, 0x1185);
    if (!admitted_image || eon_timer_vector_policy_applied_
        || state_ != MillenniumDosTitleInitializationState::timer_vector_far_read_boundary
        || continuation_address_ != 0x115d || sequence != last_sequence_ + 1U
        || child_code_segment_ == 0
        || far_read_boundary_.instruction_address != 0x115d
        || far_read_boundary_.source_segment != 0
        || far_read_boundary_.source_offset != 0x0070
        || far_read_boundary_.word_count != 2
        || far_read_boundary_.destination_segment != child_code_segment_
        || far_read_boundary_.destination_offset != 0x10dc
        || handler_counter != 0 || handler_threshold != 0x0444
        || handler_callback != 0x1178) {
        throw std::runtime_error(
            "Eon timer-vector policy requires the exact admitted title at its owned $115d boundary");
    }
    for (std::size_t index = 0; index < timer_size; ++index) {
        const auto address = static_cast<std::uint16_t>(0x11d8U + index);
        if (memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, address})
            != titles_executable[address - load_bias]) {
            throw std::runtime_error(
                "Eon timer-vector policy requires the exact loaded timer handler bytes");
        }
    }
    if (memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            child_code_segment_, 0x1178})
        != titles_executable[callback_offset]) {
        throw std::runtime_error(
            "Eon timer-vector policy requires the exact loaded RET callback byte");
    }
    for (const auto offset : {std::uint16_t{0x0070}, std::uint16_t{0x0071},
             std::uint16_t{0x0072}, std::uint16_t{0x0073}}) {
        if (memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                std::uint16_t{0}, offset})) {
            throw std::runtime_error(
                "Eon timer-vector policy requires uninitialized IVT $70 cells");
        }
    }
    for (const auto offset : {std::uint16_t{0x10dc}, std::uint16_t{0x10dd},
             std::uint16_t{0x10de}, std::uint16_t{0x10df}}) {
        const auto expected = titles_executable[offset - load_bias];
        if (memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, offset}) != expected) {
            throw std::runtime_error(
                "Eon timer-vector policy requires pristine hash-bound saved-vector bytes");
        }
    }

    // Reuse the instruction-derived stores on a private session copy, then
    // remove the observation record: zero is Eon's declared virtual prior
    // handler policy, not an observed DOS vector value.
    auto next = *this;
    const auto prior_effect_count = next.memory_effects_.size();
    next.observe_far_words({sequence, 0x115d, 0, 0x0070, 0, 0});
    if (next.state_ != MillenniumDosTitleInitializationState::post_vector_hook_call_boundary
        || next.continuation_address_ != 0x1bf8
        || next.far_word_observations_.empty()) {
        throw std::runtime_error("Eon timer-vector policy did not reach the local hook call");
    }
    next.far_word_observations_.pop_back();
    next.eon_timer_vector_policy_applied_ = true;

    NativeRuntimeEffectBatch batch;
    batch.id = "millennium-dos-title-timer-vector-eon-"
        + std::to_string(sequence);
    batch.fully_admitted = true;
    for (std::size_t index = prior_effect_count;
         index < next.memory_effects_.size(); ++index) {
        const auto& effect = next.memory_effects_[index];
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::dos_segmented,
                effect.explicit_segment ? effect.segment : child_code_segment_,
                effect.offset},
            effect.width == MillenniumDosTitleInitializationEffectWidth::byte
                ? MemoryTransferElementWidth::byte
                : MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, effect.value});
    }
    auto next_memory = memory;
    const auto applied = next_memory.apply(batch);
    if (!applied.accepted)
        throw std::runtime_error("Eon timer-vector policy memory transaction failed: "
            + applied.error);
    *this = std::move(next);
    memory = std::move(next_memory);
}

void MillenniumDosTitleInitializationSession::execute_eon_keyboard_vector_policy(
    const std::uint64_t sequence,
    const std::span<const std::uint8_t> titles_executable,
    NativeRuntimeMemory& memory) {
    constexpr std::string_view title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::string_view keyboard_sha =
        "ddffb23923176ab10e635128aa0f8e876c71df299689c77d9d28e0a5807e563d";
    constexpr std::string_view vector_suffix_sha =
        "5f72f7b8f67574d774c5ba8e480cd8257accfab90651d94836d356edbe738861";
    constexpr std::size_t load_bias = 0x100;
    constexpr std::size_t keyboard_offset = 0x126a - load_bias;
    constexpr std::size_t keyboard_size = 52;
    constexpr std::size_t suffix_offset = 0x12ad - load_bias;
    constexpr std::size_t suffix_size = 19;
    const auto admitted_image = titles_executable.size() == 7022
        && to_hex(sha256(titles_executable)) == title_sha
        && to_hex(sha256(titles_executable.subspan(keyboard_offset, keyboard_size)))
            == keyboard_sha
        && to_hex(sha256(titles_executable.subspan(suffix_offset, suffix_size)))
            == vector_suffix_sha;
    if (!admitted_image || eon_keyboard_vector_policy_applied_
        || state_ != MillenniumDosTitleInitializationState::video_vector_far_read_boundary
        || continuation_address_ != 0x12ad || sequence != last_sequence_ + 1U
        || child_code_segment_ == 0
        || far_read_boundary_.instruction_address != 0x12ad
        || far_read_boundary_.source_segment != 0
        || far_read_boundary_.source_offset != 0x0024
        || far_read_boundary_.word_count != 2
        || far_read_boundary_.destination_segment != child_code_segment_
        || far_read_boundary_.destination_offset != 0x1266) {
        throw std::runtime_error(
            "Eon keyboard-vector policy requires the exact admitted title at its owned $12ad boundary");
    }
    for (std::size_t index = 0; index < keyboard_size; ++index) {
        const auto address = static_cast<std::uint16_t>(0x126aU + index);
        if (memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, address})
            != titles_executable[address - load_bias]) {
            throw std::runtime_error(
                "Eon keyboard-vector policy requires the exact loaded INT 9 handler bytes");
        }
    }
    for (const auto offset : {std::uint16_t{0x0024}, std::uint16_t{0x0025},
             std::uint16_t{0x0026}, std::uint16_t{0x0027}}) {
        if (memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                std::uint16_t{0}, offset})) {
            throw std::runtime_error(
                "Eon keyboard-vector policy requires uninitialized IVT $09 cells");
        }
    }
    for (const auto offset : {std::uint16_t{0x1266}, std::uint16_t{0x1267},
             std::uint16_t{0x1268}, std::uint16_t{0x1269}}) {
        if (memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                child_code_segment_, offset})
            != titles_executable[offset - load_bias]) {
            throw std::runtime_error(
                "Eon keyboard-vector policy requires pristine hash-bound saved-vector bytes");
        }
    }

    auto next = *this;
    const auto prior_effect_count = next.memory_effects_.size();
    next.observe_far_words({sequence, 0x12ad, 0, 0x0024, 0, 0});
    if (next.state_ != MillenniumDosTitleInitializationState::post_video_hook_mode_call_boundary
        || (next.continuation_address_ != 0x1c07
            && next.continuation_address_ != 0x1c02)
        || next.far_word_observations_.empty()) {
        throw std::runtime_error("Eon keyboard-vector policy did not install the local INT 9 handler");
    }
    next.far_word_observations_.pop_back();
    next.eon_keyboard_vector_policy_applied_ = true;
    const auto mode_call = next.checkpoint();
    const bool mode_one_call = mode_call.continuation_address == 0x1c07;
    next.execute_post_video_mode_call(mode_call.last_sequence + 1,
        mode_one_call ? 0x1c07 : 0x1c02,
        mode_one_call ? 0x1ac6 : 0x1ada);

    NativeRuntimeEffectBatch batch;
    batch.id = "millennium-dos-title-keyboard-vector-eon-"
        + std::to_string(sequence);
    batch.fully_admitted = true;
    for (std::size_t index = prior_effect_count;
         index < next.memory_effects_.size(); ++index) {
        const auto& effect = next.memory_effects_[index];
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::dos_segmented,
                effect.explicit_segment ? effect.segment : child_code_segment_,
                effect.offset},
            effect.width == MillenniumDosTitleInitializationEffectWidth::byte
                ? MemoryTransferElementWidth::byte
                : MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, effect.value});
    }
    auto next_memory = memory;
    const auto applied = next_memory.apply(batch);
    if (!applied.accepted)
        throw std::runtime_error("Eon keyboard-vector policy memory transaction failed: "
            + applied.error);
    *this = std::move(next);
    memory = std::move(next_memory);
}

void MillenniumDosTitleInitializationSession::observe_far_words(
    const MillenniumDosTitleFarWordsObservation& observation){
    if(descriptor_loop_owned_&&!descriptor_loop_driving_)
        throw std::runtime_error("Owned descriptor loop requires hash-bound library drive");
    const auto boundary_state=state_;
    if((boundary_state!=MillenniumDosTitleInitializationState::timer_vector_far_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::video_vector_far_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::graphics_descriptor_far_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_far_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_next_loop_far_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_far_read_boundary)
        ||observation.sequence!=last_sequence_+1
        ||observation.instruction_address!=far_read_boundary_.instruction_address
        ||observation.source_segment!=far_read_boundary_.source_segment
        ||observation.source_offset!=far_read_boundary_.source_offset)
        throw std::runtime_error("Detached Millennium DOS vector far words");
    std::uint16_t descriptor_destination_segment=0;
    const bool descriptor_read=
        boundary_state==MillenniumDosTitleInitializationState::graphics_descriptor_far_read_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_far_read_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_next_loop_far_read_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_second_loop_far_read_boundary;
    if(descriptor_read){
        const auto expected_first=admitted_loop_pair_?admitted_loop_pair_->first:static_cast<std::uint16_t>(
            boundary_state==MillenniumDosTitleInitializationState::graphics_descriptor_far_read_boundary
                ?0x0006:boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_far_read_boundary
                    ?0x2941:0x2a16);
        const auto expected_second=admitted_loop_pair_?admitted_loop_pair_->second:std::uint16_t{0};
        if(observation.first_word!=expected_first
            ||observation.second_word!=expected_second)
            throw std::runtime_error("Contradictory Millennium DOS TITLE.LIB descriptor words");
        for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it)
            if(!it->explicit_segment&&it->offset==0x0e48
                &&it->width==MillenniumDosTitleInitializationEffectWidth::word){
                descriptor_destination_segment=it->value;break;
            }
        if(descriptor_destination_segment==0)
            descriptor_destination_segment=eon_descriptor_destination_segment_.value_or(0);
        if(descriptor_destination_segment==0)
            throw std::runtime_error("Missing Millennium DOS descriptor destination");
    }
    far_word_observations_.push_back(observation);
    if(descriptor_read){
        const auto destination_segment=descriptor_destination_segment;
        const auto normalized_offset=static_cast<std::uint16_t>(observation.first_word&0x000fU);
        const auto shifted_segment=static_cast<std::uint16_t>(
            (observation.second_word&0x00ffU)<<12U);
        const auto normalized_segment=static_cast<std::uint16_t>(destination_segment
            +shifted_segment+(observation.first_word>>4U));
        memory_effects_.push_back({0x13c0,0x138c,
            MillenniumDosTitleInitializationEffectWidth::word,normalized_offset});
        memory_effects_.push_back({0x13c3,0x138e,
            MillenniumDosTitleInitializationEffectWidth::word,normalized_segment});
        effects_.insert(effects_.end(),{{0x13ab,"BX",observation.first_word},
            {0x13ad,"AX",observation.second_word},
            {0x13ae,"AH",static_cast<std::uint16_t>(observation.second_word&0x00ffU)},
            {0x13b0,"AL",0},{0x13b2,"CX",4},{0x13b5,"AX",shifted_segment},
            {0x13b7,"DX",static_cast<std::uint16_t>(destination_segment+shifted_segment)},
            {0x13b9,"CX",observation.first_word},{0x013c,"AX",observation.first_word},
            {0x0141,"AX",static_cast<std::uint16_t>(observation.first_word>>4U)},
            {0x0149,"DX",normalized_segment},{0x13c4,"DS",child_code_segment_},
            {0x13c6,"SI",normalized_offset},{0x13c6,"DS",normalized_segment},
            {0x13cb,"BX",normalized_offset}});
        far_read_boundary_={0x13cd,normalized_segment,
            static_cast<std::uint16_t>(normalized_offset+0x0018),1,
            child_code_segment_,0x1359};
        last_sequence_=observation.sequence;
        continuation_address_=0x13cd;
        state_=admitted_loop_pair_
            ?MillenniumDosTitleInitializationState::post_descriptor_first_loop_record_word_read_boundary
            :boundary_state==MillenniumDosTitleInitializationState::graphics_descriptor_far_read_boundary
            ?MillenniumDosTitleInitializationState::graphics_record_word_read_boundary
            :boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_far_read_boundary
                ?MillenniumDosTitleInitializationState::post_descriptor_first_loop_record_word_read_boundary
                :boundary_state==MillenniumDosTitleInitializationState::post_descriptor_next_loop_far_read_boundary
                    ?MillenniumDosTitleInitializationState::post_descriptor_next_loop_record_word_read_boundary
                    :MillenniumDosTitleInitializationState::post_descriptor_second_loop_record_word_read_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::video_vector_far_read_boundary){
        memory_effects_.push_back({0x12ad,0x1266,
            MillenniumDosTitleInitializationEffectWidth::word,observation.first_word});
        memory_effects_.push_back({0x12ae,0x1268,
            MillenniumDosTitleInitializationEffectWidth::word,observation.second_word});
        memory_effects_.push_back({0x12b9,0x0024,
            MillenniumDosTitleInitializationEffectWidth::word,0x126a,0,true});
        memory_effects_.push_back({0x12bc,0x0026,
            MillenniumDosTitleInitializationEffectWidth::word,child_code_segment_,0,true});
        effects_.insert(effects_.end(),{{0x12af,"ES",0},{0x12b1,"DS",child_code_segment_},
            {0x12b3,"DI",0x0024},{0x12b6,"AX",0x126a},
            {0x12ba,"AX",child_code_segment_},{0x12bd,"ES",child_code_segment_}});
        last_sequence_=observation.sequence;
        continuation_address_=selected_mode_==1?0x1c07:0x1c02;
        state_=MillenniumDosTitleInitializationState::post_video_hook_mode_call_boundary;
        return;
    }
    memory_effects_.push_back({0x115d,0x10dc,
        MillenniumDosTitleInitializationEffectWidth::word,observation.first_word});
    memory_effects_.push_back({0x115e,0x10de,
        MillenniumDosTitleInitializationEffectWidth::word,observation.second_word});
    memory_effects_.push_back({0x1168,0x0070,
        MillenniumDosTitleInitializationEffectWidth::word,0x11d8,0,true});
    memory_effects_.push_back({0x116b,0x0072,
        MillenniumDosTitleInitializationEffectWidth::word,child_code_segment_,0,true});
    memory_effects_.push_back({0x1170,0x112c,
        MillenniumDosTitleInitializationEffectWidth::byte,1});
    effects_.insert(effects_.end(),{{0x115f,"DS",child_code_segment_},
        {0x1161,"ES",0},{0x1161,"DI",0x0070},{0x1165,"AX",0x11d8},
        {0x1169,"AX",child_code_segment_},{0x116c,"ES",child_code_segment_},
        {0x116e,"AL",1}});
    last_sequence_=observation.sequence;
    continuation_address_=0x1bf8;
    state_=MillenniumDosTitleInitializationState::post_vector_hook_call_boundary;
}

void MillenniumDosTitleInitializationSession::consume_next_descriptor_mode_two_header(
    const std::uint64_t sequence,const std::span<const std::uint8_t> library){
    if(descriptor_loop_iteration_!=2||second_descriptor_payload_
        ||state_!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_byte_boundary
        ||continuation_address_!=0x1647||far_byte_boundary_.instruction_address!=0x1647
        ||far_byte_boundary_.source_segment!=0x32a1
        ||far_byte_boundary_.source_offset!=0x0006||title_library_segment_!=0x3000
        ||last_sequence_==std::numeric_limits<std::uint64_t>::max()
        ||sequence!=last_sequence_+1||sequence>std::numeric_limits<std::uint64_t>::max()-2
        ||library.size()!=18907||to_hex(sha256(library))
            !="6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678")
        throw std::runtime_error("Detached Millennium DOS canonical mode-two header");
    auto next=*this;
    next.observe_far_byte({sequence,0x1647,0x32a1,0x0006,library[0x2a16]});
    next.observe_far_byte({sequence+1,0x1653,0x32a1,0x0007,library[0x2a17]});
    const auto word=static_cast<std::uint16_t>(library[0x2a30]
        |static_cast<std::uint16_t>(library[0x2a31])<<8U);
    next.observe_far_word({sequence+2,0x1657,0x32a1,0x0020,word});
    if(latest_local_word(next.memory_effects_,0x14df)!=0x00d8
        ||latest_local_word(next.memory_effects_,0x14e1)!=0x32a1
        ||next.continuation_address_!=0x16b3)
        throw std::runtime_error("Unproven Millennium DOS canonical lookup mapping");
    *this=std::move(next);
}

void MillenniumDosTitleInitializationSession::consume_next_descriptor_pair(
    const std::uint64_t sequence,const std::span<const std::uint8_t> title_library){
    if(state_!=MillenniumDosTitleInitializationState::post_descriptor_next_loop_far_read_boundary
        ||sequence!=last_sequence_+1||title_library.size()!=18907
        ||to_hex(sha256(title_library))
            !="6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678"
        ||title_library_segment_==0)
        throw std::runtime_error("Detached Millennium DOS automatic descriptor pair");
    const auto source_physical=static_cast<std::uint32_t>(far_read_boundary_.source_segment)*16U
        +far_read_boundary_.source_offset;
    const auto base_physical=static_cast<std::uint32_t>(title_library_segment_)*16U;
    if(source_physical<base_physical)
        throw std::runtime_error("Millennium DOS descriptor precedes TITLE.LIB base");
    const auto file_offset=source_physical-base_physical;
    if(file_offset!=0x482bU||file_offset+4U>title_library.size())
        throw std::runtime_error("Unproven Millennium DOS TITLE.LIB descriptor alias");
    const auto word=[&](const std::size_t offset){return static_cast<std::uint16_t>(
        title_library[offset]|static_cast<std::uint16_t>(title_library[offset+1])<<8U);};
    // The normalized pair points to $32a1:$0006, physical TITLE.LIB+$2a16.
    // Admit its complete fixed header before performing either the pair or
    // header mutation so a changed leaf cannot leave a partial transition.
    constexpr std::size_t record_offset=0x2a16;
    if(record_offset+0x1eU>title_library.size()
        ||word(record_offset+0x18)!=0x0010
        ||word(record_offset+0x16)!=0x0017
        ||word(record_offset+0x14)!=0x0000
        ||title_library[record_offset+1]!=0x02
        ||title_library[record_offset+4]!=0x02
        ||title_library[record_offset+5]!=0x00
        ||title_library[record_offset+6]!=0x01
        ||title_library[record_offset+0x1c]!=0x00
        ||title_library[record_offset+0x1d]!=0x10)
        throw std::runtime_error("Contradictory Millennium DOS next descriptor header");
    const auto output_offset=latest_local_word(memory_effects_,0x010c);
    const auto output_segment=latest_local_word(memory_effects_,0x010e);
    if(!output_offset||!output_segment)
        throw std::runtime_error("Missing Millennium DOS next descriptor output pointer");
    observe_far_words({sequence,0x13aa,far_read_boundary_.source_segment,
        far_read_boundary_.source_offset,word(file_offset),word(file_offset+2)});
    if(state_!=MillenniumDosTitleInitializationState::post_descriptor_next_loop_record_word_read_boundary)
        throw std::runtime_error("Detached Millennium DOS next descriptor header continuation");
    memory_effects_.insert(memory_effects_.end(),{
        {0x13d3,0x1357,MillenniumDosTitleInitializationEffectWidth::word,0x0017},
        {0x13d8,0x1359,MillenniumDosTitleInitializationEffectWidth::word,0x0010},
        {0x13de,0x133b,MillenniumDosTitleInitializationEffectWidth::word,0x0170},
        {0x13e5,0x138a,MillenniumDosTitleInitializationEffectWidth::word,0x0170},
        {0x13ee,0x1389,MillenniumDosTitleInitializationEffectWidth::byte,0x03},
        {0x13f5,0x1388,MillenniumDosTitleInitializationEffectWidth::byte,0x02}});
    effects_.insert(effects_.end(),{{0x13cd,"AX",0x0010},{0x13d0,"CX",0x0017},
        {0x13dc,"AX",0x0170},{0x13e2,"AX",0x0170},
        {0x13e9,"AL",0x02},{0x13ec,"AL",0x03},{0x13f2,"AL",0x02},
        {0x1407,"DI",*output_offset},{0x1407,"ES",*output_segment},
        {0x140c,"AH",0},{0x140e,"SI",0x0022},{0x140e,"DS",0x32a1},
        {0x1417,"CL",0}});
    memory_effects_.push_back({0x141c,*output_offset,
        MillenniumDosTitleInitializationEffectWidth::byte,0,*output_segment,true});
    effects_.insert(effects_.end(),{{0x1419,"AL",0},{0x141a,"CH",0},
        {0x141c,"DI",static_cast<std::uint16_t>(*output_offset+1)},
        {0x141d,"DX",0x0170},{0x1422,"BX",0x000b},{0x1425,"DX",0x016f}});
    descriptor_lookup_base_=0x000b;
    descriptor_output_offset_=*output_offset;
    descriptor_output_segment_=*output_segment;
    memory_effects_.insert(memory_effects_.end(),{
        {0x1484,static_cast<std::uint16_t>(*output_offset+1),
            MillenniumDosTitleInitializationEffectWidth::byte,0,*output_segment,true},
        {0x1484,static_cast<std::uint16_t>(*output_offset+2),
            MillenniumDosTitleInitializationEffectWidth::byte,1,*output_segment,true}});
    effects_.insert(effects_.end(),{{0x1428,"AL",0x10},{0x1429,"AL",0x10},
        {0x142b,"CL",4},{0x1430,"AL",0},{0x1432,"SI",0x0023},
        {0x1470,"AL",0},{0x1472,"AL",0},{0x1482,"CH",0},
        {0x1485,"DI",static_cast<std::uint16_t>(*output_offset+2)},
        {0x1485,"DX",0x016e},{0x1428,"AL",0x10},{0x1429,"AL",1},
        {0x142b,"CL",0},{0x1433,"SI",0x0024},{0x1470,"AL",1},
        {0x1472,"AL",1},{0x1482,"CH",1},
        {0x1485,"DI",static_cast<std::uint16_t>(*output_offset+3)},
        {0x1485,"DX",0x016d}});
    far_byte_boundary_={0x1428,0x32a1,0x0024,
        static_cast<std::uint16_t>(*output_offset+3)};
    continuation_address_=0x1428;
    state_=MillenniumDosTitleInitializationState::post_descriptor_next_loop_stream_byte_boundary;
}

void MillenniumDosTitleInitializationSession::execute_video_hook_setup(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target){
    if(state_!=MillenniumDosTitleInitializationState::post_vector_hook_call_boundary
        ||sequence!=last_sequence_+1||call_address!=0x1bf8||call_target!=0x12a0
        ||continuation_address_!=call_address)
        throw std::runtime_error("Detached Millennium DOS video-hook setup");
    effects_.insert(effects_.end(),{{0x12a0,"FLAGS.DF",0},
        {0x12a1,"ES",child_code_segment_},{0x12a3,"DI",0x1266},
        {0x12a6,"AX",0},{0x12a8,"DS",0},{0x12aa,"SI",0x0024}});
    far_read_boundary_={0x12ad,0,0x0024,2,child_code_segment_,0x1266};
    last_sequence_=sequence;
    continuation_address_=0x12ad;
    state_=MillenniumDosTitleInitializationState::video_vector_far_read_boundary;
}

void MillenniumDosTitleInitializationSession::observe_far_word(
    const MillenniumDosTitleFarWordObservation& observation){
    if(descriptor_loop_owned_&&!descriptor_loop_driving_)
        throw std::runtime_error("Owned descriptor loop requires hash-bound library drive");
    const auto boundary_state=state_;
    if((boundary_state!=MillenniumDosTitleInitializationState::graphics_record_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::graphics_record_second_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::graphics_record_third_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_record_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_third_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_record_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_second_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_second_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_third_word_read_boundary)
        ||observation.sequence!=last_sequence_+1
        ||observation.instruction_address!=far_read_boundary_.instruction_address
        ||observation.source_segment!=far_read_boundary_.source_segment
        ||observation.source_offset!=far_read_boundary_.source_offset
        ||(boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_record_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_third_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_record_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_word_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_second_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_second_escape_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_word_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_third_word_read_boundary
            &&observation.word!=(boundary_state==MillenniumDosTitleInitializationState::graphics_record_word_read_boundary?0x0140
                :boundary_state==MillenniumDosTitleInitializationState::graphics_record_second_word_read_boundary?0x00c8:0x0000)))
        throw std::runtime_error("Detached Millennium DOS record word");
    far_single_word_observations_.push_back(observation);
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_word_boundary){
        if(selected_mode_!=4||far_byte_observations_.size()<2
            ||far_byte_observations_[far_byte_observations_.size()-2].instruction_address!=0x14f0
            ||far_byte_observations_.back().instruction_address!=0x14fc
            ||observation.source_offset<0x1a){
            far_single_word_observations_.pop_back();
            throw std::runtime_error("Missing mode-four descriptor header context");
        }
        const auto header_flag=far_byte_observations_[far_byte_observations_.size()-2].byte;
        const auto header_count=static_cast<std::uint16_t>(far_byte_observations_.back().byte+1U);
        const auto palette=(header_flag&1U)!=0?0x0300U:0U;
        const auto record_offset=static_cast<std::uint32_t>(observation.source_offset-0x1aU);
        const auto delta=static_cast<std::uint32_t>(observation.word)+0x1cU+palette+header_count;
        const auto raw_offset=record_offset+delta;
        if(raw_offset>0xffffU||static_cast<std::uint32_t>(observation.source_segment)+(raw_offset>>4U)>0xffffU){
            far_single_word_observations_.pop_back();
            throw std::runtime_error("Mode-four lookup normalization overflows DOS address");
        }
        std::uint16_t source_pointer=0,source_segment=0,destination=0,destination_segment=0,width=0,height=0;
        if(!latest_local_word(memory_effects_,0x010c)||!latest_local_word(memory_effects_,0x010e)
            ||!latest_local_word(memory_effects_,0x0110)||!latest_local_word(memory_effects_,0x0112)
            ||!latest_local_word(memory_effects_,0x1357)||!latest_local_word(memory_effects_,0x1359)){
            far_single_word_observations_.pop_back();
            throw std::runtime_error("Missing mode-four source, destination, or dimensions");
        }
        source_pointer=*latest_local_word(memory_effects_,0x010c);
        source_segment=*latest_local_word(memory_effects_,0x010e);
        destination=*latest_local_word(memory_effects_,0x0110);
        destination_segment=*latest_local_word(memory_effects_,0x0112);
        width=*latest_local_word(memory_effects_,0x1357);
        height=*latest_local_word(memory_effects_,0x1359);
        if(width==0||height==0||static_cast<std::uint32_t>(width)*height>0xffffU){
            far_single_word_observations_.pop_back();
            throw std::runtime_error("Unsupported mode-four descriptor dimensions");
        }
        const auto lookup_offset=static_cast<std::uint16_t>(raw_offset&0x0fU);
        const auto lookup_segment=static_cast<std::uint16_t>(observation.source_segment+(raw_offset>>4U));
        const auto initial_si=static_cast<std::uint16_t>(observation.source_offset-0x1aU);
        const auto first_sum=static_cast<std::uint32_t>(initial_si)+observation.word;
        const auto second_sum=first_sum+0x1cU;
        const auto third_sum=second_sum+palette;
        const auto fourth_sum=third_sum+header_count;
        effects_.insert(effects_.end(),{{0x1500,"AX",observation.word},
            {0x1503,"SI",static_cast<std::uint16_t>(first_sum)},
            {0x1506,"SI",static_cast<std::uint16_t>(second_sum)},
            {0x1509,"SI",static_cast<std::uint16_t>(third_sum)},
            {0x150b,"SI",static_cast<std::uint16_t>(fourth_sum)},
            {0x150d,"DX",observation.source_segment},{0x150f,"CX",static_cast<std::uint16_t>(fourth_sum)},
            {0x013c,"AX",static_cast<std::uint16_t>(fourth_sum)},
            {0x013e,"CX",static_cast<std::uint16_t>(fourth_sum&0x0fU)},
            {0x0141,"AX",static_cast<std::uint16_t>(fourth_sum>>1U)},
            {0x0143,"AX",static_cast<std::uint16_t>(fourth_sum>>2U)},
            {0x0145,"AX",static_cast<std::uint16_t>(fourth_sum>>3U)},
            {0x0147,"AX",static_cast<std::uint16_t>(fourth_sum>>4U)},
            {0x0149,"DX",lookup_segment},{0x014b,"IP",0x1514},
            {0x1514,"BX",0x14df},{0x1517,"CX",lookup_offset},
            {0x151a,"DX",lookup_segment},{0x151e,"SI",source_pointer},
            {0x151e,"DS",source_segment},{0x1523,"DI",destination},
            {0x1523,"ES",destination_segment},{0x1528,"BX",width},
            {0x152d,"DX",height},{0x1532,"AL",selected_mode_},
            {0x1536,"FLAGS.ZF",0},{0x153a,"IP",0x15c5}});
        memory_effects_.push_back({0x1517,0x14df,
            MillenniumDosTitleInitializationEffectWidth::word,lookup_offset});
        memory_effects_.push_back({0x151a,0x14e1,
            MillenniumDosTitleInitializationEffectWidth::word,lookup_segment});
        far_single_word_observations_.back()=observation;
        last_sequence_=observation.sequence;continuation_address_=0x15c5;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_body_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_word_boundary){
        std::uint16_t header_count=0,header_dx=0; bool found_count=false,found_dx=false;
        for(auto it=effects_.rbegin();it!=effects_.rend();++it){
            if(!found_count&&it->register_name=="CX"){header_count=it->value;found_count=true;}
            if(!found_dx&&it->register_name=="DX"){header_dx=it->value;found_dx=true;}
            if(found_count&&found_dx)break;
        }
        if(!found_count||!found_dx){far_single_word_observations_.pop_back();throw std::runtime_error("Missing Millennium DOS mode-two header context");}
        const auto source=static_cast<std::uint16_t>(observation.source_offset-0x001aU+observation.word+0x001cU+header_dx+header_count);
        const auto owned_word=[this](const std::uint16_t offset,std::uint16_t& value){
            for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it)
                if(!it->explicit_segment&&it->width==MillenniumDosTitleInitializationEffectWidth::word&&it->offset==offset){value=it->value;return true;}
            return false;
        };
        std::uint16_t source_pointer=0,source_pointer_segment=0,destination=0,destination_segment=0,width=0,height=0;
        if(!owned_word(0x010c,source_pointer)||!owned_word(0x010e,source_pointer_segment)
            ||!owned_word(0x0110,destination)||!owned_word(0x0112,destination_segment)
            ||!owned_word(0x1357,width)||!owned_word(0x1359,height)){
            far_single_word_observations_.pop_back();throw std::runtime_error("Missing Millennium DOS mode-two pointer context");
        }
        const auto rows=static_cast<std::uint16_t>(static_cast<std::uint16_t>(height+7U)>>3U);
        const auto clear_words=static_cast<std::uint16_t>(static_cast<std::uint32_t>(rows)*width);
        const auto repeated_words=static_cast<std::uint16_t>(clear_words<<1U);
        memory_effects_.push_back({0x166b,0x14df,MillenniumDosTitleInitializationEffectWidth::word,source});
        memory_effects_.push_back({0x166e,0x14e1,MillenniumDosTitleInitializationEffectWidth::word,observation.source_segment});
        memory_effects_.push_back({0x169a,0x14dd,MillenniumDosTitleInitializationEffectWidth::word,clear_words});
        for(std::uint32_t i=0;i<repeated_words;++i)
            memory_effects_.push_back({0x16a6,static_cast<std::uint16_t>(destination+i*2U),MillenniumDosTitleInitializationEffectWidth::word,0,destination_segment,true});
        effects_.insert(effects_.end(),{{0x1657,"AX",observation.word},{0x165a,"SI",source},
            {0x1664,"DX",observation.source_segment},{0x1666,"CX",source},{0x1668,"BX",0x14df},
            {0x1672,"SI",source_pointer},{0x1672,"DS",source_pointer_segment},
            {0x1677,"DI",destination},{0x1677,"ES",destination_segment},{0x167c,"BX",width},
            {0x1681,"DX",height},{0x1693,"AX",clear_words},{0x169e,"CX",clear_words},
            {0x16a0,"AX",0},{0x16a2,"CX",repeated_words},{0x16aa,"AH",0x80},{0x16ac,"CL",0},{0x16ae,"DX",height}});
        far_byte_boundary_={0x16b3,source_pointer_segment,source_pointer,0};
        last_sequence_=observation.sequence;continuation_address_=0x16b3;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_second_escape_word_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_second_escape_word_boundary){
        const auto high_path=boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_second_escape_word_boundary;
        std::uint16_t high=0,current_di=0,current_dx=0; std::uint8_t repeated=0;
        auto output_segment=second_descriptor_payload_?std::optional<std::uint16_t>(descriptor_output_segment_):decoder_output_segment(memory_effects_);
        bool found_high=false,found_di=false,found_dx=false,found_repeated=false;
        for(auto it=effects_.rbegin();it!=effects_.rend();++it){
            if(!found_high&&it->register_name=="CH"){high=it->value;found_high=true;}
            if(!found_di&&it->register_name=="DI"){current_di=it->value;found_di=true;}
            if(!found_dx&&it->register_name=="DX"){current_dx=it->value;found_dx=true;}
            if(found_high&&found_di&&found_dx)break;
        }
        for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it)
            if(output_segment&&it->explicit_segment&&it->segment==*output_segment
                &&it->width==MillenniumDosTitleInitializationEffectWidth::byte
                &&it->offset==static_cast<std::uint16_t>(current_di-1U)){
                repeated=static_cast<std::uint8_t>(it->value);found_repeated=true;break;
            }
        if(!found_high||!found_di||!found_dx||!found_repeated||!output_segment){
            far_single_word_observations_.pop_back();
            throw std::runtime_error("Missing Millennium DOS extended run context");
        }
        const auto shifted=boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_second_escape_word_boundary
            ?observation.word:static_cast<std::uint16_t>(observation.word>>4U);
        const auto encoded_count=static_cast<std::uint16_t>((high<<8U)|static_cast<std::uint8_t>(shifted));
        const auto repeat_count=static_cast<std::uint16_t>(encoded_count+2U);
        const auto remaining=static_cast<std::uint16_t>(current_dx-repeat_count);
        for(std::uint32_t i=0;i<repeat_count;++i)
            memory_effects_.push_back({0x146b,static_cast<std::uint16_t>(current_di+i),
                MillenniumDosTitleInitializationEffectWidth::byte,repeated,*output_segment,true});
        effects_.insert(effects_.end(),{{0x1459,"SI",static_cast<std::uint16_t>(observation.source_offset+1U)},
            {0x145a,"AX",shifted},{0x1460,"CL",static_cast<std::uint8_t>(shifted)},
            {0x1466,"CX",repeat_count},{0x1469,"DX",remaining},
            {0x146b,"DI",static_cast<std::uint16_t>(current_di+repeat_count)}});
        last_sequence_=observation.sequence;
        if(remaining==0){continuation_address_=0x1488;state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_record_complete;advance_encoded_record_complete();}
        else {far_byte_boundary_={0x1428,observation.source_segment,static_cast<std::uint16_t>(observation.source_offset+1U),0};continuation_address_=0x1428;state_=high_path?MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary:MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary;}
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_escape_word_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_escape_word_boundary){
        const auto high_path=boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_escape_word_boundary;
        const auto shifted=high_path?observation.word:static_cast<std::uint16_t>(observation.word>>4U);
        effects_.insert(effects_.end(),{{0x1453,"SI",static_cast<std::uint16_t>(observation.source_offset+1U)},
            {0x1454,"AX",shifted},{0x1456,"CH",static_cast<std::uint8_t>(shifted)}});
        far_read_boundary_={0x1458,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset+1U),1,child_code_segment_,0};
        last_sequence_=observation.sequence;continuation_address_=0x1458;
        state_=high_path
            ?MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_second_escape_word_boundary
            :MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_second_escape_word_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_second_loop_third_word_read_boundary){
        std::uint16_t product_low=0; bool found=false;
        for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it)
            if(!it->explicit_segment&&it->offset==0x133b){product_low=it->value;found=true;break;}
        if(!found){far_single_word_observations_.pop_back();throw std::runtime_error("Missing Millennium DOS second-loop product");}
        const auto adjusted=static_cast<std::uint16_t>(product_low-observation.word);
        memory_effects_.push_back({0x13e5,0x138a,MillenniumDosTitleInitializationEffectWidth::word,adjusted});
        effects_.push_back({0x13e2,"AX",adjusted});
        far_byte_boundary_={0x13e9,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset-0x0013U),0x1389};
        last_sequence_=observation.sequence;continuation_address_=0x13e9;
        state_=MillenniumDosTitleInitializationState::post_descriptor_second_loop_byte_read_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_escape_word_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_escape_word_boundary){
        const auto high_path=boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_escape_word_boundary;
        const auto shifted=high_path?observation.word:static_cast<std::uint16_t>(observation.word>>4U);
        const auto output=static_cast<std::uint8_t>(shifted);
        std::uint16_t current_di=0,current_dx=0; bool found_di=false,found_dx=false;
        auto output_segment=second_descriptor_payload_?std::optional<std::uint16_t>(descriptor_output_segment_):decoder_output_segment(memory_effects_);
        for(auto it=effects_.rbegin();it!=effects_.rend();++it){
            if(!found_di&&it->register_name=="DI"){current_di=it->value;found_di=true;}
            if(!found_dx&&it->register_name=="DX"){current_dx=it->value;found_dx=true;}
            if(found_di&&found_dx)break;
        }
        if(!found_di||!found_dx||!output_segment){far_single_word_observations_.pop_back();throw std::runtime_error("Missing Millennium DOS escape context");}
        const auto remaining=static_cast<std::uint16_t>(current_dx-1U);
        memory_effects_.push_back({0x1484,current_di,
            MillenniumDosTitleInitializationEffectWidth::byte,output,*output_segment,true});
        effects_.insert(effects_.end(),{{0x1438,"SI",static_cast<std::uint16_t>(observation.source_offset+1U)},
            {0x1439,"AX",shifted},{0x1482,"CH",output},{0x1485,"DI",static_cast<std::uint16_t>(current_di+1U)},
            {0x1485,"DX",remaining}});
        last_sequence_=observation.sequence;
        if(remaining==0){continuation_address_=0x1488;state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_record_complete;advance_encoded_record_complete();}
        else {far_byte_boundary_={0x1428,observation.source_segment,static_cast<std::uint16_t>(observation.source_offset+1U),0};continuation_address_=0x1428;state_=high_path?MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary:MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary;}
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_word_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_word_boundary){
        const auto high_path=boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_word_boundary;
        const auto shifted=high_path?observation.word:static_cast<std::uint16_t>(observation.word>>4U);
        const auto run=static_cast<std::uint8_t>(shifted);
        effects_.insert(effects_.end(),{{0x144b,"SI",static_cast<std::uint16_t>(observation.source_offset+1U)},
            {0x144c,"AX",shifted}});
        last_sequence_=observation.sequence;
        if(run==0xff){
            far_read_boundary_={0x1452,observation.source_segment,
                static_cast<std::uint16_t>(observation.source_offset+1U),1,child_code_segment_,0};
            continuation_address_=0x1452;
            state_=high_path
                ?MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_escape_word_boundary
                :MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_escape_word_boundary;
            return;
        }
        std::uint16_t current_di=0,current_dx=0; std::uint8_t repeated=0;
        auto output_segment=second_descriptor_payload_?std::optional<std::uint16_t>(descriptor_output_segment_):decoder_output_segment(memory_effects_);
        bool found_di=false,found_dx=false,found_repeated=false;
        for(auto it=effects_.rbegin();it!=effects_.rend();++it){
            if(!found_di&&it->register_name=="DI"){current_di=it->value;found_di=true;}
            if(!found_dx&&it->register_name=="DX"){current_dx=it->value;found_dx=true;}
            if(found_di&&found_dx)break;
        }
        for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it){
            if(it->explicit_segment
                &&it->width==MillenniumDosTitleInitializationEffectWidth::byte
                &&it->offset==static_cast<std::uint16_t>(current_di-1U)){
                output_segment=it->segment;
                repeated=static_cast<std::uint8_t>(it->value);found_repeated=true;break;
            }
        }
        if(!found_di||!found_dx||!found_repeated||!output_segment){
            far_single_word_observations_.pop_back();
            throw std::runtime_error(!found_di ? "Missing Millennium DOS run DI"
                : !found_dx ? "Missing Millennium DOS run DX"
                : !found_repeated ? "Missing Millennium DOS run prior byte"
                : "Missing Millennium DOS run output segment");
        }
        const auto repeat_count=static_cast<std::uint16_t>(run+2U);
        const auto remaining=static_cast<std::uint16_t>(current_dx-repeat_count);
        for(std::uint16_t i=0;i<repeat_count;++i)
            memory_effects_.push_back({0x146b,static_cast<std::uint16_t>(current_di+i),
                MillenniumDosTitleInitializationEffectWidth::byte,repeated,*output_segment,true});
        effects_.insert(effects_.end(),{{0x145e,"CH",0},{0x1460,"CL",run},
            {0x1466,"CX",repeat_count},{0x1469,"DX",remaining},
            {0x146b,"DI",static_cast<std::uint16_t>(current_di+repeat_count)}});
        if(remaining==0){continuation_address_=0x1488;state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_record_complete;advance_encoded_record_complete();}
        else {far_byte_boundary_={0x1428,observation.source_segment,static_cast<std::uint16_t>(observation.source_offset+1U),0};continuation_address_=0x1428;state_=high_path?MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary:MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary;}
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_word_read_boundary){
        if(far_single_word_observations_.size()<2)
            throw std::runtime_error("Missing Millennium DOS second-loop first record word");
        const auto first=far_single_word_observations_[far_single_word_observations_.size()-2].word;
        const auto product=static_cast<std::uint32_t>(first)*observation.word;
        memory_effects_.push_back({0x13d3,0x1357,MillenniumDosTitleInitializationEffectWidth::word,observation.word});
        memory_effects_.push_back({0x13d8,0x1359,MillenniumDosTitleInitializationEffectWidth::word,first});
        memory_effects_.push_back({0x13de,0x133b,MillenniumDosTitleInitializationEffectWidth::word,static_cast<std::uint16_t>(product)});
        effects_.insert(effects_.end(),{{0x13d0,"CX",observation.word},
            {0x13dc,"AX",static_cast<std::uint16_t>(product)},
            {0x13dc,"DX",static_cast<std::uint16_t>(product>>16U)}});
        far_read_boundary_={0x13e2,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset-2U),1,child_code_segment_,0x138a};
        last_sequence_=observation.sequence;continuation_address_=0x13e2;
        state_=MillenniumDosTitleInitializationState::post_descriptor_second_loop_third_word_read_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_second_loop_record_word_read_boundary){
        effects_.push_back({0x13cd,"AX",observation.word});
        far_read_boundary_={0x13d0,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset-2U),1,
            child_code_segment_,0x1357};
        last_sequence_=observation.sequence;
        continuation_address_=0x13d0;
        state_=MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_word_read_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_third_word_read_boundary){
        std::uint16_t product_low=0;
        bool found_product=false;
        for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it)
            if(!it->explicit_segment&&it->offset==0x133b
                &&it->width==MillenniumDosTitleInitializationEffectWidth::word){
                product_low=it->value;found_product=true;break;
            }
        if(!found_product)
            throw std::runtime_error("Missing Millennium DOS first title-loop product");
        const auto adjusted=static_cast<std::uint16_t>(product_low-observation.word);
        memory_effects_.push_back({0x13e5,0x138a,
            MillenniumDosTitleInitializationEffectWidth::word,adjusted});
        effects_.push_back({0x13e2,"AX",adjusted});
        far_byte_boundary_={0x13e9,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset-0x0013),0x1389};
        last_sequence_=observation.sequence;
        continuation_address_=0x13e9;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_byte_read_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_word_read_boundary){
        if(far_single_word_observations_.size()<2)
            throw std::runtime_error("Missing Millennium DOS first title-loop record word");
        const auto first_word=far_single_word_observations_[
            far_single_word_observations_.size()-2].word;
        const auto product=static_cast<std::uint32_t>(first_word)*observation.word;
        const auto product_low=static_cast<std::uint16_t>(product);
        const auto product_high=static_cast<std::uint16_t>(product>>16U);
        memory_effects_.push_back({0x13d3,0x1357,
            MillenniumDosTitleInitializationEffectWidth::word,observation.word});
        memory_effects_.push_back({0x13d8,0x1359,
            MillenniumDosTitleInitializationEffectWidth::word,first_word});
        memory_effects_.push_back({0x13de,0x133b,
            MillenniumDosTitleInitializationEffectWidth::word,product_low});
        effects_.insert(effects_.end(),{{0x13d0,"CX",observation.word},
            {0x13dc,"AX",product_low},{0x13dc,"DX",product_high}});
        far_read_boundary_={0x13e2,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset-2),1,
            child_code_segment_,0x138a};
        last_sequence_=observation.sequence;
        continuation_address_=0x13e2;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_third_word_read_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_record_word_read_boundary){
        effects_.push_back({0x13cd,"AX",observation.word});
        far_read_boundary_={0x13d0,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset-2),1,
            child_code_segment_,0x1357};
        last_sequence_=observation.sequence;
        continuation_address_=0x13d0;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_word_read_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::graphics_record_third_word_read_boundary){
        memory_effects_.push_back({0x13e5,0x138a,
            MillenniumDosTitleInitializationEffectWidth::word,0xfa00});
        effects_.push_back({0x13e2,"AX",0xfa00});
        far_byte_boundary_={0x13e9,observation.source_segment,0x0007,0x1389};
        last_sequence_=observation.sequence;
        continuation_address_=0x13e9;
        state_=MillenniumDosTitleInitializationState::graphics_record_byte_read_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::graphics_record_second_word_read_boundary){
        memory_effects_.push_back({0x13d3,0x1357,
            MillenniumDosTitleInitializationEffectWidth::word,observation.word});
        memory_effects_.push_back({0x13d8,0x1359,
            MillenniumDosTitleInitializationEffectWidth::word,0x0140});
        memory_effects_.push_back({0x13de,0x133b,
            MillenniumDosTitleInitializationEffectWidth::word,0xfa00});
        effects_.insert(effects_.end(),{{0x13d0,"CX",observation.word},
            {0x13dc,"AX",0xfa00}});
        far_read_boundary_={0x13e2,observation.source_segment,0x001a,1,
            child_code_segment_,0x138a};
        last_sequence_=observation.sequence;
        continuation_address_=0x13e2;
        state_=MillenniumDosTitleInitializationState::graphics_record_third_word_read_boundary;
        return;
    }
    effects_.push_back({0x13cd,"AX",observation.word});
    far_read_boundary_={0x13d0,observation.source_segment,0x001c,1,
        child_code_segment_,0x1357};
    last_sequence_=observation.sequence;
    continuation_address_=0x13d0;
    state_=MillenniumDosTitleInitializationState::graphics_record_second_word_read_boundary;
}

void MillenniumDosTitleInitializationSession::observe_far_byte(
    const MillenniumDosTitleFarByteObservation& observation){
    if(descriptor_loop_owned_&&!descriptor_loop_driving_)
        throw std::runtime_error("Owned descriptor loop requires hash-bound library drive");
    const auto boundary_state=state_;
    if((boundary_state!=MillenniumDosTitleInitializationState::graphics_record_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::graphics_record_second_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_payload_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_next_loop_stream_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_xlat_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_xlat_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_second_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_source_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_second_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::graphics_record_second_byte_read_boundary)
        ||observation.sequence!=last_sequence_+1
        ||observation.instruction_address!=far_byte_boundary_.instruction_address
        ||observation.source_segment!=far_byte_boundary_.source_segment
        ||observation.source_offset!=far_byte_boundary_.source_offset
        ||(boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_byte_read_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_payload_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_next_loop_stream_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_xlat_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_xlat_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_second_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_source_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_second_byte_boundary
            &&boundary_state!=MillenniumDosTitleInitializationState::graphics_record_second_byte_read_boundary
            &&observation.byte!=(boundary_state==MillenniumDosTitleInitializationState::graphics_record_byte_read_boundary?0x23:0x00)))
        throw std::runtime_error("Detached Millennium DOS record byte");
    const auto second_record_header=boundary_state
        ==MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_byte_read_boundary;
    const auto payload_header=second_record_header||boundary_state
        ==MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_byte_read_boundary;
    const auto second_output=payload_header?descriptor_cached_local_word(0x010c):std::nullopt;
    const auto second_segment=payload_header?descriptor_cached_local_word(0x010e):std::nullopt;
    const auto second_source=payload_header?descriptor_cached_local_word(0x138c):std::nullopt;
    const auto second_source_segment=payload_header?descriptor_cached_local_word(0x138e):std::nullopt;
    if(payload_header&&(!second_output||!second_segment||!second_source||!second_source_segment
        ||*second_source_segment!=observation.source_segment
        ||static_cast<std::uint16_t>(*second_source+4U)!=observation.source_offset))
        throw std::runtime_error("Missing Millennium DOS second descriptor invocation context");
    far_byte_observations_.push_back(observation);
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_byte_boundary){
        if(selected_mode_!=4){far_byte_observations_.pop_back();throw std::runtime_error("Mode-four header used outside global mode four");}
        const auto palette=(observation.byte&1U)!=0?0x0300U:0U;
        effects_.insert(effects_.end(),{{0x14f0,"CL",observation.byte},{0x14f2,"FLAGS.ZF",static_cast<std::uint16_t>((observation.byte&1U)==0)}});
        if(palette)effects_.push_back({0x14f7,"DX",0x0300});
        far_byte_boundary_={0x14fc,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset+1U),0};
        last_sequence_=observation.sequence;continuation_address_=0x14fc;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_second_byte_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_second_byte_boundary){
        if(selected_mode_!=4){far_byte_observations_.pop_back();throw std::runtime_error("Mode-four header used outside global mode four");}
        const auto count=static_cast<std::uint16_t>(observation.byte+1U);
        effects_.insert(effects_.end(),{{0x14fc,"CL",observation.byte},{0x14ff,"CX",count}});
        far_read_boundary_={0x1500,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset+0x19U),1,child_code_segment_,0};
        last_sequence_=observation.sequence;continuation_address_=0x1500;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_word_boundary;
        return;
    }
    if(second_record_header){
        memory_effects_.push_back({0x13f5,0x1388,
            MillenniumDosTitleInitializationEffectWidth::byte,observation.byte});
        effects_.push_back({0x13f2,"AL",observation.byte});
        last_sequence_=observation.sequence;
        if(observation.byte!=1&&observation.byte!=2){
            effects_.insert(effects_.end(),{{0x1401,"AH",0},{0x1404,"DS",child_code_segment_}});
            continuation_address_=0x1405;
            state_=MillenniumDosTitleInitializationState::post_descriptor_second_loop_local_return_boundary;
            return;
        }
        second_descriptor_payload_=true;
        descriptor_lookup_base_=static_cast<std::uint16_t>(*second_source+5U);
        descriptor_output_offset_=*second_output;
        descriptor_output_segment_=*second_segment;
        const auto payload=static_cast<std::uint16_t>(*second_source+0x001cU);
        effects_.insert(effects_.end(),{{0x1407,"ES",*second_segment},{0x1407,"DI",*second_output},
            {0x140c,"AH",0},{0x140e,"DS",*second_source_segment},{0x140e,"SI",*second_source},
            {0x1413,"SI",payload},{0x1417,"CL",0}});
        far_byte_boundary_={0x1419,*second_source_segment,payload,0};
        continuation_address_=0x1419;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_payload_byte_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_source_byte_boundary){
        std::uint16_t table_offset=0,table_segment=0; bool found_offset=false,found_segment=false;
        for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it){
            if(!it->explicit_segment&&it->width==MillenniumDosTitleInitializationEffectWidth::word){
                if(!found_offset&&it->offset==0x14df){table_offset=it->value;found_offset=true;}
                if(!found_segment&&it->offset==0x14e1){table_segment=it->value;found_segment=true;}
            }
            if(found_offset&&found_segment)break;
        }
        if(!found_offset||!found_segment){far_byte_observations_.pop_back();throw std::runtime_error("Missing Millennium DOS mode-two lookup pointer");}
        const auto second=boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_source_byte_boundary;
        const auto source_instruction=static_cast<std::uint16_t>(second?0x16c8:0x16b3);
        effects_.insert(effects_.end(),{{source_instruction,"AL",observation.byte},
            {source_instruction,"SI",static_cast<std::uint16_t>(observation.source_offset+1U)}});
        far_byte_boundary_={static_cast<std::uint16_t>(second?0x16d0:0x16bb),table_segment,
            static_cast<std::uint16_t>(table_offset+observation.byte),0};
        last_sequence_=observation.sequence;continuation_address_=far_byte_boundary_.instruction_address;
        state_=second?MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary
            :MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary){
        const auto second=boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary;
        std::uint16_t cl=0,dx=0,di=0,bx=0,si=0,ch=0,height=0,destination_segment=0;
        bool fcl=false,fdx=false,fdi=false,fbx=false,fsi=false,fch=!second,fh=false,fes=false;
        for(auto it=effects_.rbegin();it!=effects_.rend();++it){
            if(!fcl&&it->register_name=="CL"){cl=it->value;fcl=true;}
            if(!fdx&&it->register_name=="DX"){dx=it->value;fdx=true;}
            if(!fdi&&it->register_name=="DI"){di=it->value;fdi=true;}
            if(!fbx&&it->register_name=="BX"){bx=it->value;fbx=true;}
            if(!fsi&&it->register_name=="SI"){si=it->value;fsi=true;}
            if(!fch&&it->register_name=="CH"){ch=it->value;fch=true;}
            if(!fes&&it->register_name=="ES"){destination_segment=it->value;fes=true;}
            if(fcl&&fdx&&fdi&&fbx&&fsi&&fch&&fes)break;
        }
        if (const auto latest_height = descriptor_cached_local_effect(0x1359, false)) {
            height = *latest_height;
            fh = true;
        }
        if(!fcl||!fdx||!fdi||!fbx||!fsi||!fch||!fh||!fes){far_byte_observations_.pop_back();throw std::runtime_error("Missing Millennium DOS mode-two loop context");}
        const auto promoted_byte=static_cast<std::uint16_t>(observation.byte);
        auto output=second?static_cast<std::uint8_t>(((promoted_byte>>cl)&0x0fU)|ch)
            :static_cast<std::uint8_t>((static_cast<std::uint32_t>(promoted_byte)<<cl)&0xf0U);
        auto remaining=static_cast<std::uint16_t>(dx-1U);
        effects_.insert(effects_.end(),{{static_cast<std::uint16_t>(second?0x16d0:0x16bb),"AL",observation.byte},
            {static_cast<std::uint16_t>(second?0x16d4:0x16bf),"AL",output},
            {static_cast<std::uint16_t>(second?0x16da:0x16c3),"DX",remaining}});
        if(!second&&remaining!=0){
            effects_.push_back({0x16c6,"CH",output});
            far_byte_boundary_={0x16c8,far_byte_observations_[far_byte_observations_.size()-2].source_segment,si,0};
            last_sequence_=observation.sequence;continuation_address_=0x16c8;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_source_byte_boundary;return;
        }
        memory_effects_.push_back({0x16db,di,MillenniumDosTitleInitializationEffectWidth::byte,output,destination_segment,true});
        effects_.push_back({0x16db,"DI",static_cast<std::uint16_t>(di+1U)});
        if(remaining!=0){
            far_byte_boundary_={0x16b3,far_byte_observations_[far_byte_observations_.size()-2].source_segment,si,0};
            last_sequence_=observation.sequence;continuation_address_=0x16b3;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary;return;
        }
        const auto next_cl=static_cast<std::uint16_t>(cl^4U);
        const auto next_bx=static_cast<std::uint16_t>(bx-1U);
        effects_.insert(effects_.end(),{{0x16de,"CL",next_cl},{0x16e1,"BX",next_bx}});
        last_sequence_=observation.sequence;
        if(next_bx==0){effects_.insert(effects_.end(),{{0x16e5,"DS",child_code_segment_},{0x16e7,"ES",child_code_segment_}});continuation_address_=0x16e8;state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_returned;advance_descriptor_mode_two_return();}
        else {effects_.push_back({0x16ae,"DX",height});far_byte_boundary_={0x16b3,far_byte_observations_[far_byte_observations_.size()-2].source_segment,si,0};continuation_address_=0x16b3;state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary;}
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_byte_boundary){
        const auto dx=static_cast<std::uint16_t>((observation.byte&1U)!=0?0x0300:0);
        effects_.insert(effects_.end(),{{0x1647,"CL",observation.byte},{0x164e,"DX",dx},{0x1651,"CH",0}});
        far_byte_boundary_={0x1653,observation.source_segment,static_cast<std::uint16_t>(observation.source_offset+1U),0};
        last_sequence_=observation.sequence;continuation_address_=0x1653;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_second_byte_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_second_byte_boundary){
        const auto count=static_cast<std::uint16_t>(observation.byte+1U);
        effects_.insert(effects_.end(),{{0x1653,"CL",observation.byte},{0x1656,"CX",count}});
        far_read_boundary_={0x1657,observation.source_segment,static_cast<std::uint16_t>(observation.source_offset+0x0019U),1,child_code_segment_,0};
        last_sequence_=observation.sequence;continuation_address_=0x1657;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_word_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary){
        const auto nibble=static_cast<std::uint8_t>(observation.byte>>4U);
        effects_.insert(effects_.end(),{{0x1428,"AL",observation.byte},
            {0x1429,"AL",nibble},{0x142b,"CL",0},
            {0x1433,"SI",static_cast<std::uint16_t>(observation.source_offset+1U)}});
        last_sequence_=observation.sequence;
        if(nibble==0x0f){
            far_read_boundary_={0x1437,observation.source_segment,
                static_cast<std::uint16_t>(observation.source_offset+1U),1,child_code_segment_,0};
            continuation_address_=0x1437;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_escape_word_boundary;
        }else if(selected_mode_==2&&nibble==0x0e){
            far_read_boundary_={0x144a,observation.source_segment,
                static_cast<std::uint16_t>(observation.source_offset+1U),1,child_code_segment_,0};
            continuation_address_=0x144a;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_word_boundary;
        }else{
            far_byte_boundary_={0x1470,observation.source_segment,
                static_cast<std::uint16_t>(descriptor_lookup_base_+nibble),0};
            continuation_address_=0x1470;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_xlat_byte_boundary;
        }
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_xlat_byte_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_xlat_byte_boundary){
        if(far_byte_observations_.size()<3){far_byte_observations_.pop_back();throw std::runtime_error("Missing Millennium DOS encoded lookup context");}
        const auto dispatch=far_byte_observations_[far_byte_observations_.size()-2];
        std::uint16_t limit=0,current_di=0,current_dx=0,prior=0;
        const auto output_segment=second_descriptor_payload_
            ?std::optional<std::uint16_t>(descriptor_output_segment_)
            :descriptor_cached_local_word(0x010e);
        bool found_di=false,found_dx=false,found_ch=false,found_limit=false;
        if (const auto latest_limit = descriptor_cached_local_effect(0x1389, true)) {
            limit = *latest_limit;
            found_limit = true;
        }
        for(auto it=effects_.rbegin();it!=effects_.rend();++it){
            if(!found_di&&it->register_name=="DI"){current_di=it->value;found_di=true;}
            if(!found_dx&&it->register_name=="DX"){current_dx=it->value;found_dx=true;}
            if(!found_ch&&it->register_name=="CH"){prior=it->value;found_ch=true;}
            if(found_di&&found_dx&&found_ch)break;
        }
        if(!output_segment||!found_limit||!found_di||!found_dx||!found_ch){
            far_byte_observations_.pop_back();
            throw std::runtime_error("Missing Millennium DOS encoded lookup context");
        }
        const auto sum=static_cast<std::uint16_t>(observation.byte+prior);
        auto output=static_cast<std::uint8_t>(sum);
        if(sum>0xffU||output>=static_cast<std::uint8_t>(limit))
            output=static_cast<std::uint8_t>(output-static_cast<std::uint8_t>(limit));
        const auto remaining=static_cast<std::uint16_t>(current_dx-1U);
        memory_effects_.push_back({0x1484,current_di,MillenniumDosTitleInitializationEffectWidth::byte,output,*output_segment,true});
        effects_.insert(effects_.end(),{{0x1470,"AL",observation.byte},{0x1472,"AL",static_cast<std::uint8_t>(sum)},
            {0x1482,"CH",output},{0x1485,"DI",static_cast<std::uint16_t>(current_di+1U)},{0x1485,"DX",remaining}});
        last_sequence_=observation.sequence;
        if(remaining==0){continuation_address_=0x1488;state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_record_complete;advance_encoded_record_complete();}
        else if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_xlat_byte_boundary){far_byte_boundary_={0x1428,dispatch.source_segment,dispatch.source_offset,0};continuation_address_=0x1428;state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary;}
        else {far_byte_boundary_={0x1428,dispatch.source_segment,static_cast<std::uint16_t>(dispatch.source_offset+1U),0};continuation_address_=0x1428;state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary;}
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_next_loop_stream_byte_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary){
        const auto nibble=static_cast<std::uint8_t>(observation.byte&0x0fU);
        effects_.insert(effects_.end(),{{0x1428,"AL",observation.byte},
            {0x142b,"CL",4},{0x1430,"AL",nibble},
            {0x1432,"SI",observation.source_offset}});
        last_sequence_=observation.sequence;
        if(nibble==0x0f){
            far_read_boundary_={0x1437,observation.source_segment,
                observation.source_offset,1,child_code_segment_,0};
            continuation_address_=0x1437;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_escape_word_boundary;
        }else if(selected_mode_==2&&nibble==0x0e){
            far_read_boundary_={0x144a,observation.source_segment,
                observation.source_offset,1,child_code_segment_,0};
            continuation_address_=0x144a;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_word_boundary;
        }else{
            far_byte_boundary_={0x1470,observation.source_segment,
                static_cast<std::uint16_t>(descriptor_lookup_base_+nibble),0};
            continuation_address_=0x1470;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_xlat_byte_boundary;
        }
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_payload_byte_boundary){
        std::uint16_t record_count=0;
        bool found_count=false;
        for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it)
            if(!it->explicit_segment&&it->offset==0x138a
                &&it->width==MillenniumDosTitleInitializationEffectWidth::word){
                record_count=it->value;found_count=true;break;
            }
        const auto output_segment=second_descriptor_payload_?std::optional<std::uint16_t>(descriptor_output_segment_):decoder_output_segment(memory_effects_);
        if(!found_count||!output_segment){
            far_byte_observations_.pop_back();
            throw std::runtime_error("Missing Millennium DOS encoded record count");
        }
        const auto remaining=static_cast<std::uint16_t>(record_count-1U);
        memory_effects_.push_back({0x141c,descriptor_output_offset_,
            MillenniumDosTitleInitializationEffectWidth::byte,observation.byte,*output_segment,true});
        effects_.insert(effects_.end(),{{0x1419,"AL",observation.byte},
            {0x141a,"CH",observation.byte},{0x141c,"DI",static_cast<std::uint16_t>(descriptor_output_offset_+1U)},
            {0x141d,"DX",record_count},{0x1422,"BX",descriptor_lookup_base_},
            {0x1426,"DX",remaining}});
        last_sequence_=observation.sequence;
        if(remaining==0){
            continuation_address_=0x1488;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_record_complete;
            advance_encoded_record_complete();
        }else{
            far_byte_boundary_={0x1428,observation.source_segment,
                static_cast<std::uint16_t>(observation.source_offset+1U),0};
            continuation_address_=0x1428;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary;
        }
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_byte_read_boundary){
        memory_effects_.push_back({0x13f5,0x1388,
            MillenniumDosTitleInitializationEffectWidth::byte,observation.byte});
        effects_.push_back({0x13f2,"AL",observation.byte});
        last_sequence_=observation.sequence;
        if(observation.byte==1||observation.byte==2){
            descriptor_output_offset_=*second_output;
            descriptor_output_segment_=*second_segment;
            descriptor_lookup_base_=static_cast<std::uint16_t>(*second_source+5U);
            effects_.insert(effects_.end(),{{0x1407,"ES",*second_segment},
                {0x1407,"DI",*second_output},{0x140c,"AH",0},{0x140e,"SI",*second_source},
                {0x1413,"SI",static_cast<std::uint16_t>(*second_source+0x1cU)},
                {0x140e,"DS",observation.source_segment},{0x1417,"CL",0}});
            far_byte_boundary_={0x1419,observation.source_segment,static_cast<std::uint16_t>(*second_source+0x1cU),0};
            continuation_address_=0x1419;
            state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_payload_byte_boundary;
            return;
        }
        const auto owned_word=[this](const std::uint16_t offset){
            for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it)
                if(!it->explicit_segment&&it->offset==offset
                    &&it->width==MillenniumDosTitleInitializationEffectWidth::word)
                    return it->value;
            throw std::runtime_error("Missing Millennium DOS second title-loop pointer");
        };
        const auto source_offset=owned_word(0x0e4a);
        const auto source_segment=owned_word(0x0e4c);
        const auto destination_segment=owned_word(0x0e48);
        constexpr std::uint16_t second_output=0x02e0;
        memory_effects_.push_back({0x1950,0x010c,
            MillenniumDosTitleInitializationEffectWidth::word,second_output});
        memory_effects_.push_back({0x1959,0x0110,
            MillenniumDosTitleInitializationEffectWidth::word,second_output});
        effects_.insert(effects_.end(),{{0x1401,"AH",0},
            {0x1404,"DS",child_code_segment_},{0x1963,"DX",0x0170},
            {0x1964,"CX",0x0025},{0x1965,"CX",0x0024},
            {0x1949,"SI",0x010c},{0x194c,"AX",second_output},
            {0x1952,"SI",0x0110},{0x1955,"AX",second_output},
            {0x195b,"AX",0x0026},{0x195e,"AX",0x0002},
            {0x1390,"CX",0x000c},{0x1393,"AX",0x0018},
            {0x1395,"SI",static_cast<std::uint16_t>(source_offset+0x0018)},
            {0x1395,"DS",source_segment},{0x139a,"DI",0},
            {0x139a,"ES",destination_segment},{0x139f,"DX",destination_segment},
            {0x13a1,"BX",0},{0x13a4,"ES",child_code_segment_},
            {0x13a5,"DI",0x138c}});
        far_read_boundary_={0x13aa,source_segment,
            static_cast<std::uint16_t>(source_offset+0x0018),2,
            child_code_segment_,0x138c};
        continuation_address_=0x13aa;
        state_=MillenniumDosTitleInitializationState::post_descriptor_second_loop_far_read_boundary;
        descriptor_loop_iteration_=2;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::post_descriptor_first_loop_byte_read_boundary
        ||boundary_state==MillenniumDosTitleInitializationState::post_descriptor_second_loop_byte_read_boundary){
        const auto incremented=static_cast<std::uint8_t>(observation.byte+1U);
        effects_.insert(effects_.end(),{{0x13e9,"AL",observation.byte},
            {0x13ec,"AL",incremented}});
        memory_effects_.push_back({0x13ee,0x1389,
            MillenniumDosTitleInitializationEffectWidth::byte,incremented});
        far_byte_boundary_={0x13f2,observation.source_segment,
            static_cast<std::uint16_t>(observation.source_offset+3),0x1388};
        last_sequence_=observation.sequence;
        continuation_address_=0x13f2;
        state_=boundary_state==MillenniumDosTitleInitializationState::post_descriptor_second_loop_byte_read_boundary
            ?MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_byte_read_boundary
            :MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_byte_read_boundary;
        return;
    }
    if(boundary_state==MillenniumDosTitleInitializationState::graphics_record_second_byte_read_boundary){
        if(observation.byte==0){
            memory_effects_.insert(memory_effects_.end(),{
                {0x13f5,0x1388,MillenniumDosTitleInitializationEffectWidth::byte,0},
                {0x174b,0x1351,MillenniumDosTitleInitializationEffectWidth::word,0},
                {0x1750,0x134f,MillenniumDosTitleInitializationEffectWidth::word,0},
                {0x175a,0x133d,MillenniumDosTitleInitializationEffectWidth::word,0x00c8},
                {0x175b,0x133f,MillenniumDosTitleInitializationEffectWidth::word,0x0140}});
            effects_.insert(effects_.end(),{{0x13f2,"AL",0},{0x1401,"AH",0},
                {0x1404,"DS",child_code_segment_},{0x1740,"AX",0},
                {0x1742,"DS",child_code_segment_},{0x1744,"ES",child_code_segment_},
                {0x1745,"SI",0x170c},{0x174a,"AX",0},{0x174f,"AX",0},
                {0x1754,"DI",0x133d},{0x1757,"SI",0x1357},
                {0x175d,"ES",child_code_segment_},{0x175e,"BX",0x1349},
                {0x1761,"AX",0x0006}});
            boundary_={0x1764,0x0122,0x0127,0x91,0x0006,
                child_code_segment_,0x1349,false,false};
            last_sequence_=observation.sequence;
            continuation_address_=0x0127;
            state_=MillenniumDosTitleInitializationState::graphics_record_private_interrupt_result_boundary;
            return;
        }
        if(observation.byte!=1&&observation.byte!=2){
            far_byte_observations_.pop_back();
            throw std::runtime_error("Unsupported exact P00 record codec selector");
        }
        memory_effects_.push_back({0x13f5,0x1388,
            MillenniumDosTitleInitializationEffectWidth::byte,observation.byte});
        effects_.push_back({0x13f2,"AL",observation.byte});
        last_sequence_=observation.sequence;
        continuation_address_=0x1406;
        state_=MillenniumDosTitleInitializationState::graphics_record_payload_codec_boundary;
        return;
    }
    effects_.insert(effects_.end(),{{0x13e9,"AL",observation.byte},{0x13ec,"AL",0x24}});
    memory_effects_.push_back({0x13ee,0x1389,
        MillenniumDosTitleInitializationEffectWidth::byte,0x24});
    far_byte_boundary_={0x13f2,observation.source_segment,0x000a,0x1388};
    last_sequence_=observation.sequence;
    continuation_address_=0x13f2;
    state_=MillenniumDosTitleInitializationState::graphics_record_second_byte_read_boundary;
}

void MillenniumDosTitleInitializationSession::execute_post_video_mode_call(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target){
    const bool mode_one=selected_mode_==1;
    const auto expected_call=static_cast<std::uint16_t>(mode_one?0x1c07:0x1c02);
    const auto expected_target=static_cast<std::uint16_t>(mode_one?0x1ac6:0x1ada);
    if(state_!=MillenniumDosTitleInitializationState::post_video_hook_mode_call_boundary
        ||sequence!=last_sequence_+1||call_address!=expected_call||call_target!=expected_target
        ||continuation_address_!=call_address)
        throw std::runtime_error("Detached Millennium DOS post-video mode call");
    selected_call_address_=expected_call;
    selected_call_target_=expected_target;
    effects_.insert(effects_.end(),{{expected_target,"AX",0x0004},
        {static_cast<std::uint16_t>(expected_target+3),"ES",child_code_segment_},
        {static_cast<std::uint16_t>(expected_target+5),"BX",0x1ac5}});
    selected_callee_boundary_={static_cast<std::uint16_t>(mode_one?0x1ace:0x1ae2),0x0122,0x0127,0x91,0x0004,
        child_code_segment_,0x1ac5,false};
    post_video_repeat_=true;
    last_sequence_=sequence;
    continuation_address_=0x0127;
    state_=MillenniumDosTitleInitializationState::selected_callee_private_interrupt_result_boundary;
}

void MillenniumDosTitleInitializationSession::execute_post_video_setup(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target){
    if(state_!=MillenniumDosTitleInitializationState::post_video_setup_call_boundary
        ||sequence!=last_sequence_+1||call_address!=0x1c0e||call_target!=0x135e
        ||continuation_address_!=call_address)
        throw std::runtime_error("Detached Millennium DOS post-video setup");
    const auto pointer_cell=static_cast<std::uint16_t>(selected_mode_==1?0x010c:0x0110);
    std::uint16_t source_segment=0;
    for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it)
        if(!it->explicit_segment&&it->offset==static_cast<std::uint16_t>(pointer_cell+2)
            &&it->width==MillenniumDosTitleInitializationEffectWidth::word){
            source_segment=it->value;break;
        }
    if(source_segment==0)
        throw std::runtime_error("Missing Millennium DOS post-video source segment");
    memory_effects_.push_back({0x1376,0x1341,
        MillenniumDosTitleInitializationEffectWidth::word,0});
    memory_effects_.push_back({0x137c,0x1343,
        MillenniumDosTitleInitializationEffectWidth::word,source_segment});
    memory_effects_.push_back({0x1384,0x134b,
        MillenniumDosTitleInitializationEffectWidth::word,child_code_segment_});
    effects_.insert(effects_.end(),{{0x135f,"DS",child_code_segment_},
        {0x1361,"ES",child_code_segment_},{0x1362,"SI",0},
        {0x1362,"DS",source_segment},{0x1367,"AL",selected_mode_}});
    if(selected_mode_!=1)effects_.insert(effects_.end(),{
        {0x136f,"SI",0},{0x136f,"DS",source_segment}});
    effects_.insert(effects_.end(),{{0x1374,"AX",0},{0x137a,"AX",source_segment},
        {0x1380,"AX",child_code_segment_},{0x1382,"DS",child_code_segment_}});
    last_sequence_=sequence;
    continuation_address_=0x1c11;
    state_=MillenniumDosTitleInitializationState::post_video_graphics_call_boundary;
}

void MillenniumDosTitleInitializationSession::record_eon_title_buffer_segments(
    const MillenniumDosTitleMemoryEonCheckpoint& checkpoint,
    const std::span<const std::uint8_t> exact_title_executable) {
    constexpr std::string_view title_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    if (checkpoint.generation == 0 || checkpoint.title_segment != child_code_segment_
        || checkpoint.provenance
            != MillenniumDosTitleMemoryEonProvenance::eon_compatibility_paragraph_arena
        || checkpoint.stop != MillenniumDosTitleMemoryEonStop::next_file_open_request
        || !checkpoint.next_open_boundary || !checkpoint.first_buffer_segment
        || !checkpoint.second_buffer_segment || checkpoint.original_dos_observed
        || checkpoint.observer_api_advanced || checkpoint.completed_call_count != 5
        || exact_title_executable.size() != 7022
        || to_hex(sha256(exact_title_executable)) != title_sha
        || exact_title_executable[0x0c] != 0 || exact_title_executable[0x0d] != 0
        || exact_title_executable[0x10] != 0 || exact_title_executable[0x11] != 0) {
        throw std::runtime_error("Detached Eon title buffer allocation provenance");
    }
    const auto first_write = std::find_if(checkpoint.memory_writes.begin(),
        checkpoint.memory_writes.end(), [&](const auto& write) {
            return write.segment == child_code_segment_ && write.offset == 0x010e
                && write.value == *checkpoint.first_buffer_segment;
        });
    if (first_write == checkpoint.memory_writes.end())
        throw std::runtime_error("Eon first title buffer segment has no owned write");
    if (std::none_of(memory_effects_.begin(), memory_effects_.end(),
            [](const auto& effect) { return !effect.explicit_segment && effect.offset == 0x010e; })) {
        memory_effects_.push_back({0x1b44, 0x010e,
            MillenniumDosTitleInitializationEffectWidth::word,
            *checkpoint.first_buffer_segment});
    }
    const auto second_write = std::find_if(checkpoint.memory_writes.begin(),
        checkpoint.memory_writes.end(), [&](const auto& write) {
            return write.segment == child_code_segment_ && write.offset == 0x0112
                && write.value == *checkpoint.second_buffer_segment;
        });
    if (second_write == checkpoint.memory_writes.end())
        throw std::runtime_error("Eon second title buffer segment has no owned write");
    // The verified COM image supplies both pointer offsets as zero, while the
    // bounded Eon allocators return the two base segments recorded below.
    for (const auto offset : {std::uint16_t{0x010c}, std::uint16_t{0x0110}}) {
        if (std::none_of(memory_effects_.begin(), memory_effects_.end(),
                [offset](const auto& effect) {
                    return !effect.explicit_segment && effect.offset == offset;
                })) {
            memory_effects_.push_back({static_cast<std::uint16_t>(
                    offset == 0x010c ? 0x1b44U : 0x1b54U),
                offset, MillenniumDosTitleInitializationEffectWidth::word, 0});
        }
    }
    if (std::none_of(memory_effects_.begin(), memory_effects_.end(),
            [](const auto& effect) { return !effect.explicit_segment && effect.offset == 0x0112; })) {
        memory_effects_.push_back({0x1b54, 0x0112,
            MillenniumDosTitleInitializationEffectWidth::word,
            *checkpoint.second_buffer_segment});
    }
}

void MillenniumDosTitleInitializationSession::record_eon_title_library_allocation(
    const MillenniumDosTitleLibraryReadEonCheckpoint& checkpoint,
    const std::span<const std::uint8_t> exact_title_library) {
    constexpr std::string_view library_sha =
        "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
    if (checkpoint.generation == 0
        || checkpoint.provenance
            != MillenniumDosTitleLibraryReadEonProvenance::eon_fixed_read_only_leaf_stream
        || checkpoint.title_library_segment == 0
        || checkpoint.title_library_paragraphs != 0x049e
        || checkpoint.source_bytes_returned != exact_title_library.size()
        || exact_title_library.size() != 18907
        || to_hex(sha256(exact_title_library)) != library_sha
        || checkpoint.source_sha256 != library_sha
        || !checkpoint.exact_title_library_hash_admitted
        || !checkpoint.all_read_destinations_bounded
        || !checkpoint.fixed_nine_read_calls_executed
        || !checkpoint.close_return_eon_owned
        || checkpoint.original_dos_observed || checkpoint.original_bios_observed
        || checkpoint.observer_api_advanced || checkpoint.completed_call_count != 10
        || checkpoint.calls[0].instruction_address != 0x057c
        || checkpoint.calls[0].ds != checkpoint.title_library_segment
        || checkpoint.calls[0].dx != 0
        || checkpoint.calls[0].result_ax != exact_title_library.size()) {
        throw std::runtime_error(
            "Eon TITLE.LIB ownership requires the exact bounded nine-read allocation");
    }
    title_library_segment_ = checkpoint.title_library_segment;
    title_library_paragraphs_ = checkpoint.title_library_paragraphs;
    title_library_first_read_count_ = checkpoint.calls[0].result_ax;
    title_library_cursor_ = checkpoint.source_bytes_returned;
    title_library_read_index_ = 9;
    const auto header_word = [&](const std::size_t offset) {
        return static_cast<std::uint16_t>(exact_title_library[offset]
            | (static_cast<std::uint16_t>(exact_title_library[offset + 1U]) << 8U));
    };
    const auto directory_pointer = header_word(2);
    const auto directory_offset = static_cast<std::uint16_t>(directory_pointer & 0x000fU);
    const auto directory_segment = static_cast<std::uint16_t>(
        checkpoint.title_library_segment
        + (static_cast<std::uint16_t>(exact_title_library[4]) << 8U)
        + (directory_pointer >> 4U));
    const auto owns_word = [&](const std::uint16_t offset, const std::uint16_t value) {
        return std::any_of(checkpoint.memory_writes.begin(),
            checkpoint.memory_writes.end(), [&](const auto& write) {
                return write.segment == checkpoint.title_segment
                    && write.offset == offset && write.value == value
                    && write.width == MillenniumDosTitleFileEonWriteWidth::word;
            });
    };
    if (!owns_word(0x0e5d, header_word(0))
        || !owns_word(0x0e4a, directory_offset)
        || !owns_word(0x0e4c, directory_segment)) {
        throw std::runtime_error(
            "Eon TITLE.LIB directory relocation lacks its exact owned writes");
    }
    memory_effects_.insert(memory_effects_.end(), {
        {0x0f2c, 0x0e5d, MillenniumDosTitleInitializationEffectWidth::word,
            header_word(0)},
        {0x0f56, 0x0e4a, MillenniumDosTitleInitializationEffectWidth::word,
            directory_offset},
        {0x0f59, 0x0e4c, MillenniumDosTitleInitializationEffectWidth::word,
            directory_segment}});
    if (std::none_of(memory_effects_.begin(), memory_effects_.end(),
            [](const auto& effect) {
                return !effect.explicit_segment && effect.offset == 0x0e48
                    && effect.width == MillenniumDosTitleInitializationEffectWidth::word;
            })) {
        memory_effects_.push_back({0x1b6b, 0x0e48,
            MillenniumDosTitleInitializationEffectWidth::word,
            checkpoint.title_library_segment});
    }
}

void MillenniumDosTitleInitializationSession::execute_post_video_graphics_call(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target){
    if(state_!=MillenniumDosTitleInitializationState::post_video_graphics_call_boundary
        ||sequence!=last_sequence_+1||call_address!=0x1c11||call_target!=0x0ff3
        ||continuation_address_!=call_address)
        throw std::runtime_error("Detached Millennium DOS graphics request");
    effects_.insert(effects_.end(),{{0x0ff3,"AX",child_code_segment_},
        {0x0ff5,"ES",child_code_segment_},{0x0ff7,"BX",0x0fe9},
        {0x0ffd,"AX",0x0019}});
    memory_effects_.push_back({0x0ffa,0x0ff1,
        MillenniumDosTitleInitializationEffectWidth::word,child_code_segment_});
    boundary_={0x1000,0x0122,0x0127,0x91,0x0019,
        child_code_segment_,0x0fe9,false,false};
    last_sequence_=sequence;
    continuation_address_=0x0127;
    state_=MillenniumDosTitleInitializationState::post_video_private_interrupt_result_boundary;
}

void MillenniumDosTitleInitializationSession::execute_post_video_followup(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target) {
    NativeRuntimeMemory runtime_memory;
    NativeRuntimeEffectBatch batch{"millennium-dos-post-video-test-ledger-"
        +std::to_string(sequence),true,{}};
    for(const auto offset:{std::uint16_t{0x0e5d},std::uint16_t{0x0e4a},
            std::uint16_t{0x0e4c},std::uint16_t{0x0e48}}) {
        const auto found=std::find_if(memory_effects_.rbegin(),memory_effects_.rend(),
            [offset](const auto& effect){
                return !effect.explicit_segment&&effect.offset==offset
                    &&effect.width==MillenniumDosTitleInitializationEffectWidth::word;
            });
        if(found==memory_effects_.rend()) continue;
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented,child_code_segment_,offset},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,
            found->value});
    }
    const auto applied=runtime_memory.apply(batch);
    if(!applied.accepted) throw std::runtime_error(applied.error);
    execute_post_video_followup(sequence,call_address,call_target,runtime_memory);
}

void MillenniumDosTitleInitializationSession::execute_post_video_followup(
    const std::uint64_t sequence,const std::uint16_t call_address,
    const std::uint16_t call_target,const NativeRuntimeMemory& runtime_memory){
    if(state_!=MillenniumDosTitleInitializationState::post_video_followup_call_boundary
        ||sequence!=last_sequence_+1||call_address!=0x1c17||call_target!=0x1725
        ||continuation_address_!=call_address)
        throw std::runtime_error("Detached Millennium DOS descriptor setup");
    const auto owned_word=[this,&runtime_memory](const std::uint16_t offset){
        const auto low=runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            child_code_segment_,offset});
        const auto high=runtime_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            child_code_segment_,static_cast<std::uint16_t>(offset+1U)});
        if(!low||!high)
            throw std::runtime_error("Missing initialized Millennium DOS descriptor word at CS:"
                +std::to_string(offset));
        const auto value=static_cast<std::uint16_t>(*low
            |(static_cast<std::uint16_t>(*high)<<8U));
        const auto ledger=std::find_if(memory_effects_.rbegin(),memory_effects_.rend(),
            [offset](const auto& effect){
                return !effect.explicit_segment&&effect.offset==offset
                    &&effect.width==MillenniumDosTitleInitializationEffectWidth::word;
            });
        if(ledger!=memory_effects_.rend()&&ledger->value!=value)
            throw std::runtime_error("Millennium DOS descriptor memory diverges from its owned write ledger");
        return value;
    };
    const auto entry_count=owned_word(0x0e5d);
    if(static_cast<std::int16_t>(0)>static_cast<std::int16_t>(entry_count))
        throw std::runtime_error("Unsupported Millennium DOS descriptor count");
    const auto source_offset=owned_word(0x0e4a);
    const auto source_segment=owned_word(0x0e4c);
    constexpr std::uint16_t destination_offset=0; // hash-bound TITLES.EXE word
    const auto destination_segment=owned_word(0x0e48);
    effects_.insert(effects_.end(),{{0x1726,"DS",child_code_segment_},
        {0x1728,"ES",child_code_segment_},{0x1729,"CX",entry_count},
        {0x1733,"AX",0},{0x1735,"CX",0},{0x1737,"AX",0},
        {0x1390,"CX",12},{0x1393,"AX",0},{0x1395,"SI",source_offset},
        {0x1395,"DS",source_segment},{0x139a,"DI",destination_offset},
        {0x139a,"ES",destination_segment},{0x139f,"DX",destination_segment},
        {0x13a1,"BX",destination_offset},{0x13a4,"ES",child_code_segment_},
        {0x13a5,"DI",0x138c}});
    far_read_boundary_={0x13aa,source_segment,source_offset,2,
        child_code_segment_,0x138c};
    last_sequence_=sequence;
    continuation_address_=0x13aa;
    state_=MillenniumDosTitleInitializationState::graphics_descriptor_far_read_boundary;
}

void MillenniumDosTitleInitializationSession::execute_selected_callee_start(
    const std::uint64_t sequence, const std::uint16_t selected_call_address,
    const std::uint16_t selected_call_target) {
    if(state_!=MillenniumDosTitleInitializationState::selected_local_call_boundary
        ||sequence!=last_sequence_+1||selected_call_address!=selected_call_address_
        ||selected_call_target!=selected_call_target_){
        throw std::runtime_error("Detached Millennium DOS selected title callee");
    }
    const bool mode_one=selected_call_target_==0x1ac6;
    if((mode_one&&(selected_call_address_!=0x1bad))
        ||(!mode_one&&(selected_call_address_!=0x1bb2
            ||selected_call_target_!=0x1ada))){
        throw std::runtime_error("Unsupported Millennium DOS selected title callee");
    }
    const auto entry=selected_call_target_;
    const auto wrapper_call=static_cast<std::uint16_t>(mode_one?0x1ace:0x1ae2);
    effects_.push_back({entry,"AX",0x0004});
    effects_.push_back({static_cast<std::uint16_t>(entry+3),"ES",
        child_code_segment_});
    effects_.push_back({static_cast<std::uint16_t>(entry+5),"BX",0x1ac5});
    selected_callee_boundary_={wrapper_call,0x0122,0x0127,0x91,0x0004,
        child_code_segment_,0x1ac5,false,false};
    last_sequence_=sequence;
    state_=MillenniumDosTitleInitializationState::
        selected_callee_private_interrupt_result_boundary;
}

void MillenniumDosTitleInitializationSession::advance_eon_selected_function_four(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const MillenniumDosVideoFunctionFourEonCheckpoint& function_four) {
    if (state_ != MillenniumDosTitleInitializationState::
            selected_callee_private_interrupt_result_boundary
        || sequence != last_sequence_ + 1U || expected_generation == 0
        || function_four.generation != expected_generation
        || function_four.title_segment != child_code_segment_
        || function_four.interrupt_address != 0x0127
        || function_four.request_ax != 0x0004
        || function_four.request_bx != 0x1ac5
        || function_four.wrapper_return_address != 0x1ad1) {
        throw std::runtime_error(
            "Eon selected function-four path is detached from the title call");
    }
    const bool mcga = function_four.driver_kind
        == MillenniumDosVideoDriverKind::mcga
        && function_four.function_address == 0x0815
        && function_four.provenance
            == MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference;
    const bool ega = function_four.driver_kind
        == MillenniumDosVideoDriverKind::ega640
        && function_four.function_address == 0x0c17
        && (function_four.provenance == MillenniumDosVideoDriverEonProvenance::eon_default_ega640
            || function_four.provenance == MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference);
    if ((!mcga && !ega)
        || !function_four.exact_title_hash_admitted
        || !function_four.exact_driver_hash_admitted
        || !function_four.selected_caller_admitted
        || !function_four.driver_bytes_match_loaded_state
        || function_four.original_bios_observed || function_four.observer_api_advanced) {
        throw std::runtime_error(
            "Eon selected function-four path lacks admitted video-driver provenance");
    }
    if (!function_four.first_int10
        || function_four.first_int10->instruction_address != 0x046d
        || function_four.first_int10->interrupt_number != 0x10
        || function_four.first_int10->ah != 0x10
        || function_four.first_int10->al != 0x10
        || function_four.first_int10->bx != 0
        || function_four.first_int10->ds != child_code_segment_
        || function_four.first_int10->es != child_code_segment_
        || function_four.first_int10->si != 0x014f
        || !function_four.first_int10->dh) {
        throw std::runtime_error(
            "Eon selected function-four path does not match the owned DOS title boundary");
    }
    const auto& int10 = *function_four.first_int10;
    selected_followup_call_address_ = function_four.wrapper_return_address;
    selected_followup_call_target_ = 0x044c;
    bios_boundary_ = {selected_followup_call_address_, selected_followup_call_target_,
        int10.instruction_address, int10.interrupt_number,
        static_cast<std::uint16_t>((static_cast<std::uint16_t>(int10.ah) << 8U)
            | int10.al),
        int10.bx, int10.cx, static_cast<std::uint16_t>(int10.dh ? 0xff00U : 0U),
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(*int10.dh) << 8U),
        0x014c, false};
    last_sequence_ = sequence;
    continuation_address_ = int10.instruction_address;
    state_ = MillenniumDosTitleInitializationState::bios_palette_interrupt_boundary;
}

void MillenniumDosTitleInitializationSession::advance_eon_post_video_mcga_function_nineteen(
    const std::uint64_t sequence, const MillenniumDosTitleMcgaFunctionNineteenResult& result) {
    if (state_ != MillenniumDosTitleInitializationState::post_video_private_interrupt_result_boundary
        || sequence != last_sequence_ + 1U || !result.generation || !result.driver_segment
        || result.title_segment != child_code_segment_ || !result.eon_black_dac_prefix
        || result.count != 255 || result.first_dac_index != 0 || result.dac_writes.size() != 255
        || boundary_.call_address != 0x1000 || boundary_.function != 0x19
        || boundary_.record_segment != child_code_segment_ || boundary_.record_offset != 0xfe9)
        throw std::runtime_error("Detached Eon MCGA title function-$19");
    eon_mcga_function_nineteen_ = result;
    effects_.push_back({0x1c14, "AX", 0});
    continuation_address_ = 0x1c17;
    last_sequence_ = sequence;
    state_ = MillenniumDosTitleInitializationState::post_video_followup_call_boundary;
}

void MillenniumDosTitleInitializationSession::advance_eon_post_video_function_nineteen(
    const std::uint64_t sequence,
    const MillenniumDosVideoFunctionNineteenEonCheckpoint& function_nineteen) {
    if (state_ != MillenniumDosTitleInitializationState::
            post_video_private_interrupt_result_boundary
        || sequence != last_sequence_ + 1U || function_nineteen.generation == 0
        || function_nineteen.driver_kind != MillenniumDosVideoDriverKind::ega640
        || (function_nineteen.driver_provenance
            != MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference
            && function_nineteen.driver_provenance != MillenniumDosVideoDriverEonProvenance::eon_default_ega640)
        || function_nineteen.driver_segment == 0
        || function_nineteen.interrupt_address != 0x0127
        || function_nineteen.request_ax != 0x0019
        || function_nineteen.request_record_offset != 0x0fe9
        || function_nineteen.dispatcher_table_entry_address != 0x0052
        || function_nineteen.handler_address != 0x0234
        || function_nineteen.dispatcher_iret_address != 0x0012
        || function_nineteen.title_call_address != 0x1c11
        || function_nineteen.title_resume_address != 0x1c14
        || !function_nineteen.exact_title_admitted
        || !function_nineteen.exact_driver_admitted
        || !function_nineteen.handler_is_noop_ret
        || !function_nineteen.stack_call_ret_iret_balanced
        || !function_nineteen.eon_noop_continuation
        || function_nineteen.original_result_observed
        || function_nineteen.observer_api_advanced) {
        throw std::runtime_error(
            "Eon function-$0019 no-op is detached from the verified EGA title boundary");
    }
    eon_post_video_function_nineteen_ = function_nineteen;
    effects_.push_back({0x1c14, "AX", 0});
    continuation_address_ = 0x1c17;
    last_sequence_ = sequence;
    state_ = MillenniumDosTitleInitializationState::post_video_followup_call_boundary;
}

void MillenniumDosTitleInitializationSession::observe_private_interrupt_result(
    const MillenniumDosTitlePrivateInterruptResultObservation& observation) {
    const auto result_state=state_;
    if ((result_state
            != MillenniumDosTitleInitializationState::private_interrupt_result_boundary
            &&result_state!=MillenniumDosTitleInitializationState::post_video_private_interrupt_result_boundary
            &&result_state!=MillenniumDosTitleInitializationState::graphics_record_private_interrupt_result_boundary
            &&result_state!=MillenniumDosTitleInitializationState::post_descriptor_private_interrupt_result_boundary)
        || observation.sequence != last_sequence_ + 1
        || observation.interrupt_address != 0x0127
        || observation.return_address != 0x0129) {
        throw std::runtime_error("Detached Millennium DOS title private-interrupt result");
    }
    if(result_state==MillenniumDosTitleInitializationState::post_descriptor_private_interrupt_result_boundary){
        if(observation.record_segment!=child_code_segment_
            ||observation.record_offset!=0x0fdf
            ||observation.record_bytes.size()!=10)
            throw std::runtime_error("Millennium DOS function-001a result needs exact CS:0fdf record");
        const auto owned_word=[this](const std::uint16_t offset){
            for(auto it=memory_effects_.rbegin();it!=memory_effects_.rend();++it)
                if(!it->explicit_segment&&it->offset==offset
                    &&it->width==MillenniumDosTitleInitializationEffectWidth::word)
                    return it->value;
            throw std::runtime_error("Missing Millennium DOS first-loop pointer");
        };
        const auto source_offset=owned_word(0x0e4a);
        const auto source_segment=owned_word(0x0e4c);
        // Both output offsets are hash-bound zero words in TITLES.EXE. No
        // admitted native prefix writes them before this path.
        constexpr std::uint16_t destination_offset=0;
        const auto destination_segment=owned_word(0x0e48);
        constexpr std::uint16_t first_output=0x0170;
        constexpr std::uint16_t second_output=0x0170;
        post_descriptor_observed_ax_=observation.ax;
        post_descriptor_observed_flags_=observation.flags;
        post_descriptor_observed_record_=observation.record_bytes;
        boundary_.result_observed=true;
        for(std::size_t i=0;i<observation.record_bytes.size();++i)
            memory_effects_.push_back({0x0127,
                static_cast<std::uint16_t>(0x0fdf+i),
                MillenniumDosTitleInitializationEffectWidth::byte,
                observation.record_bytes[i]});
        memory_effects_.push_back({0x1950,0x010c,
            MillenniumDosTitleInitializationEffectWidth::word,first_output});
        memory_effects_.push_back({0x1959,0x0110,
            MillenniumDosTitleInitializationEffectWidth::word,second_output});
        effects_.insert(effects_.end(),{{0x1941,"CX",0x0025},
            {0x1944,"DX",0x0170},{0x1949,"SI",0x010c},
            {0x194c,"AX",first_output},{0x1952,"SI",0x0110},
            {0x1955,"AX",second_output},{0x195b,"AX",0x0026},
            {0x195e,"AX",0x0001},{0x1390,"CX",0x000c},
            {0x1393,"AX",0x000c},{0x1395,"SI",
                static_cast<std::uint16_t>(source_offset+0x000c)},
            {0x1395,"DS",source_segment},{0x139a,"DI",destination_offset},
            {0x139a,"ES",destination_segment},{0x139f,"DX",destination_segment},
            {0x13a1,"BX",destination_offset},{0x13a4,"ES",child_code_segment_},
            {0x13a5,"DI",0x138c}});
        far_read_boundary_={0x13aa,source_segment,
            static_cast<std::uint16_t>(source_offset+0x000c),2,
            child_code_segment_,0x138c};
        last_sequence_=observation.sequence;
        continuation_address_=0x13aa;
        state_=MillenniumDosTitleInitializationState::post_descriptor_first_loop_far_read_boundary;
        descriptor_loop_iteration_=1;
        return;
    }
    if(!observation.record_bytes.empty()||observation.record_segment!=0
        ||observation.record_offset!=0)
        throw std::runtime_error("Unexpected Millennium DOS private-ABI record observation");
    if(result_state==MillenniumDosTitleInitializationState::graphics_record_private_interrupt_result_boundary){
        graphics_record_observed_ax_=observation.ax;
        graphics_record_observed_flags_=observation.flags;
        boundary_.result_observed=true;
        // The wrapper epilogue $0129..$012e and helper RET at $1767 preserve
        // the raw result. The caller then enters the exact $1004 prefix,
        // which writes CS into the function-$001a request record.
        effects_.insert(effects_.end(),{{0x1004,"AX",child_code_segment_},
            {0x1006,"ES",child_code_segment_},{0x1008,"BX",0x0fdf},
            {0x100e,"AX",0x001a}});
        memory_effects_.push_back({0x100b,0x0fe7,
            MillenniumDosTitleInitializationEffectWidth::word,child_code_segment_});
        boundary_={0x1011,0x0122,0x0127,0x91,0x001a,
            child_code_segment_,0x0fdf,false,false};
        last_sequence_=observation.sequence;
        continuation_address_=0x0127;
        state_=MillenniumDosTitleInitializationState::post_descriptor_private_interrupt_result_boundary;
        return;
    }
    if(result_state==MillenniumDosTitleInitializationState::post_video_private_interrupt_result_boundary){
        post_video_observed_ax_=observation.ax;
        post_video_observed_flags_=observation.flags;
        boundary_.result_observed=true;
        effects_.push_back({0x1c14,"AX",0});
        last_sequence_=observation.sequence;
        continuation_address_=0x1c17;
        state_=MillenniumDosTitleInitializationState::post_video_followup_call_boundary;
        return;
    }
    observed_ax_ = observation.ax;
    observed_flags_ = observation.flags;
    selected_mode_ = static_cast<std::uint8_t>(observation.ax >> 8U);
    memory_effects_ = {
        {0x1b98,0x1a9c,MillenniumDosTitleInitializationEffectWidth::word,
            observation.ax},
        {0x1b9e,0x1aaa,MillenniumDosTitleInitializationEffectWidth::byte,
            selected_mode_},
        {0x1ba2,0x0107,MillenniumDosTitleInitializationEffectWidth::byte,
            selected_mode_},
        {0x1ba5,0x1aa0,MillenniumDosTitleInitializationEffectWidth::word,
            0xda00},
    };
    if (selected_mode_ == 1) {
        selected_call_address_ = 0x1bad;
        selected_call_target_ = 0x1ac6;
    } else {
        selected_call_address_ = 0x1bb2;
        selected_call_target_ = 0x1ada;
    }
    boundary_.result_observed = true;
    last_sequence_ = observation.sequence;
    state_ = MillenniumDosTitleInitializationState::selected_local_call_boundary;
}

void MillenniumDosTitleInitializationSession::execute_exact_startup(
    const std::uint64_t sequence, const std::uint16_t entry_address,
    const std::uint16_t call_address, const std::uint16_t wrapper_address,
    const std::uint8_t interrupt) {
    if (state_ != MillenniumDosTitleInitializationState::awaiting_entry
        || sequence != last_sequence_ + 1 || entry_address != 0x1b80
        || call_address != 0x1b95 || wrapper_address != 0x0122
        || interrupt != 0x91) {
        throw std::runtime_error("Detached Millennium DOS title initialization");
    }

    effects_ = {
        {0x1b80, "DS", child_code_segment_},
        {0x1b82, "ES", child_code_segment_},
        {0x1b84, "AX", child_code_segment_},
        {0x1b86, "SS", child_code_segment_},
        {0x1b88, "AX", 0xda00},
        {0x1b8b, "SP", 0xda00},
        {0x1b8d, "AX", 0x0000},
        {0x1b90, "ES", child_code_segment_},
        {0x1b92, "BX", 0x1ac4},
    };
    boundary_ = {call_address, wrapper_address, 0x0127, interrupt, 0x0000,
        child_code_segment_, 0x1ac4, false, false};
    last_sequence_ = sequence;
    state_ = MillenniumDosTitleInitializationState::private_interrupt_result_boundary;
}

void MillenniumDosTitleInitializationSession::
record_eon_virtual_vga_private_int91_return(
    const std::uint64_t sequence, const std::uint64_t expected_generation,
    const MillenniumDosVideoDriverKind driver_kind,
    const MillenniumDosVirtualVgaEonPrivateInt91Return& result) {
    const auto expected_ax = driver_kind == MillenniumDosVideoDriverKind::mcga
        ? std::uint16_t{0x0101} : std::uint16_t{0x0401};
    const auto expected_driver_offset = driver_kind == MillenniumDosVideoDriverKind::mcga
        ? std::uint16_t{0x00ac} : std::uint16_t{0x008a};
    const auto valid_second_store = driver_kind == MillenniumDosVideoDriverKind::ega640
        ? result.second_driver_store
            == std::optional<std::pair<std::uint16_t, std::uint8_t>>{{0x0192, 0}}
        : !result.second_driver_store;
    if (state_ != MillenniumDosTitleInitializationState::private_interrupt_result_boundary
        || sequence <= last_sequence_ || expected_generation == 0
        || result.generation != expected_generation
        || result.provenance
            != MillenniumDosPrivateInt91EonProvenance::eon_virtual_vga_count_one_path
        || !result.count_one_path_only || result.original_bios_observed
        || result.observer_api_advanced
        || boundary_.call_address != 0x1b95 || boundary_.wrapper_address != 0x0122
        || boundary_.interrupt_address != 0x0127 || boundary_.interrupt != 0x91
        || boundary_.function != 0 || boundary_.record_segment != child_code_segment_
        || boundary_.record_offset != 0x1ac4 || boundary_.result_observed
        || result.driver_return_ax != expected_ax || result.driver_return_flags != 0x0202
        || result.startup_flags != 0x0202 || result.wrapper_return_address != 0x1b98
        || result.selected_mode_callee != 0x1ac6 || result.next_request_ax != 0x0004
        || result.next_request_bx != 0x1ac5 || result.next_interrupt_address != 0x0127
        || result.next_request_flags != 0x0246
        || result.next_wrapper_return_address != 0x1ad1
        || result.caller_word_1a9c != expected_ax
        || result.caller_byte_1aaa != static_cast<std::uint8_t>(expected_ax >> 8U)
        || result.caller_byte_0107 != static_cast<std::uint8_t>(expected_ax >> 8U)
        || result.caller_word_1aa0 != 0xda00
        || result.driver_store_offset != expected_driver_offset
        || result.driver_store_value != 1 || !valid_second_store
        || eon_private_int91_return_) {
        throw std::runtime_error(
            "Detached or unsupported Eon virtual-VGA private INT $91 return");
    }

    // Keep this result distinct from observed_ax_/observed_flags_. The caller
    // has already committed the same exact Eon-owned writes in its atomic
    // runtime-memory batch; these effects keep the session checkpoint aligned.
    memory_effects_.insert(memory_effects_.end(), {
        {0x1b98, 0x1a9c, MillenniumDosTitleInitializationEffectWidth::word,
            result.driver_return_ax},
        {0x1b9e, 0x1aaa, MillenniumDosTitleInitializationEffectWidth::byte,
            static_cast<std::uint8_t>(result.driver_return_ax >> 8U)},
        {0x1ba2, 0x0107, MillenniumDosTitleInitializationEffectWidth::byte,
            static_cast<std::uint8_t>(result.driver_return_ax >> 8U)},
        {0x1ba5, 0x1aa0, MillenniumDosTitleInitializationEffectWidth::word,
            0xda00}});
    selected_mode_ = static_cast<std::uint8_t>(result.driver_return_ax >> 8U);
    selected_call_address_ = selected_mode_ == 1 ? 0x1bad : 0x1bb2;
    selected_call_target_ = selected_mode_ == 1 ? 0x1ac6 : 0x1ada;
    eon_private_int91_return_ = result;
    eon_private_int91_return_sequence_ = sequence;
    last_sequence_ = sequence;
}

MillenniumDosTitleInitializationCheckpoint
MillenniumDosTitleInitializationSession::checkpoint() const {
    return {state_,last_sequence_,child_code_segment_,effects_,memory_effects_,
        boundary_,observed_ax_,observed_flags_,selected_mode_,
        selected_call_address_,selected_call_target_,selected_callee_boundary_,
        selected_callee_observed_ax_,selected_callee_observed_flags_,
        selected_followup_call_address_,selected_followup_call_target_,
        bios_boundary_,bios_results_,palette_writes_,title_main_call_address_,
        title_main_call_target_,dos_boundary_,dos_results_,dos_file_results_,
        dos_vector_results_,setup_bios_boundary_,setup_bios_results_,
        eon_setup_bios_policy_results_,
        far_read_boundary_,far_word_observations_,far_single_word_observations_,far_byte_boundary_,far_byte_observations_,eon_owned_far_read_sequences_,failure_address_,
        continuation_address_,post_video_observed_ax_,post_video_observed_flags_,
        graphics_record_observed_ax_,graphics_record_observed_flags_,
        post_descriptor_observed_ax_,post_descriptor_observed_flags_,
        post_descriptor_observed_record_,title_library_cursor_,title_library_segment_,
        title_library_first_read_count_,title_library_read_index_,
        eon_timer_vector_policy_applied_, eon_keyboard_vector_policy_applied_,
        eon_keyboard_vector_restore_completed_,
        eon_title_exit_code_initialized_, eon_title_cleanup_stack_pointer_,
        eon_mouse_reset_completed_, eon_mouse_reset_ax_,
        eon_mouse_reset_button_count_,
        eon_title_exit_timer_vector_restored_,
        eon_title_exit_dos_interrupt_ax_,
        eon_private_int91_return_
            ? std::optional{eon_private_int91_return_->driver_return_ax} : std::nullopt,
        eon_private_int91_return_
            ? std::optional{eon_private_int91_return_->driver_return_flags} : std::nullopt,
        eon_private_int91_return_
            ? std::optional{eon_private_int91_return_->generation} : std::nullopt,
        eon_post_video_function_nineteen_, eon_p00_payload_decoded_,
        eon_p00_output_segment_, eon_p00_output_offset_, eon_p00_pixel_count_,
        eon_p00_pixels_sha256_, selected_mode_, descriptor_loop_iteration_,
        descriptor_loop_owned_, eon_planar_output_present_,
        eon_planar_output_segment_, eon_planar_output_offset_,
        eon_planar_transform_width_, eon_planar_transform_height_,
        eon_planar_plane_stride_, eon_planar_output_byte_count_,
        eon_planar_descriptor_iteration_, eon_planar_lookup_file_offset_,
        eon_planar_output_sha256_, eon_planar_outputs_, eon_ega_retrace_result_,
        eon_ega_draw_caller_, eon_ega_draw_rows_,
        eon_ega_loading_glyphs_, eon_loading_string_next_glyph_index_,
        eon_draw_outer_cx_initial_, eon_draw_outer_cx_remaining_,
        eon_draw_outer_pass_count_, eon_draw_outer_loop_completed_, eon_mcga_function_nineteen_,
        eon_mcga_retrace_result_, eon_mcga_draw_prefix_, eon_mcga_dispatch_setup_, eon_mcga_helper_,
        eon_mcga_draw_, eon_mcga_draw_bytes_, eon_mcga_loop_tail_,
        eon_mcga_completed_rows_, eon_mcga_completed_passes_};
}

} // namespace eon

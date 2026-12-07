#include "engine/millennium_dos_video_function_six_ega_lookup_session.hpp"

#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosVideoFunctionSixEgaLookupSession::MillenniumDosVideoFunctionSixEgaLookupSession(
    const std::span<const std::uint8_t> english_ega_driver,
    const std::uint16_t ax, const std::uint16_t bx, const std::uint16_t dx,
    const MillenniumDosVideoDataSegment ds, const std::uint16_t ss,
    const std::uint16_t call_sp, const bool dx_is_known)
    : initial_ax_(ax), initial_bx_(bx), initial_dx_(dx), ax_(ax), bx_(bx), dx_(dx),
      ds_(ds), ss_(ss), helper_sp_(static_cast<std::uint16_t>(call_sp - 2U)),
      dx_is_known_(dx_is_known) {
    constexpr std::size_t offset = 0x0678;
    constexpr std::size_t span_size = 0x1f;
    if (english_ega_driver.size() != 4'632
        || to_hex(sha256(english_ega_driver))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
        || english_ega_driver.size() - offset < span_size
        || to_hex(sha256(english_ega_driver.subspan(offset, span_size)))
            != "15544c1ae33a631e03b85114ae99df98acbca27cf43e8bcb0c72d1031da07a04") {
        throw std::runtime_error("Unsupported English EGA640 function-six lookup helper");
    }
    const auto profile = parse_millennium_dos_video_driver(
        english_ega_driver, MillenniumDosVideoDriverKind::ega640);
    if (profile.function_six_address != 0x08a6) {
        throw std::runtime_error("Unexpected EGA640 function-six entry");
    }
}

std::optional<MillenniumDosVideoFunctionSixEgaLookupStackEffect>
MillenniumDosVideoFunctionSixEgaLookupSession::call_boundary() const {
    if (state_ != MillenniumDosVideoFunctionSixEgaLookupState::awaiting_call_push)
        return std::nullopt;
    return MillenniumDosVideoFunctionSixEgaLookupStackEffect{
        last_sequence_ + 1U, 0x0917, ss_, helper_sp_, 0x091a};
}

std::optional<MillenniumDosVideoFunctionSixEgaLookupByteRead>
MillenniumDosVideoFunctionSixEgaLookupSession::threshold_boundary() const {
    if (state_ != MillenniumDosVideoFunctionSixEgaLookupState::awaiting_threshold)
        return std::nullopt;
    return MillenniumDosVideoFunctionSixEgaLookupByteRead{
        last_sequence_ + 1U, 0x0678, ds_, 0x008a, 0};
}

std::optional<MillenniumDosVideoFunctionSixEgaLookupByteRead>
MillenniumDosVideoFunctionSixEgaLookupSession::xlat_boundary() const {
    if (state_ != MillenniumDosVideoFunctionSixEgaLookupState::awaiting_xlat_byte)
        return std::nullopt;
    return MillenniumDosVideoFunctionSixEgaLookupByteRead{
        last_sequence_ + 1U, 0x0682, ds_,
        static_cast<std::uint16_t>(0x008eU + (initial_ax_ & 0x00ffU)), 0};
}

std::optional<MillenniumDosVideoFunctionSixEgaLookupRead>
MillenniumDosVideoFunctionSixEgaLookupSession::table_boundary() const {
    const bool first = state_ == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_table_word_zero;
    const bool second = state_ == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_table_word_two;
    if (!first && !second) return std::nullopt;
    return MillenniumDosVideoFunctionSixEgaLookupRead{
        last_sequence_ + 1U, static_cast<std::uint16_t>(first ? 0x068e : 0x0690), ds_,
        static_cast<std::uint16_t>(table_offset_ + (second ? 2U : 0U)), 0};
}

std::optional<MillenniumDosVideoFunctionSixEgaLookupStackEffect>
MillenniumDosVideoFunctionSixEgaLookupSession::stack_boundary() const {
    if (state_ == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_bx_push) {
        return MillenniumDosVideoFunctionSixEgaLookupStackEffect{
            last_sequence_ + 1U, 0x067e, ss_,
            static_cast<std::uint16_t>(helper_sp_ - 2U), initial_bx_};
    }
    if (state_ == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_bx_pop) {
        return MillenniumDosVideoFunctionSixEgaLookupStackEffect{
            last_sequence_ + 1U, 0x0693, ss_, helper_sp_, initial_bx_};
    }
    if (state_ == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_ret) {
        return MillenniumDosVideoFunctionSixEgaLookupStackEffect{
            last_sequence_ + 1U, static_cast<std::uint16_t>(
                carry_ && table_reads_.empty() ? 0x0696 : 0x0694),
            ss_, helper_sp_, 0x091a};
    }
    return std::nullopt;
}

void MillenniumDosVideoFunctionSixEgaLookupSession::observe_call_push(
    const MillenniumDosVideoFunctionSixEgaLookupStackEffect& push) {
    const auto expected = call_boundary();
    if (!expected || push != *expected)
        throw std::runtime_error("EGA640 function-six lookup CALL stack write mismatch");
    last_sequence_ = push.sequence;
    stack_effects_.push_back(push);
    state_ = MillenniumDosVideoFunctionSixEgaLookupState::awaiting_threshold;
}

void MillenniumDosVideoFunctionSixEgaLookupSession::observe_bx_push(
    const MillenniumDosVideoFunctionSixEgaLookupStackEffect& push) {
    const auto expected = stack_boundary();
    if (state_ != MillenniumDosVideoFunctionSixEgaLookupState::awaiting_bx_push
        || !expected || push != *expected)
        throw std::runtime_error("EGA640 function-six lookup PUSH BX stack write mismatch");
    last_sequence_ = push.sequence;
    helper_sp_ = push.offset;
    stack_effects_.push_back(push);
    state_ = MillenniumDosVideoFunctionSixEgaLookupState::awaiting_xlat_byte;
}

void MillenniumDosVideoFunctionSixEgaLookupSession::observe_byte_read(
    const MillenniumDosVideoFunctionSixEgaLookupByteRead& read) {
    if (state_ == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_threshold) {
        if (read.sequence != last_sequence_ + 1U || read.instruction_address != 0x0678
            || read.ds != ds_ || read.offset != 0x008a)
            throw std::runtime_error("EGA640 function-six lookup threshold read mismatch");
        last_sequence_ = read.sequence;
        if ((ax_ & 0x00ffU) >= read.value) {
            // JNC reaches STC at $0695; the helper returns with CF set.
            carry_ = true;
            state_ = MillenniumDosVideoFunctionSixEgaLookupState::awaiting_ret;
        } else {
            state_ = MillenniumDosVideoFunctionSixEgaLookupState::awaiting_bx_push;
        }
        return;
    }
    if (state_ != MillenniumDosVideoFunctionSixEgaLookupState::awaiting_xlat_byte
        || read.sequence != last_sequence_ + 1U || read.instruction_address != 0x0682
        || read.ds != ds_
        || read.offset != static_cast<std::uint16_t>(0x008eU + (initial_ax_ & 0x00ffU)))
        throw std::runtime_error("EGA640 function-six lookup XLAT read mismatch");
    last_sequence_ = read.sequence;
    const auto signed_index = static_cast<std::int16_t>(static_cast<std::int8_t>(read.value));
    ax_ = static_cast<std::uint16_t>(signed_index);
    ax_ = static_cast<std::uint16_t>(ax_ << 1U);
    ax_ = static_cast<std::uint16_t>(ax_ << 1U);
    bx_ = ax_;
    const auto sum = static_cast<std::uint32_t>(bx_) + 0x006eU;
    bx_ = static_cast<std::uint16_t>(sum);
    carry_ = sum > 0xffffU;
    table_offset_ = bx_;
    state_ = MillenniumDosVideoFunctionSixEgaLookupState::awaiting_table_word_zero;
}

void MillenniumDosVideoFunctionSixEgaLookupSession::observe_table_read(
    const MillenniumDosVideoFunctionSixEgaLookupRead& read) {
    const auto expected = table_boundary();
    if (!expected || read.sequence != expected->sequence
        || read.instruction_address != expected->instruction_address
        || read.ds != expected->ds || read.offset != expected->offset)
        throw std::runtime_error("EGA640 function-six lookup table read mismatch");
    last_sequence_ = read.sequence;
    table_reads_.push_back(read);
    if (state_ == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_table_word_zero) {
        ax_ = read.value;
        state_ = MillenniumDosVideoFunctionSixEgaLookupState::awaiting_table_word_two;
    } else {
        dx_ = read.value;
        state_ = MillenniumDosVideoFunctionSixEgaLookupState::awaiting_bx_pop;
    }
}

void MillenniumDosVideoFunctionSixEgaLookupSession::observe_stack_effect(
    const MillenniumDosVideoFunctionSixEgaLookupStackEffect& effect) {
    const auto expected = stack_boundary();
    if (!expected || effect != *expected)
        throw std::runtime_error("EGA640 function-six lookup stack read mismatch");
    last_sequence_ = effect.sequence;
    stack_effects_.push_back(effect);
    if (state_ == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_bx_pop) {
        bx_ = effect.value;
        helper_sp_ = static_cast<std::uint16_t>(helper_sp_ + 2U);
        state_ = MillenniumDosVideoFunctionSixEgaLookupState::awaiting_ret;
        return;
    }
    helper_sp_ = static_cast<std::uint16_t>(helper_sp_ + 2U);
    finish(effect.value);
}

void MillenniumDosVideoFunctionSixEgaLookupSession::finish(const std::uint16_t return_ip) {
    outcome_ = MillenniumDosVideoFunctionSixEgaLookupOutcome{
        initial_ax_, initial_bx_, initial_dx_, ax_, bx_, dx_, helper_sp_, dx_is_known_,
        carry_, return_ip,
        table_reads_.empty() ? std::nullopt : std::optional<std::uint16_t>{table_offset_},
        table_reads_, stack_effects_};
    state_ = MillenniumDosVideoFunctionSixEgaLookupState::complete;
}

} // namespace eon

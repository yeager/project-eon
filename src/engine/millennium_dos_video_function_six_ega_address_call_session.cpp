#include "engine/millennium_dos_video_function_six_ega_address_call_session.hpp"

#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosVideoFunctionSixEgaAddressCallSession::
MillenniumDosVideoFunctionSixEgaAddressCallSession(
    const std::span<const std::uint8_t> english_ega_driver,
    const MillenniumDosVideoFunctionSixEgaPrepareOutcome& prepared)
    : ss_(prepared.stack_writes[1].segment),
      call_sp_(static_cast<std::uint16_t>(prepared.stack_writes[1].offset - 2U)),
      last_sequence_(prepared.reads.empty() ? 0 : prepared.reads.back().sequence) {
    static_cast<void>(parse_millennium_dos_video_driver(
        english_ega_driver, MillenniumDosVideoDriverKind::ega640));
    constexpr std::size_t call_offset = 0x0908;
    constexpr std::size_t call_size = 3;
    if (english_ega_driver.size() - call_offset < call_size
        || to_hex(sha256(english_ega_driver.subspan(call_offset, call_size)))
            != "7e1cb43c7f70a40f329aa06de63a54a1eaba7ad1dcea4a8a6ebc332e5a375a11"
        || prepared.call_instruction_address != 0x0908
        || prepared.reads.size() != 9
        || prepared.address_helper_ax_input != prepared.reads[7].value
        || prepared.address_helper_di_input != prepared.reads[8].value
        || prepared.stack_writes[0].segment != ss_
        || prepared.stack_writes[0].offset
            != static_cast<std::uint16_t>(prepared.stack_writes[1].offset + 2U)) {
        throw std::runtime_error("Unsupported or detached EGA640 function-six address-helper CALL");
    }
    registers_ = MillenniumDosVideoFunctionSixEgaAddressSession(english_ega_driver)
        .evaluate(prepared.address_helper_ax_input, prepared.address_helper_di_input);
}

std::optional<MillenniumDosVideoFunctionSixEgaAddressCallStackEffect>
MillenniumDosVideoFunctionSixEgaAddressCallSession::call_boundary() const {
    if (state_ != MillenniumDosVideoFunctionSixEgaAddressCallState::awaiting_call_push)
        return std::nullopt;
    return MillenniumDosVideoFunctionSixEgaAddressCallStackEffect{
        last_sequence_ + 1U, 0x0908, ss_, call_sp_, 0x090b};
}

std::optional<MillenniumDosVideoFunctionSixEgaAddressCallStackEffect>
MillenniumDosVideoFunctionSixEgaAddressCallSession::ret_boundary() const {
    if (state_ != MillenniumDosVideoFunctionSixEgaAddressCallState::awaiting_helper_ret)
        return std::nullopt;
    return MillenniumDosVideoFunctionSixEgaAddressCallStackEffect{
        last_sequence_ + 1U, 0x029a, ss_, call_sp_, 0x090b};
}

void MillenniumDosVideoFunctionSixEgaAddressCallSession::observe_call_push(
    const MillenniumDosVideoFunctionSixEgaAddressCallStackEffect& push) {
    const auto expected = call_boundary();
    if (!expected || push != *expected) {
        throw std::runtime_error("EGA640 function-six CALL $027a stack write mismatch");
    }
    last_sequence_ = push.sequence;
    call_push_ = push;
    state_ = MillenniumDosVideoFunctionSixEgaAddressCallState::awaiting_helper_ret;
}

void MillenniumDosVideoFunctionSixEgaAddressCallSession::observe_helper_ret(
    const MillenniumDosVideoFunctionSixEgaAddressCallStackEffect& read) {
    const auto expected = ret_boundary();
    if (!expected || read != *expected || !call_push_) {
        throw std::runtime_error("EGA640 function-six helper $027a RET read mismatch");
    }
    last_sequence_ = read.sequence;
    outcome_ = MillenniumDosVideoFunctionSixEgaAddressCallOutcome{
        *call_push_, read, registers_, static_cast<std::uint16_t>(call_sp_ + 2U)};
    state_ = MillenniumDosVideoFunctionSixEgaAddressCallState::complete;
}

} // namespace eon

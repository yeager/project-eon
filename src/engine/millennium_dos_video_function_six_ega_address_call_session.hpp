#pragma once

#include "engine/millennium_dos_video_function_six_ega_prepare_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_address_session.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumDosVideoFunctionSixEgaAddressCallStackEffect {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    std::uint16_t ss = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaAddressCallStackEffect&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaAddressCallOutcome {
    MillenniumDosVideoFunctionSixEgaAddressCallStackEffect call_push;
    MillenniumDosVideoFunctionSixEgaAddressCallStackEffect helper_ret_read;
    MillenniumDosVideoFunctionSixEgaAddressOutcome registers;
    std::uint16_t final_sp = 0;
};

enum class MillenniumDosVideoFunctionSixEgaAddressCallState {
    awaiting_call_push,
    awaiting_helper_ret,
    complete,
};

// Connects the prepared $0908 CALL to the hash-bound $027a arithmetic and
// its $029a RET. The near-call stack write/read are explicit typed inputs.
class MillenniumDosVideoFunctionSixEgaAddressCallSession final {
public:
    MillenniumDosVideoFunctionSixEgaAddressCallSession(
        std::span<const std::uint8_t> english_ega_driver,
        const MillenniumDosVideoFunctionSixEgaPrepareOutcome& prepared);

    [[nodiscard]] MillenniumDosVideoFunctionSixEgaAddressCallState state() const noexcept {
        return state_;
    }
    [[nodiscard]] std::uint64_t next_sequence() const noexcept { return last_sequence_ + 1U; }
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaAddressCallStackEffect>
    call_boundary() const;
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaAddressCallStackEffect>
    ret_boundary() const;
    [[nodiscard]] const std::optional<MillenniumDosVideoFunctionSixEgaAddressCallOutcome>&
    outcome() const noexcept { return outcome_; }

    void observe_call_push(const MillenniumDosVideoFunctionSixEgaAddressCallStackEffect& push);
    void observe_helper_ret(const MillenniumDosVideoFunctionSixEgaAddressCallStackEffect& read);

private:
    MillenniumDosVideoFunctionSixEgaAddressOutcome registers_;
    std::uint16_t ss_ = 0;
    std::uint16_t call_sp_ = 0;
    std::uint64_t last_sequence_ = 0;
    MillenniumDosVideoFunctionSixEgaAddressCallState state_ =
        MillenniumDosVideoFunctionSixEgaAddressCallState::awaiting_call_push;
    std::optional<MillenniumDosVideoFunctionSixEgaAddressCallStackEffect> call_push_;
    std::optional<MillenniumDosVideoFunctionSixEgaAddressCallOutcome> outcome_;
};

} // namespace eon

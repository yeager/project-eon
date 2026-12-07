#pragma once

#include "engine/millennium_dos_video_function_six_mcga_table_session.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

struct MillenniumDosVideoFunctionSixEgaLookupStackEffect {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    std::uint16_t ss = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaLookupStackEffect&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaLookupRead {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    MillenniumDosVideoDataSegment ds;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaLookupRead&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaLookupByteRead {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    MillenniumDosVideoDataSegment ds;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaLookupByteRead&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaLookupOutcome {
    std::uint16_t initial_ax = 0;
    std::uint16_t initial_bx = 0;
    std::uint16_t initial_dx = 0;
    std::uint16_t final_ax = 0;
    std::uint16_t final_bx = 0;
    std::uint16_t final_dx = 0;
    std::uint16_t final_sp = 0;
    bool dx_is_known = true;
    bool carry = false;
    std::uint16_t return_ip = 0;
    std::optional<std::uint16_t> table_offset;
    std::vector<MillenniumDosVideoFunctionSixEgaLookupRead> table_reads;
    std::vector<MillenniumDosVideoFunctionSixEgaLookupStackEffect> stack_effects;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaLookupOutcome&) const = default;
};

enum class MillenniumDosVideoFunctionSixEgaLookupState {
    awaiting_call_push,
    awaiting_threshold,
    awaiting_bx_push,
    awaiting_xlat_byte,
    awaiting_table_word_zero,
    awaiting_table_word_two,
    awaiting_bx_pop,
    awaiting_ret,
    complete,
};

// Replays only the hash-bound EGA640 [$0678,$0697) lookup helper. Reads and
// stack effects remain explicit inputs; no EGA memory or display effect is
// inferred. The expected caller is the function-$06 CALL at $0917.
class MillenniumDosVideoFunctionSixEgaLookupSession final {
public:
    MillenniumDosVideoFunctionSixEgaLookupSession(
        std::span<const std::uint8_t> english_ega_driver,
        std::uint16_t ax, std::uint16_t bx, std::uint16_t dx,
        MillenniumDosVideoDataSegment ds, std::uint16_t ss, std::uint16_t call_sp,
        bool dx_is_known = true);

    [[nodiscard]] MillenniumDosVideoFunctionSixEgaLookupState state() const noexcept { return state_; }
    [[nodiscard]] std::uint64_t next_sequence() const noexcept { return last_sequence_ + 1U; }
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaLookupStackEffect> call_boundary() const;
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaLookupByteRead> threshold_boundary() const;
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaLookupByteRead> xlat_boundary() const;
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaLookupRead> table_boundary() const;
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaLookupStackEffect> stack_boundary() const;
    [[nodiscard]] const std::optional<MillenniumDosVideoFunctionSixEgaLookupOutcome>& outcome() const noexcept {
        return outcome_;
    }

    void observe_call_push(const MillenniumDosVideoFunctionSixEgaLookupStackEffect& push);
    void observe_bx_push(const MillenniumDosVideoFunctionSixEgaLookupStackEffect& push);
    void observe_byte_read(const MillenniumDosVideoFunctionSixEgaLookupByteRead& read);
    void observe_table_read(const MillenniumDosVideoFunctionSixEgaLookupRead& read);
    void observe_stack_effect(const MillenniumDosVideoFunctionSixEgaLookupStackEffect& effect);

private:
    void finish(std::uint16_t return_ip);

    std::uint16_t initial_ax_ = 0;
    std::uint16_t initial_bx_ = 0;
    std::uint16_t initial_dx_ = 0;
    std::uint16_t ax_ = 0;
    std::uint16_t bx_ = 0;
    std::uint16_t dx_ = 0;
    MillenniumDosVideoDataSegment ds_;
    std::uint16_t ss_ = 0;
    std::uint16_t helper_sp_ = 0;
    std::uint64_t last_sequence_ = 0;
    bool carry_ = false;
    bool dx_is_known_ = true;
    std::uint16_t table_offset_ = 0;
    MillenniumDosVideoFunctionSixEgaLookupState state_ =
        MillenniumDosVideoFunctionSixEgaLookupState::awaiting_call_push;
    std::vector<MillenniumDosVideoFunctionSixEgaLookupRead> table_reads_;
    std::vector<MillenniumDosVideoFunctionSixEgaLookupStackEffect> stack_effects_;
    std::optional<MillenniumDosVideoFunctionSixEgaLookupOutcome> outcome_;
};

} // namespace eon

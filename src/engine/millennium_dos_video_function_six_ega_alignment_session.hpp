#pragma once

#include "engine/millennium_dos_video_function_six_ega_lookup_session.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

struct MillenniumDosVideoFunctionSixEgaAlignmentRead {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    std::uint16_t es = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaAlignmentRead&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaAlignmentByteWrite {
    std::uint16_t instruction_address = 0;
    std::uint16_t cs = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaAlignmentByteWrite&) const = default;
};

enum class MillenniumDosVideoFunctionSixEgaAlignmentEndpoint {
    carry_cleanup,
    aligned_setup_boundary,
    unaligned_route,
};

struct MillenniumDosVideoFunctionSixEgaAlignmentOutcome {
    MillenniumDosVideoFunctionSixEgaAlignmentEndpoint endpoint =
        MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary;
    std::uint16_t next_instruction_address = 0;
    std::uint16_t final_di = 0;
    std::uint16_t stack_adjustment = 0;
    std::vector<MillenniumDosVideoFunctionSixEgaAlignmentRead> reads;
    std::optional<MillenniumDosVideoFunctionSixEgaAlignmentByteWrite> first_mask_write;
    std::optional<MillenniumDosVideoFunctionSixEgaAlignmentByteWrite> second_mask_write;
};

enum class MillenniumDosVideoFunctionSixEgaAlignmentState {
    awaiting_x,
    awaiting_width_low,
    awaiting_y,
    complete,
};

// Replays EGA640 function-$06 from the $091a return through the aligned or
// unaligned branch at $0959/$0a5d. CS writes are reported as intents; this
// session does not apply memory or VGA effects.
class MillenniumDosVideoFunctionSixEgaAlignmentSession final {
public:
    MillenniumDosVideoFunctionSixEgaAlignmentSession(
        std::span<const std::uint8_t> english_ega_driver,
        const MillenniumDosVideoFunctionSixEgaLookupOutcome& lookup,
        std::uint16_t descriptor_es, std::uint16_t descriptor_bx,
        std::uint16_t cs, std::uint16_t incoming_di);

    [[nodiscard]] MillenniumDosVideoFunctionSixEgaAlignmentState state() const noexcept { return state_; }
    [[nodiscard]] std::uint64_t next_sequence() const noexcept { return last_sequence_ + 1U; }
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaAlignmentRead> boundary() const;
    [[nodiscard]] const std::optional<MillenniumDosVideoFunctionSixEgaAlignmentOutcome>&
    outcome() const noexcept { return outcome_; }
    void observe_read(const MillenniumDosVideoFunctionSixEgaAlignmentRead& read);

private:
    std::uint16_t descriptor_es_ = 0;
    std::uint16_t descriptor_bx_ = 0;
    std::uint16_t cs_ = 0;
    std::uint16_t di_ = 0;
    std::uint16_t ax_ = 0;
    std::uint64_t last_sequence_ = 0;
    std::uint8_t x_ = 0;
    std::uint8_t first_mask_ = 0;
    std::uint8_t second_mask_ = 0;
    std::vector<MillenniumDosVideoFunctionSixEgaAlignmentRead> reads_;
    MillenniumDosVideoFunctionSixEgaAlignmentState state_ =
        MillenniumDosVideoFunctionSixEgaAlignmentState::awaiting_x;
    std::optional<MillenniumDosVideoFunctionSixEgaAlignmentOutcome> outcome_;
};

} // namespace eon

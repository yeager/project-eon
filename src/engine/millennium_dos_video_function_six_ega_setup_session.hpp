#pragma once

#include "engine/millennium_dos_video_function_six_ega_alignment_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_prepare_session.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

struct MillenniumDosVideoFunctionSixEgaSetupOutcome {
    std::uint16_t destination_segment = 0;
    std::uint16_t source_segment = 0;
    std::uint16_t source_offset = 0;
    std::uint16_t source_row_offset = 0;
    std::uint16_t source_stride = 0;
    std::uint16_t destination_offset = 0;
    std::uint16_t destination_row_advance = 0;
    std::uint16_t source_row_advance = 0;
    std::uint16_t copy_byte_count = 0;
    std::uint16_t source_width_groups = 0;
    std::uint16_t stack_pointer_before_popf = 0;
    std::uint16_t stack_pointer = 0;
    std::uint16_t saved_flags = 0;
    std::uint16_t next_instruction_address = 0;
    std::uint8_t first_mask = 0;
    std::uint8_t second_mask = 0;
    bool cleanup_path = false;
    bool popf_completed = false;
    bool driver_branch_byte_read = false;
    std::uint8_t driver_branch_byte = 0;
    std::vector<std::uint16_t> stack_words;
};

// Replays the hash-bound EGA640 aligned setup through POPF and the conditional
// entry branch. Stack and driver-local bytes are explicit inputs; no VGA
// register or planar-memory effect is inferred.
class MillenniumDosVideoFunctionSixEgaSetupSession final {
public:
    MillenniumDosVideoFunctionSixEgaSetupSession(
        std::span<const std::uint8_t> english_ega_driver,
        const MillenniumDosVideoFunctionSixEgaAlignmentOutcome& alignment,
        const MillenniumDosVideoFunctionSixEgaPrepareOutcome& prepared,
        std::uint16_t destination_segment, std::uint16_t initial_stack_pointer,
        std::uint16_t first_stack_word, std::uint16_t source_segment_stack_word,
        std::uint16_t width_groups_stack_word, std::uint16_t saved_flags,
        std::uint16_t popf_stack_word, std::optional<std::uint8_t> driver_branch_byte,
        std::uint8_t first_mask, std::uint8_t second_mask);

    [[nodiscard]] const MillenniumDosVideoFunctionSixEgaSetupOutcome& outcome() const noexcept {
        return outcome_;
    }

private:
    MillenniumDosVideoFunctionSixEgaSetupOutcome outcome_;
};

} // namespace eon

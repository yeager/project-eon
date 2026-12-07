#include "engine/millennium_dos_video_function_six_ega_setup_session.hpp"

#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosVideoFunctionSixEgaSetupSession::MillenniumDosVideoFunctionSixEgaSetupSession(
    const std::span<const std::uint8_t> english_ega_driver,
    const MillenniumDosVideoFunctionSixEgaAlignmentOutcome& alignment,
    const MillenniumDosVideoFunctionSixEgaPrepareOutcome& prepared,
    const std::uint16_t destination_segment, const std::uint16_t initial_stack_pointer,
    const std::uint16_t first_stack_word, const std::uint16_t source_segment_stack_word,
    const std::uint16_t width_groups_stack_word, const std::uint16_t saved_flags,
    const std::uint16_t popf_stack_word,
    const std::optional<std::uint8_t> driver_branch_byte,
    const std::uint8_t first_mask, const std::uint8_t second_mask) {
    constexpr std::size_t offset = 0x091a;
    constexpr std::size_t span_size = 0x80;
    if (english_ega_driver.size() != 4'632
        || to_hex(sha256(english_ega_driver))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
        || english_ega_driver.size() - offset < span_size
        || to_hex(sha256(english_ega_driver.subspan(offset, span_size)))
            != "b3fea4bcc79dc3533edc20e148b0edee22e92de736c8497ec8c4bc54c03068b6"
        || alignment.endpoint != MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary
        || alignment.next_instruction_address != 0x0959
        || initial_stack_pointer != 0xd9dc
        || prepared.source_segment != source_segment_stack_word
        || prepared.width_groups != width_groups_stack_word
        || alignment.reads.size() != 3U || popf_stack_word != saved_flags
        || (((saved_flags & 0x0040U) != 0) != driver_branch_byte.has_value())) {
        throw std::runtime_error("Unsupported or detached EGA640 aligned function-six setup");
    }

    const auto x_phase = static_cast<std::uint16_t>(alignment.reads.front().value & 3U);
    auto byte_width = static_cast<std::uint16_t>(first_stack_word + x_phase + 3U);
    byte_width = static_cast<std::uint16_t>(byte_width >> 2U);
    outcome_.destination_segment = destination_segment;
    outcome_.source_segment = source_segment_stack_word;
    outcome_.source_offset = prepared.source_buffer_offset;
    outcome_.source_row_offset = prepared.bp_source_row_offset;
    outcome_.source_stride = prepared.source_stride;
    outcome_.destination_offset = alignment.final_di;
    outcome_.source_width_groups = width_groups_stack_word;
    outcome_.stack_pointer_before_popf = static_cast<std::uint16_t>(initial_stack_pointer + 6U);
    outcome_.stack_pointer = static_cast<std::uint16_t>(outcome_.stack_pointer_before_popf + 2U);
    outcome_.saved_flags = saved_flags;
    outcome_.popf_completed = true;
    outcome_.driver_branch_byte_read = driver_branch_byte.has_value();
    outcome_.driver_branch_byte = driver_branch_byte.value_or(0);
    outcome_.first_mask = first_mask;
    outcome_.second_mask = second_mask;
    outcome_.stack_words = {first_stack_word, source_segment_stack_word,
        width_groups_stack_word};

    // CMP byte [CS:$01c6],1; CMC; SBB AX,0; JG $0990.
    // The aligned function-six mask comes from the explicit $01c6 input.
    const auto sbb_carry = second_mask >= 1U;
    const auto adjusted_ax = static_cast<std::uint16_t>(
        byte_width - static_cast<std::uint16_t>(sbb_carry ? 1U : 0U));
    if (adjusted_ax == 0 || adjusted_ax >= 0x8000U) {
        outcome_.cleanup_path = true;
        outcome_.first_mask = static_cast<std::uint8_t>(first_mask & second_mask);
        outcome_.second_mask = 0;
    } else {
        outcome_.copy_byte_count = adjusted_ax;
    }
    outcome_.destination_row_advance = static_cast<std::uint16_t>(
        0x50U - outcome_.copy_byte_count);
    outcome_.source_row_advance = static_cast<std::uint16_t>(
        width_groups_stack_word - outcome_.copy_byte_count);

    // POPF restores the ZF produced by OR AH,AH in the admitted prefix.
    // JNZ selects $09fe; otherwise TEST [CS:$0193],CH selects $099a/$09e0.
    if ((saved_flags & 0x0040U) == 0) {
        outcome_.next_instruction_address = 0x09fe;
    } else {
        outcome_.next_instruction_address = ((*driver_branch_byte & 0x01U) != 0)
            ? 0x099a : 0x09e0;
    }
}

} // namespace eon

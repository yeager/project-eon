#include "engine/millennium_dos_video_function_six_ega_alignment_session.hpp"

#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosVideoFunctionSixEgaAlignmentSession::MillenniumDosVideoFunctionSixEgaAlignmentSession(
    const std::span<const std::uint8_t> english_ega_driver,
    const MillenniumDosVideoFunctionSixEgaLookupOutcome& lookup,
    const std::uint16_t descriptor_es, const std::uint16_t descriptor_bx,
    const std::uint16_t cs, const std::uint16_t incoming_di)
    : descriptor_es_(descriptor_es), descriptor_bx_(descriptor_bx), cs_(cs),
      di_(incoming_di), ax_(lookup.final_ax),
      last_sequence_(lookup.stack_effects.empty() ? 0 : lookup.stack_effects.back().sequence) {
    constexpr std::size_t offset = 0x091a;
    constexpr std::size_t span_size = 0x3f;
    if (english_ega_driver.size() != 4'632
        || to_hex(sha256(english_ega_driver))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
        || english_ega_driver.size() - offset < span_size
        || to_hex(sha256(english_ega_driver.subspan(offset, span_size)))
            != "d490f193d033de16a62768c71e2fcd6b5d431c847b17bf3f15ba466f13aebc61"
        || lookup.return_ip != 0x091a) {
        throw std::runtime_error("Unsupported or detached EGA640 function-six alignment continuation");
    }
    if (lookup.carry) {
        outcome_ = MillenniumDosVideoFunctionSixEgaAlignmentOutcome{
            MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::carry_cleanup,
            0x09ec, di_, 8, {}, std::nullopt, std::nullopt};
        state_ = MillenniumDosVideoFunctionSixEgaAlignmentState::complete;
    }
}

std::optional<MillenniumDosVideoFunctionSixEgaAlignmentRead>
MillenniumDosVideoFunctionSixEgaAlignmentSession::boundary() const {
    if (state_ == MillenniumDosVideoFunctionSixEgaAlignmentState::awaiting_x)
        return MillenniumDosVideoFunctionSixEgaAlignmentRead{last_sequence_ + 1U,0x091e,
            descriptor_es_,static_cast<std::uint16_t>(descriptor_bx_ + 8U),0};
    if (state_ == MillenniumDosVideoFunctionSixEgaAlignmentState::awaiting_width_low)
        return MillenniumDosVideoFunctionSixEgaAlignmentRead{last_sequence_ + 1U,0x0930,
            descriptor_es_,static_cast<std::uint16_t>(descriptor_bx_ + 0x10U),0};
    if (state_ == MillenniumDosVideoFunctionSixEgaAlignmentState::awaiting_y)
        return MillenniumDosVideoFunctionSixEgaAlignmentRead{last_sequence_ + 1U,0x0944,
            descriptor_es_,static_cast<std::uint16_t>(descriptor_bx_ + 0x0cU),0};
    return std::nullopt;
}

void MillenniumDosVideoFunctionSixEgaAlignmentSession::observe_read(
    const MillenniumDosVideoFunctionSixEgaAlignmentRead& read) {
    const auto expected = boundary();
    if (!expected || read.sequence != expected->sequence
        || read.instruction_address != expected->instruction_address
        || read.es != expected->es || read.offset != expected->offset)
        throw std::runtime_error("EGA640 function-six alignment descriptor read mismatch");
    last_sequence_ = read.sequence;
    reads_.push_back(read);
    if (state_ == MillenniumDosVideoFunctionSixEgaAlignmentState::awaiting_x) {
        x_ = read.value;
        di_ = static_cast<std::uint16_t>(di_ + ax_);
        const auto shift = static_cast<unsigned>((x_ & 3U) * 2U);
        first_mask_ = static_cast<std::uint8_t>(0xffU >> shift);
        state_ = MillenniumDosVideoFunctionSixEgaAlignmentState::awaiting_width_low;
        return;
    }
    if (state_ == MillenniumDosVideoFunctionSixEgaAlignmentState::awaiting_width_low) {
        const auto shift = static_cast<unsigned>(((x_ & 3U) * 2U + read.value * 2U) & 6U);
        second_mask_ = static_cast<std::uint8_t>(~static_cast<std::uint8_t>(0xffU >> shift));
        state_ = MillenniumDosVideoFunctionSixEgaAlignmentState::awaiting_y;
        return;
    }
    const auto aligned = ((read.value ^ x_) & 3U) == 0;
    outcome_ = MillenniumDosVideoFunctionSixEgaAlignmentOutcome{
        aligned ? MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary
                : MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::unaligned_route,
        static_cast<std::uint16_t>(aligned ? 0x0959 : 0x0a5d), di_, 0, reads_,
        MillenniumDosVideoFunctionSixEgaAlignmentByteWrite{0x092d,cs_,0x01c5,first_mask_},
        MillenniumDosVideoFunctionSixEgaAlignmentByteWrite{0x0941,cs_,0x01c6,second_mask_}};
    state_ = MillenniumDosVideoFunctionSixEgaAlignmentState::complete;
}

} // namespace eon

#include "engine/millennium_dos_video_function_six_ega_register_select_session.hpp"

#include "data/sha256.hpp"

#include <bit>
#include <string>
#include <stdexcept>

namespace eon {

MillenniumDosVideoFunctionSixEgaRegisterSelectSession::
MillenniumDosVideoFunctionSixEgaRegisterSelectSession(
    const std::span<const std::uint8_t> english_ega_driver,
    const std::uint16_t descriptor_es, const std::uint16_t descriptor_bx,
    const std::uint16_t stack_ss, const std::uint16_t stack_sp)
    : descriptor_es_(descriptor_es), descriptor_bx_(descriptor_bx),
      stack_ss_(stack_ss), stack_sp_(stack_sp) {
    static_cast<void>(parse_millennium_dos_video_driver(
        english_ega_driver, MillenniumDosVideoDriverKind::ega640));
    constexpr std::size_t span_offset = 0x08be;
    constexpr std::size_t span_size = 0x11;
    if (span_offset > english_ega_driver.size()
        || english_ega_driver.size() - span_offset < span_size
        || to_hex(sha256(english_ega_driver.subspan(span_offset, span_size)))
            != "ec377e6f1dc21f69c18eb35c2c296b2710b79d1ed703dcd5bcb3ff037b3fa49f") {
        throw std::runtime_error("Unsupported English EGA640 function-six register-select prefix");
    }
}

std::optional<MillenniumDosVideoFunctionSixEgaByteRead>
MillenniumDosVideoFunctionSixEgaRegisterSelectSession::byte_boundary() const {
    if (state_ != MillenniumDosVideoFunctionSixEgaRegisterSelectState::awaiting_attribute_byte)
        return std::nullopt;
    return MillenniumDosVideoFunctionSixEgaByteRead{
        last_sequence_ + 1U, 0x08be, descriptor_es_,
        static_cast<std::uint16_t>(descriptor_bx_ + 0x12U), 0};
}

std::optional<MillenniumDosVideoFunctionSixEgaFlagsPush>
MillenniumDosVideoFunctionSixEgaRegisterSelectSession::flags_boundary() const {
    if (state_ != MillenniumDosVideoFunctionSixEgaRegisterSelectState::awaiting_flags_push)
        return std::nullopt;
    return MillenniumDosVideoFunctionSixEgaFlagsPush{
        last_sequence_ + 1U, 0x08c4, stack_ss_,
        static_cast<std::uint16_t>(stack_sp_ - 2U), 0};
}

void MillenniumDosVideoFunctionSixEgaRegisterSelectSession::observe_attribute_byte(
    const MillenniumDosVideoFunctionSixEgaByteRead& read) {
    const auto expected = byte_boundary();
    if (!expected || read.sequence != expected->sequence
        || read.instruction_address != expected->instruction_address
        || read.es != expected->es || read.offset != expected->offset) {
        throw std::runtime_error("EGA640 function-six attribute-byte read mismatch");
    }
    last_sequence_ = read.sequence;
    attribute_read_ = read;
    state_ = MillenniumDosVideoFunctionSixEgaRegisterSelectState::awaiting_flags_push;
}

void MillenniumDosVideoFunctionSixEgaRegisterSelectSession::observe_flags_push(
    const MillenniumDosVideoFunctionSixEgaFlagsPush& push) {
    const auto expected = flags_boundary();
    if (!expected || push.sequence != expected->sequence
        || push.instruction_address != expected->instruction_address
        || push.ss != expected->ss || push.offset != expected->offset
        || !attribute_read_) {
        throw std::runtime_error("EGA640 function-six PUSHF observation mismatch: got seq/pc/ss/sp="
            + std::to_string(push.sequence) + "/" + std::to_string(push.instruction_address)
            + "/" + std::to_string(push.ss) + "/" + std::to_string(push.offset)
            + (expected ? ", expected=" + std::to_string(expected->sequence) + "/"
                + std::to_string(expected->instruction_address) + "/"
                + std::to_string(expected->ss) + "/" + std::to_string(expected->offset)
                : ", no boundary"));
    }
    const auto value = attribute_read_->value;
    const bool parity_even = (std::popcount(value) & 1) == 0;
    constexpr std::uint16_t flag_cf = 0x0001;
    constexpr std::uint16_t flag_pf = 0x0004;
    constexpr std::uint16_t flag_zf = 0x0040;
    constexpr std::uint16_t flag_sf = 0x0080;
    constexpr std::uint16_t flag_of = 0x0800;
    if ((push.value & (flag_cf | flag_of)) != 0
        || ((push.value & flag_zf) != 0) != (value == 0)
        || ((push.value & flag_sf) != 0) != ((value & 0x80U) != 0)
        || ((push.value & flag_pf) != 0) != parity_even) {
        throw std::runtime_error("EGA640 function-six PUSHF flags disagree with OR AH,AH");
    }
    last_sequence_ = push.sequence;
    const auto ah = static_cast<std::uint8_t>(value << 3U);
    const auto port_value = static_cast<std::uint16_t>(
        (static_cast<std::uint32_t>(ah) << 8U) | 0x0003U);
    outcome_ = MillenniumDosVideoFunctionSixEgaRegisterSelectOutcome{
        *attribute_read_, push, last_sequence_ + 1U, 0x08ce, 0x03ce, port_value};
    state_ = MillenniumDosVideoFunctionSixEgaRegisterSelectState::port_write_boundary;
}

} // namespace eon

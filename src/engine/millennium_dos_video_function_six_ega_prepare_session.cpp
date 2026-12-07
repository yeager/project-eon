#include "engine/millennium_dos_video_function_six_ega_prepare_session.hpp"

#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {
namespace {

std::uint16_t field(const std::uint16_t base, const std::uint16_t displacement) {
    return static_cast<std::uint16_t>(base + displacement);
}

} // namespace

MillenniumDosVideoFunctionSixEgaPrepareSession::
MillenniumDosVideoFunctionSixEgaPrepareSession(
    const std::span<const std::uint8_t> english_ega_driver,
    const MillenniumDosVideoFunctionSixEgaRegisterSelectOutcome& register_select,
    const std::uint16_t descriptor_es, const std::uint16_t descriptor_bx,
    const std::uint16_t cs, const std::uint16_t ds, const std::uint16_t ss,
    const std::uint16_t initial_sp)
    : descriptor_es_(descriptor_es), descriptor_bx_(descriptor_bx),
      cs_(cs), ds_(ds), ss_(ss), initial_sp_(initial_sp),
      last_sequence_(register_select.port_write_sequence) {
    static_cast<void>(parse_millennium_dos_video_driver(
        english_ega_driver, MillenniumDosVideoDriverKind::ega640));
    MillenniumDosVideoFunctionSixEgaRegisterSelectSession verified_register_select(
        english_ega_driver, descriptor_es, descriptor_bx, ss, initial_sp);
    verified_register_select.observe_attribute_byte(register_select.attribute_read);
    verified_register_select.observe_flags_push(register_select.flags_push);
    constexpr std::size_t span_offset = 0x08cf;
    constexpr std::size_t span_size = 0x3c;
    if (english_ega_driver.size() - span_offset < span_size
        || to_hex(sha256(english_ega_driver.subspan(span_offset, span_size)))
            != "b6389f0d036f3ee18f49bfb7b829a3be53397b9c72a6389bccb29fc570eed3d5"
        || !verified_register_select.outcome()
        || *verified_register_select.outcome() != register_select) {
        throw std::runtime_error("Unsupported or detached EGA640 function-six prepare prefix");
    }
}

MillenniumDosVideoFunctionSixEgaMemoryRead
MillenniumDosVideoFunctionSixEgaPrepareSession::expected_read() const {
    const auto index = reads_.size();
    const auto source_offset = index > 1 ? reads_[1].value : std::uint16_t{0};
    const auto source_segment = index > 1 ? reads_[1].far_segment : std::uint16_t{0};
    const std::uint64_t sequence = last_sequence_ + 1U;
    switch (index) {
    case 0:
        return {sequence, 0x08cf, descriptor_es_, field(descriptor_bx_, 0x0c),
            MillenniumDosVideoFunctionSixEgaReadWidth::word, 0, 0};
    case 1:
        return {sequence, 0x08d9, descriptor_es_, descriptor_bx_,
            MillenniumDosVideoFunctionSixEgaReadWidth::far_pointer, 0, 0};
    case 2:
        return {sequence, 0x08dc, source_segment, field(source_offset, 4),
            MillenniumDosVideoFunctionSixEgaReadWidth::word, 0, 0};
    case 3:
        return {sequence, 0x08df, source_segment, field(source_offset, 2),
            MillenniumDosVideoFunctionSixEgaReadWidth::word, 0, 0};
    case 4:
        return {sequence, 0x08eb, source_segment, source_offset,
            MillenniumDosVideoFunctionSixEgaReadWidth::word, 0, 0};
    case 5:
        return {sequence, 0x08f3, descriptor_es_, field(descriptor_bx_, 0x0a),
            MillenniumDosVideoFunctionSixEgaReadWidth::word, 0, 0};
    case 6:
        return {sequence, 0x08fb, source_segment, field(source_offset, 6),
            MillenniumDosVideoFunctionSixEgaReadWidth::word, 0, 0};
    case 7:
        return {sequence, 0x0900, descriptor_es_, field(descriptor_bx_, 6),
            MillenniumDosVideoFunctionSixEgaReadWidth::word, 0, 0};
    case 8:
        return {sequence, 0x0904, descriptor_es_, field(descriptor_bx_, 8),
            MillenniumDosVideoFunctionSixEgaReadWidth::word, 0, 0};
    default:
        throw std::runtime_error("EGA640 function-six prepare has no further memory read");
    }
}

std::optional<MillenniumDosVideoFunctionSixEgaMemoryRead>
MillenniumDosVideoFunctionSixEgaPrepareSession::boundary() const {
    if (outcome_) return std::nullopt;
    return expected_read();
}

void MillenniumDosVideoFunctionSixEgaPrepareSession::observe_read(
    const MillenniumDosVideoFunctionSixEgaMemoryRead& read) {
    const auto expected = boundary();
    if (!expected || read.sequence != expected->sequence
        || read.instruction_address != expected->instruction_address
        || read.segment != expected->segment || read.offset != expected->offset
        || read.width != expected->width) {
        throw std::runtime_error("EGA640 function-six descriptor/source read mismatch");
    }
    if (read.width == MillenniumDosVideoFunctionSixEgaReadWidth::far_pointer
        && (read.value > 0xfff8U)) {
        throw std::runtime_error("EGA640 function-six source structure wraps at its far pointer");
    }
    last_sequence_ = read.sequence;
    reads_.push_back(read);
    if (reads_.size() == 9) finish();
}

void MillenniumDosVideoFunctionSixEgaPrepareSession::finish() {
    const auto descriptor_y = reads_[0].value;
    const auto source_offset = reads_[2].value;
    const auto source_segment = reads_[6].value;
    const auto source_height = reads_[4].value;
    const auto source_width = reads_[3].value;
    const auto source_stride = reads_[5].value;
    const auto width_groups = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(source_width + 3U) >> 2U);
    const auto image_bytes = static_cast<std::uint32_t>(width_groups) * source_height;
    const auto stride_product = static_cast<std::uint32_t>(width_groups) * source_stride;
    auto bp = static_cast<std::uint16_t>((descriptor_y >> 2U) + source_offset);
    bp = static_cast<std::uint16_t>(bp + static_cast<std::uint16_t>(stride_product));
    outcome_ = MillenniumDosVideoFunctionSixEgaPrepareOutcome{
        0x0908, cs_, ds_, bp, bp, source_offset, source_segment, source_height, source_width,
        width_groups, static_cast<std::uint16_t>(image_bytes), source_stride,
        static_cast<std::uint16_t>(stride_product >> 16U),
        {{{0x08f2, ss_, static_cast<std::uint16_t>(initial_sp_ - 4U), width_groups},
          {0x08fb, ss_, static_cast<std::uint16_t>(initial_sp_ - 6U), source_segment}}},
        {0x08ed, cs_, 0x01c3, static_cast<std::uint16_t>(image_bytes)},
        reads_[7].value, reads_[8].value, reads_};
}

} // namespace eon

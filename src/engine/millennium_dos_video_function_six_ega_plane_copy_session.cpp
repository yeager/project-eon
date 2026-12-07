#include "engine/millennium_dos_video_function_six_ega_plane_copy_session.hpp"

#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosVideoFunctionSixEgaPlaneCopySession::
MillenniumDosVideoFunctionSixEgaPlaneCopySession(
    const std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& source_memory,
    const std::uint16_t source_segment, const std::uint16_t source_offset,
    const std::uint16_t source_plane_stride, const std::uint16_t source_width_groups,
    const std::uint16_t source_row_advance, const std::uint16_t destination_segment,
    const std::uint16_t destination_offset, const std::uint16_t destination_row_advance,
    const std::uint16_t width_bytes, const std::uint16_t height,
    const std::uint8_t first_mask, const std::uint8_t second_mask,
    const std::uint8_t graphics_function, const std::uint16_t entry_address,
    const std::uint8_t plane_control_mask) {
    constexpr std::size_t entry = 0x099a;
    constexpr std::size_t span_size = 0x64;
    if (driver.size() != 4'632
        || to_hex(sha256(driver))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
        || driver.size() - entry < span_size
        || to_hex(sha256(driver.subspan(entry, span_size)))
            != "c0f57a5978263b18ff8afa15d7913d432d3b5560441aadf19c0f37198a00cf15"
        || source_segment == 0 || source_plane_stride == 0 || source_width_groups == 0
        || width_bytes == 0 || height == 0
        || static_cast<std::uint32_t>(source_row_advance) + width_bytes
            != source_width_groups
        || static_cast<std::uint32_t>(destination_row_advance) + width_bytes != 80U
        || destination_segment != 0xa000 || destination_offset >= 16'000U
        || first_mask != 0xffU || second_mask != 0 || graphics_function != 0
        || entry_address != 0x099a || plane_control_mask != 0x0fU) {
        throw std::runtime_error("Unsupported EGA640 full-byte four-plane copy state");
    }
    const auto first_row = static_cast<std::uint32_t>(destination_offset / 80U);
    const auto first_column = static_cast<std::uint32_t>(destination_offset % 80U);
    if (first_row + height > 200U || first_column + width_bytes > 80U) {
        throw std::runtime_error("EGA640 copy exceeds the native 640x200 plane surface");
    }
    const auto source_last = static_cast<std::uint32_t>(source_offset)
        + 3U * source_plane_stride
        + static_cast<std::uint32_t>(height - 1U) * source_width_groups + width_bytes;
    if (source_last > 0x10000U) {
        throw std::runtime_error("EGA640 source plane range wraps its DOS segment");
    }

    outcome_.destination_offset = destination_offset;
    outcome_.source_offset = source_offset;
    outcome_.source_plane_stride = source_plane_stride;
    outcome_.width_bytes = width_bytes;
    outcome_.height = height;
    outcome_.writes.reserve(static_cast<std::size_t>(width_bytes) * height * 4U);
    std::vector<std::uint8_t> copied;
    copied.reserve(outcome_.writes.capacity());

    // At $099a the saved CX is 0102h. Each $09e0 iteration shifts CH to the
    // next EGA map-mask bit; $0993 admits exactly the four bits in 0193h=0fh.
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        const auto plane_base = static_cast<std::uint32_t>(source_offset)
            + static_cast<std::uint32_t>(plane) * source_plane_stride;
        for (std::uint16_t row = 0; row < height; ++row) {
            const auto source_row = plane_base
                + static_cast<std::uint32_t>(row) * source_width_groups;
            const auto destination_row = static_cast<std::uint32_t>(destination_offset)
                + static_cast<std::uint32_t>(row) * 80U;
            for (std::uint16_t column = 0; column < width_bytes; ++column) {
                const auto value = source_memory.read_byte({
                    NativeRuntimeAddressSpace::dos_segmented,source_segment,
                    source_row + column});
                if (!value)
                    throw std::runtime_error("EGA640 source byte was not initialized in Eon memory");
                outcome_.writes.push_back({plane,
                    static_cast<std::uint16_t>(destination_row + column),*value});
                copied.push_back(*value);
            }
        }
    }
    outcome_.copied_source_sha256 = to_hex(sha256(copied));
}

} // namespace eon

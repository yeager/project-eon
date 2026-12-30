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
    const std::uint16_t copy_byte_count, const std::uint16_t height,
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
        || height == 0 || plane_control_mask > 0x0fU
        || destination_segment != 0xa000
        || (graphics_function != 0 && graphics_function != 0x18)
        || entry_address != 0x099a) {
        throw std::runtime_error("Unsupported EGA640 aligned plane-copy state");
    }
    // The aligned loop can emit one extra masked byte when X has a
    // nonzero phase. Its 16-bit source advance is then -1.
    const bool overlapping_source_edge = source_row_advance == 0xffffU
        && first_mask != 0xffU && second_mask != 0;
    if (destination_row_advance > 80U
        || (source_row_advance > source_width_groups && !overlapping_source_edge)) {
        throw std::runtime_error("EGA640 row advances exceed their bounded widths");
    }
    const auto rounded_width = static_cast<std::uint16_t>(80U - destination_row_advance);
    const auto source_row_span_bytes = static_cast<std::uint16_t>(source_width_groups - source_row_advance);
    const auto expected_copy_byte_count = static_cast<std::uint16_t>(
        rounded_width - (second_mask != 0 ? 1U : 0U));
    if (rounded_width == 0 || rounded_width != source_row_span_bytes
        || copy_byte_count != expected_copy_byte_count
        || (copy_byte_count == 0 && first_mask == 0xffU && second_mask == 0)) {
        throw std::runtime_error("EGA640 edge masks do not match the source and destination row spans");
    }
    const auto row_span_bytes = static_cast<std::uint16_t>(
        (copy_byte_count ? copy_byte_count : (first_mask != 0xffU ? 1U : 0U))
        + (second_mask != 0 ? 1U : 0U));
    const auto destination_stride = static_cast<std::uint32_t>(destination_row_advance) + row_span_bytes;
    const auto source_stride = static_cast<std::uint16_t>(source_row_advance + row_span_bytes);
    // The EGA aperture contains 64 KiB per plane. A caller can use it
    // outside the visible 200 rows, including for off-screen sprite work.
    // $09d5/$09d7 add the row advances after the MOVSBs. A final
    // masked byte can make the actual stride exceed the rounded width.
    const auto destination_end = static_cast<std::uint64_t>(destination_offset)
        + static_cast<std::uint64_t>(height - 1U) * destination_stride + row_span_bytes;
    if (destination_end > 0x10000U) {
        throw std::runtime_error("EGA640 copy exceeds the bounded plane aperture");
    }
    std::uint32_t last_enabled_plane = 0;
    bool any_plane_enabled = false;
    for (std::uint32_t plane = 0; plane < 4U; ++plane) {
        if ((plane_control_mask & (1U << plane)) != 0) {
            last_enabled_plane = plane;
            any_plane_enabled = true;
        }
    }
    if (any_plane_enabled) {
        const auto source_last = static_cast<std::uint64_t>(source_offset)
            + static_cast<std::uint64_t>(last_enabled_plane) * source_plane_stride
            + static_cast<std::uint64_t>(height - 1U) * source_stride
            + row_span_bytes;
        if (source_last > 0x10000U) {
            throw std::runtime_error("EGA640 source plane range wraps its DOS segment");
        }
    }

    outcome_.destination_offset = destination_offset;
    outcome_.source_offset = source_offset;
    outcome_.source_plane_stride = source_plane_stride;
    outcome_.width_bytes = row_span_bytes;
    outcome_.height = height;
    outcome_.writes.reserve(static_cast<std::size_t>(row_span_bytes) * height * 4U);
    std::vector<std::uint8_t> copied;
    copied.reserve(outcome_.writes.capacity());

    const auto append_source_byte = [&](const std::uint32_t address) {
        const auto value = source_memory.read_byte({
            NativeRuntimeAddressSpace::dos_segmented,source_segment,address});
        if (!value)
            throw std::runtime_error("EGA640 source byte was not initialized in Eon memory");
        copied.push_back(*value);
        return *value;
    };
    const auto append_destination_write = [&](const std::uint8_t plane,
        const std::uint32_t address, const std::uint8_t source_value,
        const std::uint8_t bit_mask) {
        if (bit_mask == 0) return;
        const NativeRuntimeLocation location{
            NativeRuntimeAddressSpace::ega_planar,plane,address};
        auto value = source_value;
        if (bit_mask != 0xffU || graphics_function == 0x18U) {
            const auto previous = source_memory.read_byte(location);
            if (!previous) {
                ++outcome_.unknown_masked_write_count;
                return;
            }
            const auto operation = graphics_function == 0x18U
                ? static_cast<std::uint8_t>(*previous ^ source_value) : source_value;
            value = static_cast<std::uint8_t>(
                (*previous & static_cast<std::uint8_t>(~bit_mask))
                | (operation & bit_mask));
        }
        outcome_.writes.push_back({plane,static_cast<std::uint16_t>(address),value});
    };

    // At $099a the saved CH plane selector advances 1,2,4,8 at $09e5.
    // $0993 skips any plane whose bit is clear in the hash-bound $0193 mask.
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        if ((plane_control_mask & (1U << plane)) == 0) continue;
        const auto plane_base = static_cast<std::uint32_t>(source_offset)
            + static_cast<std::uint32_t>(plane) * source_plane_stride;
        for (std::uint16_t row = 0; row < height; ++row) {
            const auto source_row = plane_base
                + static_cast<std::uint32_t>(row) * source_stride;
            const auto destination_row = static_cast<std::uint32_t>(destination_offset)
                + static_cast<std::uint32_t>(row) * destination_stride;
            std::uint32_t source_column = 0;
            std::uint32_t destination_column = 0;
            std::uint16_t full_byte_count = copy_byte_count;
            if (first_mask != 0xffU) {
                const auto value = append_source_byte(source_row + source_column++);
                append_destination_write(plane,destination_row + destination_column++,
                    value,first_mask);
                if (full_byte_count != 0) --full_byte_count;
            }
            for (std::uint16_t column = 0; column < full_byte_count; ++column) {
                const auto value = append_source_byte(source_row + source_column++);
                append_destination_write(plane,destination_row + destination_column++,
                    value,0xffU);
            }
            if (second_mask != 0) {
                const auto value = append_source_byte(source_row + source_column++);
                append_destination_write(plane,destination_row + destination_column++,
                    value,second_mask);
            }
            if (destination_column != row_span_bytes || source_column != row_span_bytes) {
                throw std::runtime_error("EGA640 edge-copy loop did not cover its bounded row span");
            }
        }
    }
    // $09fd returns after restoring the four-plane register defaults, even if
    // the active map mask skipped some or all planes.
    outcome_.copied_source_sha256 = to_hex(sha256(copied));
}

} // namespace eon

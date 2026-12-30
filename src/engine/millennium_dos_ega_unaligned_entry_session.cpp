#include "engine/millennium_dos_ega_unaligned_entry_session.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <stdexcept>
#include <string_view>

namespace eon {
namespace {

std::uint16_t read_word(const NativeRuntimeMemory& memory,
    const std::uint16_t segment, const std::uint16_t offset) {
    if (offset == 0xffffU)
        throw std::runtime_error("EGA640 unaligned setup word wraps its segment");
    const auto low = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        segment,offset});
    const auto high = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        segment,static_cast<std::uint16_t>(offset + 1U)});
    if (!low || !high)
        throw std::runtime_error("EGA640 unaligned setup word is not owned");
    return static_cast<std::uint16_t>(*low
        | (static_cast<std::uint16_t>(*high) << 8U));
}

std::uint8_t read_byte(const NativeRuntimeMemory& memory,
    const std::uint16_t segment, const std::uint16_t offset) {
    const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        segment,offset});
    if (!value) throw std::runtime_error("EGA640 unaligned setup byte is not owned");
    return *value;
}

} // namespace

MillenniumDosEgaUnalignedEntryOutcome MillenniumDosEgaUnalignedEntrySession::derive(
    const std::span<const std::uint8_t> exact_ega_driver,
    const NativeRuntimeMemory& memory, const std::uint16_t code_segment,
    const std::uint16_t descriptor_segment, const std::uint16_t descriptor_offset,
    const std::uint16_t stack_segment, const std::uint16_t stack_pointer,
    const std::uint16_t destination_segment, const std::uint16_t destination_offset,
    const std::uint16_t lookup_final_ax, const std::uint16_t expected_flags,
    const MillenniumDosVideoFunctionSixEgaPrepareOutcome& prepared,
    const MillenniumDosVideoFunctionSixEgaAlignmentOutcome& alignment,
    const bool allow_offscreen_aperture, const bool allow_source_wrap) {
    constexpr std::size_t entry = 0x0a5d;
    constexpr std::size_t end = 0x0aae;
    constexpr std::string_view expected_driver_hash =
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
    constexpr std::string_view expected_entry_hash =
        "61a196e38a2397c789ca0c7fcacdbae279d2bc2c284190078a8ed8f47ec7725d";
    if (exact_ega_driver.size() != 4'632
        || to_hex(sha256(exact_ega_driver)) != expected_driver_hash
        || exact_ega_driver.size() - entry < end - entry
        || to_hex(sha256(exact_ega_driver.subspan(entry,end - entry))) != expected_entry_hash
        || code_segment == 0 || descriptor_segment == 0 || stack_segment == 0
        || descriptor_offset > 0xffeeU
        || stack_pointer > 0xfff7U || destination_segment != 0xa000U
        || (!allow_offscreen_aperture && destination_offset >= 16'000U)
        || prepared.ds_restored != code_segment
        || alignment.endpoint != MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::unaligned_route
        || alignment.next_instruction_address != entry || alignment.reads.size() != 3U
        || !alignment.first_mask_write || !alignment.second_mask_write
        || alignment.final_di != destination_offset
        || prepared.source_segment == 0 || prepared.source_width == 0
        || prepared.width_groups == 0 || prepared.source_height == 0
        || prepared.image_byte_count_low == 0 || expected_flags == 0) {
        throw std::runtime_error("Unsupported or detached EGA640 unaligned-entry inputs: code="
            + std::to_string(code_segment) + " descriptor=" + std::to_string(descriptor_segment)
            + "/" + std::to_string(descriptor_offset) + " stack=" + std::to_string(stack_segment)
            + "/" + std::to_string(stack_pointer) + " destination=" + std::to_string(destination_segment)
            + "/" + std::to_string(destination_offset) + " restored=" + std::to_string(prepared.ds_restored)
            + " dimensions=" + std::to_string(prepared.source_width) + "x"
            + std::to_string(prepared.source_height) + " groups=" + std::to_string(prepared.width_groups)
            + " bytes=" + std::to_string(prepared.image_byte_count_low));
    }

    const auto descriptor_x = read_word(memory,descriptor_segment,
        static_cast<std::uint16_t>(descriptor_offset + 8U));
    const auto descriptor_y = read_word(memory,descriptor_segment,
        static_cast<std::uint16_t>(descriptor_offset + 0x0cU));
    const auto descriptor_height = read_word(memory,descriptor_segment,
        static_cast<std::uint16_t>(descriptor_offset + 0x0eU));
    const auto descriptor_width = read_word(memory,descriptor_segment,
        static_cast<std::uint16_t>(descriptor_offset + 0x10U));
    if (alignment.reads[0].instruction_address != 0x091e
        || alignment.reads[0].es != descriptor_segment
        || alignment.reads[0].offset != descriptor_offset + 8U
        || alignment.reads[1].instruction_address != 0x0930
        || alignment.reads[1].es != descriptor_segment
        || alignment.reads[1].offset != descriptor_offset + 0x10U
        || alignment.reads[2].instruction_address != 0x0944
        || alignment.reads[2].es != descriptor_segment
        || alignment.reads[2].offset != descriptor_offset + 0x0cU
        || alignment.first_mask_write->instruction_address != 0x092d
        || alignment.first_mask_write->cs != code_segment
        || alignment.first_mask_write->offset != 0x01c5
        || alignment.second_mask_write->instruction_address != 0x0941
        || alignment.second_mask_write->cs != code_segment
        || alignment.second_mask_write->offset != 0x01c6
        || static_cast<std::uint8_t>(descriptor_x) != alignment.reads[0].value
        || static_cast<std::uint8_t>(descriptor_width) != alignment.reads[1].value
        || static_cast<std::uint8_t>(descriptor_y) != alignment.reads[2].value
        || static_cast<std::uint16_t>((descriptor_y ^ descriptor_x) & 3U) == 0) {
        throw std::runtime_error("EGA640 unaligned descriptor differs from the admitted route");
    }

    const auto saved_width = read_word(memory,stack_segment,stack_pointer);
    const auto saved_source_segment = read_word(memory,stack_segment,
        static_cast<std::uint16_t>(stack_pointer + 2U));
    const auto saved_width_groups = read_word(memory,stack_segment,
        static_cast<std::uint16_t>(stack_pointer + 4U));
    const auto saved_flags = read_word(memory,stack_segment,
        static_cast<std::uint16_t>(stack_pointer + 6U));
    if (saved_width != descriptor_width || saved_source_segment != prepared.source_segment
        || saved_width_groups != prepared.width_groups || saved_flags != expected_flags
        || prepared.stack_writes[0].segment != stack_segment
        || prepared.stack_writes[0].offset != static_cast<std::uint16_t>(stack_pointer + 4U)
        || prepared.stack_writes[0].value != saved_width_groups
        || prepared.stack_writes[1].segment != stack_segment
        || prepared.stack_writes[1].offset != static_cast<std::uint16_t>(stack_pointer + 2U)
        || prepared.stack_writes[1].value != saved_source_segment) {
        throw std::runtime_error("EGA640 unaligned setup stack words disagree with owned caller inputs");
    }

    auto first_mask = read_byte(memory,code_segment,0x01c5);
    auto second_mask = read_byte(memory,code_segment,0x01c6);
    const auto plane_bitmap = read_byte(memory,code_segment,0x0193);
    const auto plane_stride = read_word(memory,code_segment,0x01c3);
    const auto expected_first_mask = alignment.first_mask_write->value;
    const auto expected_second_mask = alignment.second_mask_write->value;
    if (first_mask != expected_first_mask || second_mask != expected_second_mask
        || plane_stride != prepared.image_byte_count_low) {
        throw std::runtime_error("EGA640 unaligned driver-local mask/stride changed");
    }

    const auto x_phase = static_cast<std::uint8_t>(descriptor_x & 3U);
    const auto y_phase = static_cast<std::uint8_t>(descriptor_y & 3U);
    const auto shift_count = static_cast<std::uint8_t>(((x_phase - y_phase) & 3U) * 2U);
    const auto entry_cx_low = static_cast<std::uint8_t>(
        ((x_phase * 2U) + (static_cast<std::uint8_t>(descriptor_width) * 2U)) & 0x06U);
    const auto entry_ax_low = static_cast<std::uint8_t>(descriptor_y ^ descriptor_x);
    if (!allow_source_wrap && prepared.bp_source_row_offset == 0 && x_phase >= y_phase)
        throw std::runtime_error("EGA640 unaligned source pointer adjustment underflows");
    const auto source_offset = static_cast<std::uint16_t>(x_phase >= y_phase
        ? prepared.bp_source_row_offset - 1U : prepared.bp_source_row_offset);
    const auto grouped_width = static_cast<std::uint16_t>(
        (static_cast<std::uint32_t>(descriptor_width) + x_phase + 3U) / 4U);
    if (descriptor_height == 0 || descriptor_height > prepared.source_height
        || grouped_width == 0 || grouped_width > 80U
        || (allow_offscreen_aperture
            ? static_cast<std::uint32_t>(destination_offset) + (descriptor_height - 1U) * 80U
                + grouped_width > 0x10000U
            : destination_offset / 80U + descriptor_height > 200U
                || destination_offset % 80U + grouped_width > 80U)) {
        throw std::runtime_error("EGA640 unaligned entry has an unbounded row loop: destination="
            + std::to_string(destination_offset) + " height=" + std::to_string(descriptor_height)
            + " source_height=" + std::to_string(prepared.source_height)
            + " groups=" + std::to_string(grouped_width));
    }

    // $a91 CMP/CMC/SBB selects the interior loop; the nonpositive path
    // intersects the first mask with the second and clears the tail mask.
    auto adjusted_ax = grouped_width;
    const bool borrow = second_mask >= 1U;
    if (borrow) --adjusted_ax;
    bool cleanup = adjusted_ax == 0 || (adjusted_ax & 0x8000U) != 0;
    if (cleanup) {
        first_mask = static_cast<std::uint8_t>(first_mask & second_mask);
        second_mask = 0;
        adjusted_ax = 0;
    }

    const auto row_advance = static_cast<std::uint16_t>(80U - grouped_width);
    const auto source_advance = static_cast<std::uint16_t>(saved_width_groups - grouped_width);
    const auto source_advance_at_push = static_cast<std::uint16_t>(source_advance - 1U);
    const auto plane_selector = std::uint8_t{0x01};
    const bool selected_plane = (plane_bitmap & plane_selector) != 0;
    // $0ada skips the first edge when the mask is already $ff.
    // In that case $0af0 runs the entire positive BX count.
    const auto full_byte_count = static_cast<std::uint8_t>(
        first_mask == 0xffU ? adjusted_ax : (adjusted_ax > 1U ? adjusted_ax - 1U : 0U));
    const auto first_xchg_count = static_cast<std::uint8_t>(first_mask != 0xffU ? 1U : 0U);
    const auto trailing_xchg_count = static_cast<std::uint8_t>(second_mask != 0 ? 1U : 0U);
    const auto destination_xchg_count = static_cast<std::uint8_t>(
        first_xchg_count + full_byte_count + trailing_xchg_count);
    if (!allow_offscreen_aperture && destination_offset % 80U + destination_xchg_count > 80U) {
        throw std::runtime_error("EGA640 unaligned entry loop exceeds its destination row bounds");
    }

    return {entry,static_cast<std::uint16_t>(0x0aae),
        static_cast<std::uint16_t>((lookup_final_ax & 0xff00U) | entry_ax_low),
        descriptor_offset,static_cast<std::uint16_t>((x_phase << 8U) | entry_cx_low),
        destination_segment,prepared.ds_restored,descriptor_segment,
        prepared.bp_source_row_offset,destination_offset,descriptor_height,stack_pointer,
        stack_segment,stack_pointer,
        static_cast<std::uint16_t>(stack_pointer + 8U),
        {saved_width,saved_source_segment,saved_width_groups,saved_flags},
        descriptor_segment,descriptor_offset,saved_source_segment,saved_width_groups,
        destination_segment,destination_offset,source_offset,descriptor_height,
        grouped_width,row_advance,source_advance,source_advance_at_push,adjusted_ax,
        source_advance_at_push,0x0102,row_advance,x_phase,y_phase,shift_count,
        first_mask,second_mask,plane_bitmap,plane_selector,full_byte_count,
        destination_xchg_count,cleanup,selected_plane,true};
}

} // namespace eon

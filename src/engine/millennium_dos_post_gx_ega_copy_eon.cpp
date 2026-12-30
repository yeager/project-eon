#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"
#include "engine/millennium_dos_ega_aligned_sprite_ports.hpp"
#include "engine/millennium_dos_map_high_gx_geometry.hpp"
#include "engine/millennium_dos_base_status_gx.hpp"
#include "engine/millennium_dos_research_status_sprite_geometry.hpp"

#include "data/sha256.hpp"
#include <bit>
#include <stdexcept>

namespace eon {

MillenniumDosPostGxEgaCopyResult MillenniumDosPostGxEgaCopyEon::execute_sprite_unaligned(
    const std::span<const std::uint8_t> driver, const MillenniumDosPostGxEgaBridgeOutcome& bridge,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxEgaCopyResult result;
    result.error = "Unaligned copy lacks owned bridge or supported register selection: generation="
        + std::to_string(bridge.generation) + "/" + std::to_string(vga.generation)
        + " port=" + std::to_string(bridge.register_select.port_value);
    if (!bridge.generation || bridge.generation != vga.generation || !bridge.eon_owned
        || bridge.original_execution_observed || !bridge.sprite_unaligned
        || (bridge.register_select.port_value != 0x1803 && bridge.register_select.port_value != 0x0003)
        || !vga.function_zero_complete
        || vga.original_bios_observed || vga.current_mode != 0x0e
        || (vga.ega_mode_graphics_controller_known_mask & 0x17fU) != 0x17fU)
        return result;
    result.error = "Unaligned copy requires EGA graphics registers: mask="
        + std::to_string(vga.ega_mode_graphics_controller_known_mask);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    result.error += " values=" + std::to_string(gc[0]) + "," + std::to_string(gc[1])
        + "," + std::to_string(gc[5]) + "," + std::to_string(gc[6]) + "," + std::to_string(gc[8]);
    if (gc[0] != 0 || gc[1] != 0 || gc[5] != 0 || gc[6] != 5 || gc[8] != 0xff)
        return result;
    result.error = "Unaligned sprite geometry is outside the admitted route";
    try {
        static_cast<void>(parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640));
        const auto& entry = *bridge.sprite_unaligned;
        if (entry.next_instruction_address != 0x0aae || entry.mask_cleanup_taken
            || entry.first_mask == 0xff || !entry.first_mask || !entry.height
            || entry.height != bridge.sprite_height || entry.destination_segment != 0xa000
            || !entry.plane_bitmap || (entry.plane_bitmap & 0xf0U)
            || !entry.source_width_groups || !bridge.prepared.image_byte_count_low
            || entry.shift_count > 6U || (entry.shift_count & 1U)
            || entry.destination_xchg_count != (entry.first_mask != 0xffU ? 1U : 0U) + entry.interior_full_byte_count
                + (entry.second_mask != 0 ? 1U : 0U))
            return result;
        MillenniumDosPostGxEgaCopyOutcome out;
        out.generation = bridge.generation;
        out.effects = {"millennium-dos-sprite-unaligned-xor-" + std::to_string(bridge.generation)
            + "-" + std::to_string(memory.diagnostics().applied_batch_count), true, {}};
        std::vector<std::uint8_t> source_bytes;
        std::uint32_t unknown_writes = 0;
        std::uint32_t ignored_source_bytes = 0;
        for (unsigned plane = 0; plane < 4; ++plane) {
            if ((entry.plane_bitmap & (1U << plane)) == 0) continue;
            for (unsigned row = 0; row < entry.height; ++row) {
                const auto source = static_cast<std::uint16_t>(entry.source_offset
                    + plane * bridge.prepared.image_byte_count_low + row * entry.source_width_groups);
                const auto dest = static_cast<std::uint32_t>(entry.destination_offset) + row * 80U;
                if (dest + entry.destination_xchg_count > 0x10000U)
                    return result;
                for (unsigned col = 0; col < entry.destination_xchg_count; ++col) {
                    const auto offset = static_cast<std::uint16_t>(source + col);
                    const auto first = memory.read_dos_owned_byte(entry.source_segment,
                        offset);
                    // INC SI wraps within DS on the 8086.
                    const auto second = memory.read_dos_owned_byte(
                        entry.source_segment, static_cast<std::uint16_t>(offset + 1U));
                    const auto mask = col == 0 ? entry.first_mask
                        : (entry.second_mask && col + 1U == entry.destination_xchg_count
                            ? entry.second_mask : std::uint8_t{0xff});
                    // The first LODSW byte can be outside the owned buffer
                    // when SI wraps. Admit it only if the shift and bit mask
                    // prove that none of its bits can reach the destination.
                    const auto first_contribution = (0xff00U >> entry.shift_count) & 0xffU;
                    // LODSW also reads the following byte at the last
                    // masked edge. Its bits may all be shifted out or
                    // excluded by GC bit mask $08. Do not initialize or
                    // consume an unowned byte unless it can affect output.
                    const auto second_contribution = entry.shift_count < 8U
                        ? (0xffU >> entry.shift_count) : 0U;
                    if ((!first && (offset != 0xffffU || col != 0 || (first_contribution & mask)))
                        || (!second && (second_contribution & mask))) {
                        result.error = "Unaligned sprite source is not owned at "
                            + std::to_string(entry.source_segment) + ":" + std::to_string(offset)
                            + " shift " + std::to_string(entry.shift_count);
                        return result;
                    }
                    if (first) source_bytes.push_back(*first);
                    else ++ignored_source_bytes;
                    if (!second) ++ignored_source_bytes;
                    const auto cpu = static_cast<std::uint8_t>(
                        ((static_cast<unsigned>(first.value_or(0)) << 8U) | second.value_or(0)) >> entry.shift_count);
                    // The XOR result depends only on this plane's latch.
                    // The returned AL is overwritten before it affects control flow.
                    const auto previous = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                        static_cast<std::uint16_t>(plane), dest + col});
                    const bool xor_operation = bridge.register_select.port_value == 0x1803;
                    if (!previous && (xor_operation || mask != 0xff)) { ++unknown_writes; continue; }
                    const auto old = previous.value_or(0);
                    const auto value = static_cast<std::uint8_t>(xor_operation
                        ? old ^ (cpu & mask) : (old & ~mask) | (cpu & mask));
                    out.effects.effects.push_back({out.effects.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), dest + col},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
                }
            }
        }
        out.checkpoint = {bridge.generation, bridge.game_segment, bridge.driver_segment,
            entry.destination_segment, entry.destination_offset, entry.destination_xchg_count,
            entry.height, 0x09fd, static_cast<std::uint32_t>(out.effects.effects.size()),
            static_cast<std::uint32_t>(std::popcount(static_cast<unsigned>(entry.plane_bitmap & 15U)))
                * (1U + static_cast<std::uint32_t>(entry.height) *
                    (1U + (entry.interior_full_byte_count ? 1U : 0U) + (entry.second_mask ? 1U : 0U))) + 3U,
            to_hex(sha256(source_bytes))};
        out.checkpoint.unknown_planar_write_count = unknown_writes;
        out.checkpoint.ignored_unowned_source_byte_count = ignored_source_bytes;
        result.outcome = std::move(out);
        result.error.clear();
    } catch (const std::exception& exception) {
        result.error = exception.what();
    }
    return result;
}

MillenniumDosPostGxEgaCopyResult MillenniumDosPostGxEgaCopyEon::execute_sprite(
    const std::span<const std::uint8_t> driver, const MillenniumDosPostGxEgaBridgeOutcome& bridge,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxEgaCopyResult result;
    result.error = "Sprite copy requires the owned aligned XOR route and source";
    if (!bridge.generation || bridge.generation != vga.generation || !bridge.eon_owned
        || bridge.original_execution_observed || !bridge.sprite_setup || !bridge.sprite_height
        || bridge.sprite_setup->next_instruction_address != 0x09fe
        || bridge.sprite_setup->first_mask != 0xff
        || bridge.register_select.port_value != 0x1803 || !vga.function_zero_complete
        || vga.original_bios_observed || vga.current_mode != 0x0e
        || (vga.ega_mode_graphics_controller_known_mask & 0x12aU) != 0x12aU
        || vga.ega_mode_graphics_controller_registers[1] != 0
        || vga.ega_mode_graphics_controller_registers[3] != 0x18
        || (vga.ega_mode_graphics_controller_registers[5] & 3U) != 0
        || vga.ega_mode_graphics_controller_registers[8] != 0xff)
        return result;
    try {
        const auto mask = memory.read_dos_owned_byte(bridge.driver_segment, 0x0193);
        const auto& setup = *bridge.sprite_setup;
        if (!mask || *mask != 0x0f || !setup.copy_byte_count || setup.destination_segment != 0xa000
            || driver.size() < 0x0a5d || to_hex(sha256(driver.subspan(0x09fe, 0x5f))) !=
                "61e4cc3983756fc4c12ef2df7e97d155ebaf4e6edba81518b2608aa46c5ef8cb")
            return result;
        // $0a2a LODSB / $0a2b XCHG ES:[DI],AL loads the destination
        // latches and writes source under GC XOR. With owned latches and
        // initialized latches this has the same byte result as the bounded
        // $099a copy with XOR, but its port trace is the $09fe row loop.
        MillenniumDosVideoFunctionSixEgaPlaneCopySession copy(driver, memory,
            setup.source_segment, setup.source_row_offset, bridge.prepared.image_byte_count_low,
            setup.source_width_groups, setup.source_row_advance, setup.destination_segment,
            setup.destination_offset, setup.destination_row_advance, setup.copy_byte_count,
            bridge.sprite_height, setup.first_mask, setup.second_mask, 0x18, 0x099a, *mask);
        const auto& copied = copy.outcome();
        // XOR with an unknown destination remains unknown. The copy session
        // emits only writes whose preimages are owned.
        if (copied.writes.empty() && !copied.unknown_masked_write_count) return result;
        MillenniumDosPostGxEgaCopyOutcome out;
        out.generation = bridge.generation;
        out.setup = setup;
        out.copy = copied;
        out.port_writes = millennium_dos_ega_aligned_sprite_ports(
            bridge.sprite_height, setup.first_mask, setup.second_mask);
        out.effects = {"millennium-dos-sprite-xor-" + std::to_string(bridge.generation)
            + "-" + std::to_string(memory.diagnostics().applied_batch_count), true, {}};
        for (const auto& write : copied.writes)
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::ega_planar, write.plane, write.offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, write.value});
        out.checkpoint = {bridge.generation, bridge.game_segment, bridge.driver_segment,
            setup.destination_segment, setup.destination_offset, copied.width_bytes, copied.height,
            0x09fd, static_cast<std::uint32_t>(copied.writes.size()),
            static_cast<std::uint32_t>(out.port_writes.size()), copied.copied_source_sha256};
        out.checkpoint.unknown_planar_write_count = copied.unknown_masked_write_count;
        result.outcome = std::move(out);
        result.error.clear();
    } catch (const std::exception& exception) {
        result.error = exception.what();
    }
    return result;
}

MillenniumDosPostGxEgaCopyResult MillenniumDosPostGxEgaCopyEon::execute(
    const std::span<const std::uint8_t> driver_bytes,
    const MillenniumDosPostGxEgaBridgeOutcome& bridge,
    const MillenniumDosPostGxRecordRenderCheckpoint& render,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxEgaCopyResult result;
    const auto reject = [&result](const char* reason) { result.error = reason; return result; };
    constexpr std::uint16_t required = (1U << 1U) | (1U << 5U) | (1U << 8U);
    if (!bridge.generation || bridge.generation != render.generation || bridge.generation != vga.generation
        || !bridge.eon_owned || bridge.original_execution_observed || !render.eon_owned
        || render.original_execution_observed || bridge.game_segment != render.game_segment
        || bridge.prepared.source_segment != render.planar_segment
        || bridge.prepared.image_byte_count_low != render.plane_stride
        || bridge.driver_entry_sp != 0x0fec || bridge.scratch_entry_sp != 0x1000
        || bridge.alignment.endpoint != MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary
        || !bridge.alignment.first_mask_write || !bridge.alignment.second_mask_write
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (vga.ega_mode_graphics_controller_known_mask & required) != required
        || vga.ega_mode_graphics_controller_registers[1] != 0
        || (vga.ega_mode_graphics_controller_registers[5] & 3U) != 0
        || vga.ega_mode_graphics_controller_registers[8] != 0xff
        || bridge.register_select.port != 0x03ce || bridge.register_select.port_value != 3)
        return reject("EGA copy requires the owned aligned bridge and write-mode-zero device state");
    try {
        const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
            if (!value) throw std::runtime_error("Missing owned EGA copy input");
            return *value;
        };
        const auto word = [&](const std::uint16_t segment, const std::uint16_t offset) {
            if (offset == 0xffffU) throw std::runtime_error("Wrapped EGA copy input");
            return static_cast<std::uint16_t>(read(segment, offset)
                | (static_cast<unsigned>(read(segment, static_cast<std::uint16_t>(offset + 1U))) << 8U));
        };
        const auto& prepared = bridge.prepared;
        const auto& alignment = bridge.alignment;
        const auto flags = bridge.register_select.flags_push.value;
        const auto plane_mask = read(bridge.driver_segment, 0x0193);
        const auto first_width = word(bridge.game_segment, 0x4364);
        if (first_width != render.height || plane_mask != 0x0f
            || (flags & 0x40U) == 0 || !prepared.width_groups || !prepared.source_height)
            return reject("EGA copy descriptor or plane selection is detached");
        MillenniumDosVideoFunctionSixEgaSetupSession setup(driver_bytes, alignment, prepared,
            bridge.lookup.final_dx, static_cast<std::uint16_t>(bridge.driver_entry_sp - 8U),
            first_width, prepared.source_segment, prepared.width_groups, flags, flags, plane_mask,
            alignment.first_mask_write->value, alignment.second_mask_write->value);
        const auto configured = setup.outcome();
        const auto high = render.research_status ? millennium_dos_research_status_sprite_geometry(render.index)
            : millennium_dos_map_or_base_status_gx_geometry(render.index);
        const auto expected_edge = high && high->trailing_mask()
            ? static_cast<std::uint8_t>(0xffU << (8U - 2U * (high->columns & 3U))) : std::uint8_t{0};
        const bool map_edge = expected_edge && configured.second_mask == expected_edge
            && configured.copy_byte_count + 1U == prepared.width_groups;
        if (configured.next_instruction_address != 0x099a || configured.cleanup_path
            || configured.first_mask != 0xff || (!map_edge && configured.second_mask != 0)
            || configured.destination_segment != 0xa000 || configured.copy_byte_count == 0
            || configured.source_row_offset != 0 || configured.source_offset != 0
            || (!map_edge && configured.copy_byte_count != prepared.width_groups))
            return reject("EGA copy is outside the admitted full-byte aligned route");
        MillenniumDosVideoFunctionSixEgaPlaneCopySession copy(driver_bytes, memory,
            configured.source_segment, configured.source_row_offset, prepared.image_byte_count_low,
            configured.source_width_groups, configured.source_row_advance, configured.destination_segment,
            configured.destination_offset, configured.destination_row_advance, configured.copy_byte_count,
            prepared.source_height, configured.first_mask, configured.second_mask, 0,
            configured.next_instruction_address, plane_mask);
        const auto copied = copy.outcome();
        if (copied.unknown_masked_write_count || copied.writes.size()
            != static_cast<std::size_t>(prepared.image_byte_count_low) * 4U
            || copied.copied_source_sha256.empty() || (render.index == 0 && copied.copied_source_sha256
                != "a72878aacedc281f0f21430552168d769c0fe90b8eeb629329c92f1c9d56da48"))
            return reject("EGA copy source differs from the admitted planar record");
        MillenniumDosPostGxEgaCopyOutcome out;
        out.generation = bridge.generation;
        out.setup = configured;
        out.copy = copied;
        out.port_writes.push_back({0x08ce, 0x03ce, bridge.register_select.port_value});
        for (std::uint16_t plane = 0; plane < 4U; ++plane) {
            out.port_writes.push_back({0x09a3, 0x03c4,
                static_cast<std::uint16_t>((1U << plane) << 8U | 2U)});
            for (std::uint16_t row = 0; row < copied.height; ++row) {
                out.port_writes.push_back({0x09c2, 0x03ce, 0xff08});
                if (map_edge)
                    out.port_writes.push_back({0x09ce, 0x03ce,
                        static_cast<std::uint16_t>((static_cast<unsigned>(configured.second_mask) << 8U) | 8U)});
            }
        }
        out.port_writes.push_back({0x09f2, 0x03ce, 0x0003});
        out.port_writes.push_back({0x09f6, 0x03ce, 0xff08});
        out.port_writes.push_back({0x09fc, 0x03c4, 0x0f02});
        out.effects = {"millennium-dos-post-gx-ega-copy-" + std::to_string(out.generation)
            + "-" + std::to_string(render.index) + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](const NativeRuntimeLocation location, const MemoryTransferElementWidth width,
            const std::uint32_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, location, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        put({NativeRuntimeAddressSpace::dos_segmented, bridge.driver_segment, 0x01c3},
            MemoryTransferElementWidth::word, prepared.image_byte_count_low);
        put({NativeRuntimeAddressSpace::dos_segmented, bridge.driver_segment, 0x01c5},
            MemoryTransferElementWidth::byte, configured.first_mask);
        put({NativeRuntimeAddressSpace::dos_segmented, bridge.driver_segment, 0x01c6},
            MemoryTransferElementWidth::byte, configured.second_mask);
        for (const auto& write : copied.writes)
            put({NativeRuntimeAddressSpace::ega_planar, write.plane, write.offset},
                MemoryTransferElementWidth::byte, write.value);
        out.checkpoint = {bridge.generation, bridge.game_segment, bridge.driver_segment,
            configured.destination_segment, configured.destination_offset, copied.width_bytes,
            copied.height, copied.next_instruction_address, static_cast<std::uint32_t>(copied.writes.size()),
            static_cast<std::uint32_t>(out.port_writes.size()), copied.copied_source_sha256};
        out.checkpoint.index = render.index;
        out.checkpoint.research_status = render.research_status;
        result.outcome = std::move(out);
        return result;
    } catch (const std::exception&) {
        return reject("EGA copy requires the admitted driver and initialized owned planar source");
    }
}

} // namespace eon

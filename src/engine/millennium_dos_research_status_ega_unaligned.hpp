#pragma once

#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"
#include "engine/millennium_dos_research_status_ega_route.hpp"
#include "data/sha256.hpp"
#include <bit>

namespace eon {

// At $0ada a full first mask skips the leading XCHG. In this branch
// $0af0 executes the entire positive BX count, followed by the optional
// $0b0a edge. The generic unaligned entry counts a leading XCHG.
[[nodiscard]] inline MillenniumDosPostGxEgaCopyResult
copy_millennium_dos_research_status_full_first_mask(
    std::span<const std::uint8_t> driver, const MillenniumDosPostGxEgaBridgeOutcome& bridge,
    const MillenniumDosPostGxRecordRenderCheckpoint& render,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxEgaCopyResult out;
    out.error = "Research full-first-mask route requires owned source and VGA state";
    const auto ylo = memory.read_dos_owned_byte(render.game_segment, 0x4360);
    const auto yhi = memory.read_dos_owned_byte(render.game_segment, 0x4361);
    if (!ylo || !yhi) return out;
    const auto driver_y = static_cast<std::uint16_t>(*ylo | (static_cast<unsigned>(*yhi) << 8U));
    const auto route = millennium_dos_research_status_ega_route(render.index, driver_y);
    const auto geometry = millennium_dos_research_status_sprite_geometry(render.index);
    if (!route || !geometry || !route->unaligned || route->first_mask != 0xff
        || !render.research_status || render.mcga || !render.eon_owned || render.original_execution_observed
        || bridge.generation != render.generation || bridge.game_segment != render.game_segment
        || !bridge.eon_owned || bridge.original_execution_observed || !bridge.sprite_unaligned
        || vga.generation != render.generation || !vga.function_zero_complete || vga.original_bios_observed
        || vga.current_mode != 0x0e || (vga.ega_mode_graphics_controller_known_mask & 0x17fU) != 0x17fU
        || (bridge.register_select.port_value != 0x0003 && bridge.register_select.port_value != 0x1803)
        || driver.size() != 4632 || to_hex(sha256(driver)) !=
            "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    out.error = "Research full-first-mask route requires supported graphics registers";
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if (gc[0] || gc[1] || gc[5] || gc[6] != 5 || gc[8] != 0xff
        || gc[3] != (bridge.register_select.port_value >> 8U)) return out;
    out.error = "Research full-first-mask route requires matching driver entry geometry";
    const auto& e = *bridge.sprite_unaligned;
    if (e.next_instruction_address != 0x0aae || e.mask_cleanup_taken || e.first_mask != 0xff
        || e.second_mask != route->second_mask || e.height != render.width
        || e.height != geometry->rows || e.descriptor_segment != render.game_segment
        || e.source_segment != render.planar_segment || e.y_phase != (driver_y & 3U) || !e.adjusted_ax
        || e.adjusted_ax != e.grouped_width - (e.second_mask ? 1U : 0U)
        || e.adjusted_ax + (e.second_mask ? 1U : 0U) != e.grouped_width
        || e.destination_segment != 0xa000 || !e.plane_bitmap || (e.plane_bitmap & 0xf0U)
        || e.shift_count > 6 || (e.shift_count & 1U)
        || static_cast<unsigned>(e.destination_offset) + (e.height - 1U) * 80U + e.grouped_width > 65536U)
        return out;
    out.error = "Research full-first-mask route requires owned source bytes";
    MillenniumDosPostGxEgaCopyOutcome result;
    result.generation = bridge.generation;
    result.effects = {"millennium-research-full-first-mask-" + std::to_string(bridge.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    std::vector<std::uint8_t> source;
    std::uint32_t unknown = 0;
    for (unsigned plane = 0; plane < 4; ++plane) {
        if (!(e.plane_bitmap & (1U << plane))) continue;
        result.port_writes.push_back({0x0abe, 0x03c4, static_cast<std::uint16_t>((1U << plane) << 8U | 2U)});
        for (unsigned row = 0; row < e.height; ++row) {
            result.port_writes.push_back({0x0af0, 0x03ce, 0xff08});
            if (e.second_mask) result.port_writes.push_back({0x0b0a, 0x03ce,
                static_cast<std::uint16_t>((static_cast<unsigned>(e.second_mask) << 8U) | 8U)});
            for (unsigned col = 0; col < e.grouped_width; ++col) {
                const auto offset = static_cast<std::uint16_t>(e.source_offset
                    + plane * bridge.prepared.image_byte_count_low + row * e.source_width_groups + col);
                const auto a = memory.read_dos_owned_byte(e.source_segment, offset);
                const auto b = memory.read_dos_owned_byte(e.source_segment, static_cast<std::uint16_t>(offset + 1U));
                const auto mask = col == e.adjusted_ax ? e.second_mask : std::uint8_t{0xff};
                if ((!a && ((0xff00U >> e.shift_count) & mask))
                    || (!b && ((0xffU >> e.shift_count) & mask))) return out;
                if (a) source.push_back(*a);
                if (b) source.push_back(*b);
                const auto pixel = static_cast<std::uint8_t>(
                    ((static_cast<unsigned>(a.value_or(0)) << 8U) | b.value_or(0)) >> e.shift_count);
                const auto dest = static_cast<unsigned>(e.destination_offset) + row * 80U + col;
                const auto old = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                    static_cast<std::uint16_t>(plane), dest});
                const bool xor_op = bridge.register_select.port_value == 0x1803;
                if (!old && (xor_op || mask != 0xff)) { ++unknown; continue; }
                const auto value = static_cast<std::uint8_t>(xor_op ? old.value_or(0) ^ (pixel & mask)
                    : (old.value_or(0) & ~mask) | (pixel & mask));
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), dest},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
            }
        }
    }
    result.port_writes.push_back({0x09f2, 0x03ce, 0x0003});
    result.port_writes.push_back({0x09f6, 0x03ce, 0xff08});
    result.port_writes.push_back({0x09fc, 0x03c4, 0x0f02});
    result.checkpoint = {bridge.generation, bridge.game_segment, bridge.driver_segment,
        e.destination_segment, e.destination_offset, e.grouped_width, e.height, 0x09fd,
        static_cast<std::uint32_t>(result.effects.effects.size()),
        static_cast<std::uint32_t>(result.port_writes.size()), to_hex(sha256(source))};
    result.checkpoint.index = render.index;
    result.checkpoint.research_status = true;
    result.checkpoint.unknown_planar_write_count = unknown;
    out.outcome = std::move(result);
    out.error.clear();
    return out;
}

} // namespace eon

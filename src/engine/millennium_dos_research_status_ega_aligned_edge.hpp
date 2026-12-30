#pragma once

#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"
#include "engine/millennium_dos_research_status_ega_route.hpp"
#include "data/sha256.hpp"

namespace eon {

// $0959 enters the aligned loop even with a partial first mask when
// the separate driver-Y phase matches X. At $09b6 the driver emits
// the first edge, then $09c2/$09c3 copy full bytes and $09ce handles
// the optional trailing edge. The owned bridge supplies the stack words.
[[nodiscard]] inline MillenniumDosPostGxEgaCopyResult
copy_millennium_dos_research_status_aligned_edge(
    std::span<const std::uint8_t> driver, const MillenniumDosPostGxEgaBridgeOutcome& bridge,
    const MillenniumDosPostGxRecordRenderCheckpoint& render,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxEgaCopyResult out;
    out.error = "Research aligned edge requires an owned driver and descriptor";
    const auto lo = memory.read_dos_owned_byte(render.game_segment, 0x4360);
    const auto hi = memory.read_dos_owned_byte(render.game_segment, 0x4361);
    const auto xlo = memory.read_dos_owned_byte(render.game_segment, 0x435c);
    const auto xhi = memory.read_dos_owned_byte(render.game_segment, 0x435d);
    const auto geometry = millennium_dos_research_status_sprite_geometry(render.index);
    if (!lo || !hi || !xlo || !xhi || !geometry) return out;
    const auto y = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const auto x = static_cast<std::uint16_t>(*xlo | (static_cast<unsigned>(*xhi) << 8U));
    out.error = "Research aligned edge requires matching descriptor and VGA state";
    const auto route = millennium_dos_research_status_ega_route(render.index, y);
    if (!route || route->unaligned || route->first_mask == 0xff || x != geometry->x
        || !render.research_status || render.mcga || !render.eon_owned || render.original_execution_observed
        || !bridge.eon_owned || bridge.original_execution_observed || bridge.sprite_unaligned
        || bridge.generation != render.generation || bridge.game_segment != render.game_segment
        || bridge.prepared.source_segment != render.planar_segment
        || bridge.prepared.image_byte_count_low != render.plane_stride
        || bridge.alignment.next_instruction_address != 0x0959
        || !bridge.alignment.first_mask_write || !bridge.alignment.second_mask_write
        || bridge.alignment.first_mask_write->value != route->first_mask
        || bridge.alignment.second_mask_write->value != route->second_mask
        || bridge.register_select.port_value != 3 || vga.generation != render.generation
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (vga.ega_mode_graphics_controller_known_mask & 0x122U) != 0x122U
        || vga.ega_mode_graphics_controller_registers[1] != 0
        || (vga.ega_mode_graphics_controller_registers[5] & 3U) != 0
        || vga.ega_mode_graphics_controller_registers[8] != 0xff
        || driver.size() != 4632 || to_hex(sha256(driver)) !=
            "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    try {
        out.error = "Research aligned edge requires owned driver locals";
        const auto mask = memory.read_dos_owned_byte(bridge.driver_segment, 0x0193);
        const auto widthlo = memory.read_dos_owned_byte(render.game_segment, 0x4364);
        const auto widthhi = memory.read_dos_owned_byte(render.game_segment, 0x4365);
        if (!mask || *mask != 0x0f || !widthlo || !widthhi
            || static_cast<unsigned>(*widthlo | (static_cast<unsigned>(*widthhi) << 8U)) != render.height) return out;
        out.error = "Research aligned edge requires a supported aligned setup";
        const auto& a = bridge.alignment;
        const auto flags = bridge.register_select.flags_push.value;
        MillenniumDosVideoFunctionSixEgaSetupSession session(driver, a, bridge.prepared,
            bridge.lookup.final_dx, static_cast<std::uint16_t>(bridge.driver_entry_sp - 8U),
            render.height, bridge.prepared.source_segment, bridge.prepared.width_groups,
            flags, flags, (flags & 0x40U) ? std::optional<std::uint8_t>{*mask} : std::nullopt,
            route->first_mask, route->second_mask);
        const auto setup = session.outcome();
        if (setup.next_instruction_address != 0x099a || setup.cleanup_path || !setup.copy_byte_count
            || setup.destination_segment != 0xa000 || setup.source_row_offset || setup.source_offset) return out;
        MillenniumDosVideoFunctionSixEgaPlaneCopySession copy(driver, memory,
            setup.source_segment, setup.source_row_offset, bridge.prepared.image_byte_count_low,
            setup.source_width_groups, setup.source_row_advance, setup.destination_segment,
            setup.destination_offset, setup.destination_row_advance, setup.copy_byte_count,
            render.width, setup.first_mask, setup.second_mask, 0, 0x099a, *mask);
        const auto& copied = copy.outcome();
        if (copied.unknown_masked_write_count || copied.copied_source_sha256.empty()
            || copied.writes.size() != 4U * copied.width_bytes * render.width) return out;
        MillenniumDosPostGxEgaCopyOutcome result;
        result.generation = bridge.generation; result.setup = setup; result.copy = copied;
        result.port_writes.push_back({0x08ce, 0x03ce, 3});
        for (unsigned plane = 0; plane < 4; ++plane) {
            result.port_writes.push_back({0x09a3, 0x03c4, static_cast<std::uint16_t>((1U << plane) << 8U | 2U)});
            for (unsigned row = 0; row < render.width; ++row) {
                result.port_writes.push_back({0x09b8, 0x03ce, static_cast<std::uint16_t>((setup.first_mask << 8U) | 8U)});
                result.port_writes.push_back({0x09c2, 0x03ce, 0xff08});
                if (setup.second_mask) result.port_writes.push_back({0x09ce, 0x03ce,
                    static_cast<std::uint16_t>((setup.second_mask << 8U) | 8U)});
            }
        }
        result.port_writes.push_back({0x09f2, 0x03ce, 0x0003});
        result.port_writes.push_back({0x09f6, 0x03ce, 0xff08});
        result.port_writes.push_back({0x09fc, 0x03c4, 0x0f02});
        result.effects = {"millennium-research-aligned-edge-" + std::to_string(bridge.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        for (const auto& write : copied.writes) result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar, write.plane, write.offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, write.value});
        result.checkpoint = {bridge.generation, bridge.game_segment, bridge.driver_segment,
            setup.destination_segment, setup.destination_offset, copied.width_bytes, copied.height,
            0x09fd, static_cast<std::uint32_t>(copied.writes.size()),
            static_cast<std::uint32_t>(result.port_writes.size()), copied.copied_source_sha256};
        result.checkpoint.index = render.index; result.checkpoint.research_status = true;
        out.outcome = std::move(result); out.error.clear();
    } catch (const std::exception& e) { out.error = e.what(); }
    return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_base_occupied_mask.hpp"
#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"

namespace eon {

struct MillenniumDosBaseOccupiedAlignedResult {
    MillenniumDosPostGxSequenceResult sequence;
    std::vector<MillenniumDosPostGxEgaPortWrite> ports;
};

// $1b / EGA640 $0e9b and $1034, restricted to whole source groups, no clipping,
// and the unchanged $5b85 palette branch. The other routes remain boundaries.
[[nodiscard]] inline MillenniumDosBaseOccupiedAlignedResult draw_millennium_dos_base_occupied_aligned(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxRecordRenderCheckpoint& render) {
    MillenniumDosBaseOccupiedAlignedResult out;
    auto& r = out.sequence;
    r.error = "Base sprite requires the owned aligned EGA masked route";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x8528 || prior.base_occupied_phase != 3
        || prior.next_instruction != 0x5b82 || prior.next_target != 0x0124 || prior.ax != 0x1b
        || !render.base_direct || render.energy_direct || !render.eon_owned || render.original_execution_observed
        || render.generation != prior.generation || render.game_segment != prior.game_segment || render.mcga
        || render.next_address != 0x5b08
        || !render.width || !render.height || (render.height & 3U) || !render.planar_segment
        || !render.decoded_segment || render.decoded_segment > 0xf82f || !driver_segment
        || render.plane_stride != static_cast<unsigned>(render.width) * (render.height / 4U)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 4632 || to_hex(sha256(driver))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || (vga.ega_mode_graphics_controller_known_mask & 0x122U) != 0x122U
        || vga.ega_mode_graphics_controller_registers[1] != 0
        || (vga.ega_mode_graphics_controller_registers[5] & 3U)
        || vga.ega_mode_graphics_controller_registers[8] != 0xff) return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x0124U, 13U}, {0x5b6cU, 0x29U}, {0x5a74U, 7U},
             {0x859eU, 0x0bU}, {0x85a9U, 5U}})
        for (unsigned i = 0; i < count; ++i) if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x58U}, {0x027aU, 0x21U}, {0x0678U, 0x1fU},
             {0x0e9bU, 0x2feU}})
        for (unsigned i = 0; i < count; ++i) if (byte(driver_segment, start + i) != driver[start + i]) return out;
    if (word(0, 0x0244) != 0 || word(0, 0x0246) != driver_segment || byte(driver_segment, 0x0193) != 0x0f
        || word(cs, 0x4354) != 0x4348 || word(cs, 0x4356) != cs || byte(cs, 0x4358) != 0
        || word(cs, 0x435e) != 0 || word(cs, 0x4360) != 0 || byte(cs, 0x55ae) != 1
        || word(cs, 0x4348) != render.width || word(cs, 0x434a) != render.height
        || word(cs, 0x434c) != 0 || word(cs, 0x434e) != render.planar_segment
        || word(cs, 0x4350) != 0 || word(cs, 0x4352) != render.decoded_segment + 0x7d0U
        || word(cs, 0x4362) != render.width || word(cs, 0x4364) != render.height
        || word(cs, 0x4109) != word(cs, 0x55ac) || !word(cs, 0x4109)
        || prior.si < 0x5950 || prior.si > 0x59aa) return out;
    const auto selector = byte(cs, 0x5a3b);
    if (!selector || *selector < 1 || *selector > 2 || *selector != game[0x593b]) return out;
    const unsigned table = 0x594aU + (*selector - 1U) * 0x30U;
    if (prior.si < table + 6U || prior.si > table + 48U || (prior.si - table) % 6U) return out;
    const unsigned slot = (prior.si - table) / 6U - 1U;
    const auto entry = table + 6U * slot;
    for (unsigned i = 0; i < 6; ++i) if (byte(cs, entry + i) != game[entry - 0x100U + i]) return out;
    const auto x = word(cs, 0x435c), y = word(cs, 0x435a);
    if (!x || !y || word(cs, entry) != render.index || word(cs, entry + 2U) != x || word(cs, entry + 4U) != y
        || static_cast<unsigned>(*x) + render.height > 320U
        || static_cast<unsigned>(*y) + render.width > 200U) return out;
    r.effects = {"millennium-base-masked-display-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U, at, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto mask_seg = static_cast<std::uint16_t>(render.decoded_segment + 0x7d0U);
    const unsigned groups = render.height / 4U;
    const unsigned shift = (*x & 3U) * 2U;
    const unsigned dest_groups = groups + (shift ? 1U : 0U);
    for (unsigned row = 0; row < render.width; ++row) {
        for (unsigned col = 0; col < dest_groups; ++col) {
            // $1034 shifts adjacent source bytes by 2*(x&3). Bits outside
            // the sprite preserve the destination during the AND pass.
            const auto shifted = [&](std::uint16_t segment, unsigned base, bool mask) -> std::optional<std::uint8_t> {
                unsigned value = 0;
                if (!shift) return byte(segment, base + col);
                if (col) {
                    const auto prev = byte(segment, base + col - 1U);
                    if (!prev) return std::nullopt;
                    value |= static_cast<unsigned>(*prev) << (8U - shift);
                } else if (mask) value |= 0xffU << (8U - shift);
                if (col < groups) {
                    const auto current = byte(segment, base + col);
                    if (!current) return std::nullopt;
                    value |= *current >> shift;
                } else if (mask) value |= (1U << (8U - shift)) - 1U;
                return static_cast<std::uint8_t>(value);
            };
            const auto mask = shifted(mask_seg, row * groups, true);
            if (!mask) { r.effects.effects.clear(); return out; }
            const unsigned dest = (static_cast<unsigned>(*y) + row) * 80U + *x / 4U + col;
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto pixel = shifted(render.planar_segment, plane * render.plane_stride + row * groups, false);
                const auto old = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                    static_cast<std::uint16_t>(plane), dest});
                if (!pixel || (!old && *mask)) { r.effects.effects.clear(); return out; }
                const auto value = static_cast<std::uint8_t>((old.value_or(0) & *mask) | *pixel);
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), dest},
                    MemoryTransferElementWidth::byte, value);
            }
        }
    }
    out.ports = shift ? std::vector<MillenniumDosPostGxEgaPortWrite>{
        {0x108c, 0x03c4, 0x0f02}, {0x1092, 0x03ce, 0x0803}, {0x10fe, 0x03ce, 0x1003},
        {0x1102, 0x03ce, 0xff08}} : std::vector<MillenniumDosPostGxEgaPortWrite>{
        {0x0f72, 0x03c4, 0x0f02}, {0x0f78, 0x03ce, 0x0803}, {0x0fba, 0x03ce, 0x1003}};
    for (unsigned plane = 0; plane < 4; ++plane) {
        out.ports.push_back({static_cast<std::uint16_t>(shift ? 0x1120 : 0x0fd4), 0x03c4,
            static_cast<std::uint16_t>((((1U << plane) << 8U) | 2U))});
        if (!shift) for (unsigned row = 0; row < render.width; ++row) out.ports.push_back({0x0fe4, 0x03ce, 0xff08});
    }
    out.ports.push_back({0x1028, 0x03ce, 0x0003});
    out.ports.push_back({0x102c, 0x03ce, 0xff08});
    out.ports.push_back({0x1032, 0x03c4, 0x0f02});
    // $5b94 returns, $5a74 clears conversion, $859e restores DX/BX.
    put({NativeRuntimeAddressSpace::dos_segmented, cs, 0x55ae}, MemoryTransferElementWidth::byte, 0);
    r.checkpoint = prior; r.checkpoint.base_occupied_phase = 0;
    r.checkpoint.next_instruction = 0x85a5; r.checkpoint.next_target = 0;
    r.checkpoint.ax = *word(cs, 0x4109); r.checkpoint.dx = static_cast<std::uint16_t>(0xa9U + slot);
    r.checkpoint.remaining = static_cast<std::uint8_t>(8U - slot);
    r.accepted = true; r.error.clear(); return out;
}

} // namespace eon

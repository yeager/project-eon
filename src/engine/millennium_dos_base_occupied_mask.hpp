#pragma once

#include "engine/millennium_dos_base_occupied_sprite.hpp"

namespace eon {

// $47c6, EGA mode 4. Each decoded column is packed into two-bit
// transparency groups in the separate buffer at [4350:4352]. The final
// partial group has its unused low bits set by $48cb..$48dd/$48af.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult convert_millennium_dos_base_occupied_mask(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxRecordRenderCheckpoint& render) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base mask conversion requires the owned EGA sprite and descriptor";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x8528 || prior.base_occupied_phase != 2
        || prior.next_instruction != 0x5b6c || prior.next_target != 0x47c6
        || !render.base_direct || render.energy_direct || !render.eon_owned || render.original_execution_observed
        || render.generation != prior.generation || render.game_segment != prior.game_segment
        || render.index != prior.ax || render.next_address != 0x5b08 || render.mcga
        || !render.width || !render.height || render.width > 255 || render.height > 255
        || static_cast<unsigned>(render.width) * render.height > 0x7d00U
        || !render.decoded_segment || !render.planar_segment || render.decoded_segment > 0xf82f
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x47c6U, 0x12fU}, {0x5b6cU, 0x29U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto mask_segment = static_cast<std::uint16_t>(render.decoded_segment + 0x7d0U);
    if (byte(0x55ae) != 1 || byte(0xda05) != 4 || byte(0x4368) != 4
        || word(0x010a) != 0 || word(0x010c) != render.decoded_segment
        || word(0x4348) != render.width || word(0x434a) != render.height
        || word(0x434c) != 0 || word(0x434e) != render.planar_segment
        || word(0x4350) != 0 || word(0x4352) != mask_segment
        || prior.si < 0x594c || prior.si > 0x59a6 || (prior.si - 0x594cU) % 6U) return out;
    for (unsigned i = 0; i < 4; ++i)
        if (byte(prior.si + i) != game[prior.si - 0x100U + i]) return out;
    const auto x = word(prior.si), y = word(prior.si + 2U);
    if (!x || !y) return out;
    out.effects = {"millennium-base-mask-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    unsigned source = 0, dest = 0;
    for (unsigned col = 0; col < render.width; ++col) {
        unsigned value = 0, mask = 0xc0;
        for (unsigned row = 0; row < render.height; ++row) {
            const auto pixel = memory.read_dos_owned_byte(render.decoded_segment, static_cast<std::uint16_t>(source++));
            if (!pixel) { out.effects.effects.clear(); return out; }
            if (!*pixel) value |= mask;
            mask >>= 2U;
            if (!mask) { put(mask_segment, dest++, MemoryTransferElementWidth::byte, value); value = 0; mask = 0xc0; }
        }
        if (!(mask & 0x80U)) {
            const auto padding = 0xffU >> ((render.height & 3U) * 2U);
            put(mask_segment, dest++, MemoryTransferElementWidth::byte, value | padding);
        }
    }
    put(cs, 0x47c4, MemoryTransferElementWidth::word, 1);
    // $5b76/$5b7b load the X/Y descriptor before INT $91 function $1b.
    put(cs, 0x435c, MemoryTransferElementWidth::word, *x);
    put(cs, 0x435a, MemoryTransferElementWidth::word, *y);
    out.checkpoint = prior;
    out.checkpoint.base_occupied_phase = 3;
    out.checkpoint.next_instruction = 0x5b82;
    out.checkpoint.next_target = 0x0124;
    out.checkpoint.ax = 0x1b;
    out.checkpoint.si = static_cast<std::uint16_t>(prior.si + 4U);
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

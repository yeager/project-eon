#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

namespace eon {

// $af6b calls the same $4e80 rectangle clear used by the low map commands.
// Its return is the call to $ae3a, not the $792d object-stream continuation.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
draw_millennium_dos_research_object_map_clear(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> driver, std::uint16_t driver_segment,
    const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research object clear requires the owned EGA rectangle and driver";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xaf6e || prior.next_target != 0x4e80
        || vga.generation != prior.generation || !vga.function_zero_complete
        || vga.original_bios_observed || vga.current_mode != 0x0e || !driver_segment
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    try { static_cast<void>(parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return out; }
    const auto byte = [&](std::uint16_t seg, std::uint16_t at) { return memory.read_dos_owned_byte(seg, at); };
    const auto word = [&](std::uint16_t seg, std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = prior.game_segment;
    const auto pool = word(cs, 0x0114);
    const bool command = prior.cx == 0xaf50 && prior.ax >= 4
        && (prior.ax - 4U) % 0x50U == 0 && (prior.ax - 4U) / 0x50U < 32
        && word(cs, 0x0112) == 4 && pool && *pool
        && word(cs, 0xda2a) == prior.ax && byte(cs, 0x75a9) == 0x47
        && memory.read_dos_owned_byte(*pool, prior.ax) == 6;
    if (word(0, 0x244) != 0 || word(0, 0x246) != driver_segment || byte(cs, 0x07d8) != 0
        || (byte(cs, 0xda05) != 4 && !command) || byte(cs, 0xda3a) != 1) return out;
    for (const auto& [start, count] : {std::pair{0xaf50U, 0x24U}, {0x4e76U, 0x26U},
             {0x4d8U, 0x17U}, {0x498U, 0x20U}, {0x124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x27aU, 0x28U},
             {0x29bU, 8U}, {0x571U, 0x107U}, {0xc17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(driver_segment, static_cast<std::uint16_t>(start + i)) != driver[start + i]) return out;
    if (word(cs, 0x4e76) != 33 || word(cs, 0x4e78) != 0 || word(cs, 0x4e7a) != 167
        || word(cs, 0x4e7c) != 320 || word(cs, 0x4e7e) != 0 || word(driver_segment, 0x80) != 0xa000
        || word(driver_segment, 0x82) != 0 || word(driver_segment, 0x84) != 0
        || word(driver_segment, 0x86) != 199 || word(driver_segment, 0x88) != 319
        || byte(driver_segment, 0x92) != 0) return out;
    out.effects = {"millennium-research-object-map-clear-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U, at,
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [offset, value] : {std::pair{0x4d7U, 0U}, {0xda02U, 15U}, {0x11eU, 15U}})
        put({NativeRuntimeAddressSpace::dos_segmented, cs, offset}, static_cast<std::uint8_t>(value));
    put({NativeRuntimeAddressSpace::dos_segmented, driver_segment, 0x8d}, 0);
    // Same clipped EGA function-seven rectangle and aperture addressing as $792a.
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned y = 33; y < 200; ++y)
            for (unsigned x = 0; x < 80; ++x)
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                    33U * 40U + (y - 33U) * 80U + x}, 0);
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xaf71;
    out.checkpoint.next_target = 0xae3a;
    out.accepted = true;
    out.error.clear();
    return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_research_object_map_icon(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research object icon requires the owned $ae3a call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xaf71 || prior.next_target != 0xae3a
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0xaf6eU, 3U}, {0xae3aU, 6U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.ax = 0x71;
    out.checkpoint.next_instruction = 0xae40;
    out.checkpoint.next_target = 0x5b1f;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

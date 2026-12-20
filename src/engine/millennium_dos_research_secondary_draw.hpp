#pragma once

#include "engine/millennium_dos_research_secondary_geometry.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "data/millennium_dos_video_driver.hpp"

namespace eon {

struct MillenniumDosSecondaryDraw {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    // The host must commit the verified video driver's port operations.
    bool requires_vga_port_commit = true;
    std::uint16_t next_instruction = 0;
};

// $4e17 draws row six after $4e4f's mouse bounds. The aligned EGA $0c
// pass is overwritten by the $07 fill. No screen save occurs here.
[[nodiscard]] inline MillenniumDosSecondaryDraw draw_millennium_dos_secondary_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation, std::uint16_t cs,
    const MillenniumDosSecondaryGeometry& geometry, std::span<const std::uint8_t> video,
    std::uint16_t video_segment) {
    MillenniumDosSecondaryDraw out;
    out.error = "Secondary draw requires owned row-six geometry and EGA driver state";
    if (!generation || !cs || !video_segment || !geometry.accepted
        || geometry.return_instruction != 0x4d5f || geometry.resume_target != 0x4e17
        || geometry.mouse_requests[0].function != 8 || geometry.mouse_requests[0].minimum != 52
        || geometry.mouse_requests[0].maximum != 166 || geometry.mouse_requests[1].function != 7
        || geometry.mouse_requests[1].minimum != 64 || geometry.mouse_requests[1].maximum != 568
        || !vga.function_zero_complete || vga.original_bios_observed || vga.generation != generation
        || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || video.size() != 4632 || to_hex(sha256(video))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    constexpr unsigned required = 0x13aU;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x4e17U, 0x38U}, {0x04d8U, 0x17U},
             {0x0498U, 0x20U}, {0x0124U, 13U}, {0x49caU, 12U}, {0x4d28U, 4U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (word(0x4d28) != 7 || word(0x4d2a) != 15
        || word(0x07e2) != 64 || word(0x07e4) != 568 || word(0x07e6) != 52 || word(0x07e8) != 166
        || byte(0xda13) != 6 || byte(0xda05) != 4 || byte(0x07d8) != 0
        || memory.read_dos_owned_byte(0, 0x0244) != 0 || memory.read_dos_owned_byte(0, 0x0245) != 0
        || memory.read_dos_owned_byte(0, 0x0246) != static_cast<std::uint8_t>(video_segment)
        || memory.read_dos_owned_byte(0, 0x0247) != static_cast<std::uint8_t>(video_segment >> 8U)) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(video_segment, static_cast<std::uint16_t>(start + i))
                != video[start + i]) return out;
    try { static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return out; }
    out.effects = {"millennium-secondary-draw-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t segment, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, segment, at}, width, value);
    };
    using W = MemoryTransferElementWidth;
    for (const auto& [at, value] : {std::pair{0x4d20U, 48U}, {0x4d22U, 28U}, {0x4d24U, 128U}, {0x4d26U, 264U}})
        dos(cs, at, W::word, static_cast<std::uint16_t>(value));
    for (const auto& [at, value] : {std::pair{0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}})
        dos(cs, at, W::byte, static_cast<std::uint16_t>(value));
    dos(video_segment, 0x008d, W::byte, 0);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned y = 48; y < 176; ++y) for (unsigned x = 7; x < 73; ++x)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), y * 80U + x},
                W::byte, plane < 3 ? 255 : 0);
    out.next_instruction = 0x9fcd;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_f4_label_presentation.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// MCGA's AH=1 text handler writes an opaque 8x8 glyph into a 320-byte
// scanline. Coordinates are expressed in the 640-wide presentation space
// used by the shared SDL text overlay, with each MCGA pixel doubled in X.
[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation::SelectedText>
capture_millennium_dos_home_order_mcga_text(const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation,
    std::uint16_t game_segment, std::uint16_t driver_segment, const AdmittedGameText& token) {
    if (!generation || vga.generation != generation || !vga.function_zero_complete
        || vga.original_bios_observed || vga.current_mode != 0x13 || !game_segment || !driver_segment
        || !token.source_size || token.source_size != token.original_text.size() || token.source_size > 40)
        return std::nullopt;
    const auto byte = [&](std::uint16_t seg, std::uint16_t at) {
        return memory.read_dos_owned_byte(seg, at);
    };
    const auto vector_lo = byte(0, 0x024c), vector_hi = byte(0, 0x024d);
    const auto seg_lo = byte(0, 0x024e), seg_hi = byte(0, 0x024f);
    const auto lo = byte(driver_segment, 0x20), hi = byte(driver_segment, 0x21);
    const auto fg = byte(driver_segment, 0x24), bg = byte(driver_segment, 0x25);
    if (vector_lo != 0 || vector_hi != 0 || !seg_lo || !seg_hi
        || (*seg_lo | (static_cast<unsigned>(*seg_hi) << 8U)) != driver_segment
        || byte(game_segment, 0x05c8) != 0 || !lo || !hi || !fg || !bg) return std::nullopt;
    const unsigned cursor = *lo | (static_cast<unsigned>(*hi) << 8U);
    if (cursor + 7U * 320U + token.source_size * 8U > 64000U) return std::nullopt;
    const auto width = static_cast<std::uint16_t>(token.source_size * 16U);
    return MillenniumDosF4LabelPresentation::SelectedText{token,
        static_cast<std::uint16_t>((cursor % 320U) * 2U), static_cast<std::uint16_t>(cursor / 320U),
        width, 8, width, *fg, *bg, true, false, {}};
}

} // namespace eon

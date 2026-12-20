#pragma once

#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"
#include "engine/native_runtime_memory.hpp"
#include "engine/millennium_dos_paragraph_arena.hpp"
#include "engine/millennium_dos_virtual_vga_eon_palette_block.hpp"

namespace eon {
struct MillenniumDosTitleMcgaFunctionNineteenResult {
    std::uint64_t generation = 0;
    std::uint16_t driver_segment = 0, title_segment = 0;
    std::uint16_t count = 0;
    std::uint8_t first_dac_index = 0;
    bool eon_black_dac_prefix = false;
    std::vector<MillenniumDosVirtualVgaEonPaletteBlockWrite> dac_writes;
    NativeRuntimeEffectBatch effects;
};

// Eon policy for the admitted title's first MCGA $19 request. Only the
// non-null source, zero selector and inactive alternate route are supported.
[[nodiscard]] MillenniumDosTitleMcgaFunctionNineteenResult
execute_millennium_dos_title_mcga_function_nineteen(
    std::span<const std::uint8_t> driver_bytes, std::span<const std::uint8_t> title_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver, std::uint64_t generation,
    std::uint16_t title_segment, const MillenniumDosParagraphAllocation& scratch,
    const NativeRuntimeMemory& memory);
}

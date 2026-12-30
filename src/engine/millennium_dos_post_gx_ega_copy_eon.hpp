#pragma once

#include "engine/millennium_dos_post_gx_ega_bridge_eon.hpp"
#include "engine/millennium_dos_video_function_six_ega_plane_copy_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_setup_session.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

namespace eon {

struct MillenniumDosPostGxEgaPortWrite {
    std::uint16_t instruction = 0, port = 0, value = 0;
};

struct MillenniumDosPostGxEgaCopyCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, driver_segment = 0;
    std::uint16_t destination_segment = 0, destination_offset = 0;
    std::uint16_t width_bytes = 0, height = 0, next_instruction = 0;
    std::uint32_t planar_write_count = 0, port_write_count = 0;
    std::string source_sha256;
    bool eon_owned = true, original_execution_observed = false;
    std::uint16_t index = 0;
    std::uint32_t unknown_planar_write_count = 0;
    std::uint32_t ignored_unowned_source_byte_count = 0;
    bool research_status = false;
};

struct MillenniumDosPostGxEgaCopyOutcome {
    std::uint64_t generation = 0;
    MillenniumDosPostGxEgaCopyCheckpoint checkpoint;
    MillenniumDosVideoFunctionSixEgaSetupOutcome setup;
    MillenniumDosVideoFunctionSixEgaPlaneCopyOutcome copy;
    std::vector<MillenniumDosPostGxEgaPortWrite> port_writes;
    NativeRuntimeEffectBatch effects;
    bool eon_owned = true, original_execution_observed = false;
};

struct MillenniumDosPostGxEgaCopyResult {
    std::optional<MillenniumDosPostGxEgaCopyOutcome> outcome;
    std::string error;
};

// Produces the aligned record transfer and ordered port intents.
// Applying device state and memory effects remains the caller's transaction.
class MillenniumDosPostGxEgaCopyEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxEgaCopyResult execute_sprite_unaligned(
        std::span<const std::uint8_t> driver_bytes, const MillenniumDosPostGxEgaBridgeOutcome& bridge,
        const MillenniumDosVirtualVgaEonCheckpoint& vga, const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxEgaCopyResult execute_sprite(
        std::span<const std::uint8_t> driver_bytes, const MillenniumDosPostGxEgaBridgeOutcome& bridge,
        const MillenniumDosVirtualVgaEonCheckpoint& vga, const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxEgaCopyResult execute(
        std::span<const std::uint8_t> driver_bytes,
        const MillenniumDosPostGxEgaBridgeOutcome& bridge,
        const MillenniumDosPostGxRecordRenderCheckpoint& render,
        const MillenniumDosVirtualVgaEonCheckpoint& vga, const NativeRuntimeMemory& memory);
};

} // namespace eon

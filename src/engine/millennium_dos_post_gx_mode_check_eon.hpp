#pragma once

#include "engine/millennium_dos_post_gx_video_dispatch_eon.hpp"
#include "engine/millennium_dos_virtual_vga_eon_palette_block.hpp"

namespace eon {

enum class MillenniumDosPostGxModeBoundary {
    video_driver_call,
    video_setup_private_call
};

struct MillenniumDosPostGxModeCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0;
    std::uint8_t mode = 0;
    MillenniumDosPostGxModeBoundary boundary =
        MillenniumDosPostGxModeBoundary::video_driver_call;
    std::uint16_t next_call = 0;
    std::uint16_t next_target = 0;
    std::uint16_t ax = 0;
    std::optional<std::uint16_t> es;
    std::optional<std::uint16_t> bx;
    bool eon_owned = true;
    bool original_bios_observed = false;
    bool original_private_interrupt_observed = false;
    std::optional<std::uint32_t> mcga_first_source_offset;
    std::optional<std::uint16_t> mcga_filename_offset;
    std::optional<std::uint16_t> mcga_eon_file_handle;
    std::optional<std::uint32_t> mcga_eon_seek_offset;
    bool mcga_eon_file_closed = false;
    std::optional<std::uint16_t> mcga_eon_record_segment;
    std::optional<std::uint32_t> mcga_eon_payload_bytes;
    bool mcga_eon_palette_prepared = false;
    std::vector<MillenniumDosVirtualVgaEonPaletteBlockWrite> mcga_eon_dac_writes;
    bool mcga_eon_bios_returned = false;
    std::optional<std::uint16_t> mcga_eon_loader_return;
    std::optional<std::uint16_t> mcga_eon_caller_return;
};

struct MillenniumDosPostGxModeResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxModeCheckpoint checkpoint;
};

// Continues the directory loader's mode check. Stops before the video driver
// call for mode 1, or before the video setup private call otherwise.
class MillenniumDosPostGxModeCheckEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxModeResult return_mcga_caller(
        std::span<const std::uint8_t> game, const MillenniumDosPostGxModeCheckpoint& mode,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxModeResult return_mcga_loader(
        std::span<const std::uint8_t> game, const MillenniumDosPostGxModeCheckpoint& mode,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxModeResult apply_mcga_palette(
        std::span<const std::uint8_t> game, const MillenniumDosPostGxModeCheckpoint& mode,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxModeResult prepare_mcga_palette(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
        const MillenniumDosPostGxModeCheckpoint& mode,
        const NativeRuntimeMemory& memory, NativeRuntimeEffectBatch& effects);
    [[nodiscard]] static MillenniumDosPostGxModeResult finish_mcga_loader(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
        const MillenniumDosPostGxModeCheckpoint& mode,
        std::uint16_t buffer_segment, std::uint16_t buffer_paragraphs,
        const NativeRuntimeMemory& memory, NativeRuntimeEffectBatch& effects);
    [[nodiscard]] static MillenniumDosPostGxModeResult read_mcga_header(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
        const MillenniumDosPostGxModeCheckpoint& mode,
        const MillenniumDosPostGxDirectoryEonCheckpoint& directory,
        std::uint16_t buffer_segment, std::uint16_t buffer_paragraphs,
        const NativeRuntimeMemory& memory, NativeRuntimeEffectBatch& effects);
    [[nodiscard]] static MillenniumDosPostGxModeResult open_mcga_loader(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
        const MillenniumDosPostGxModeCheckpoint& mode,
        const MillenniumDosPostGxDirectoryEonCheckpoint& directory,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxModeResult prepare_mcga_loader(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxModeCheckpoint& mode,
        const MillenniumDosPostGxDirectoryEonCheckpoint& directory,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxModeResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxDirectoryEonCheckpoint& directory,
        const NativeRuntimeMemory& memory);
};

} // namespace eon

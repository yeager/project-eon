#pragma once

#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include "engine/millennium_dos_virtual_vga_eon_palette.hpp"
#include "engine/native_runtime_memory.hpp"

#include <SDL3/SDL.h>

#include <cstdint>
#include <memory>
#include <array>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

// This describes an Eon-owned host framebuffer target. DOS mode numbers are
// retained only as the selected driver's request identity; this type carries
// no BIOS/INT 91h result and does not change the SDL window's display mode.
struct MillenniumDosSdlFramebufferSpec {
    std::uint64_t generation = 0;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    std::uint8_t requested_dos_mode = 0;
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    SDL_PixelFormat pixel_format = SDL_PIXELFORMAT_RGBA32;
    std::uint8_t bytes_per_pixel = 4;
};

// Resolve only a matching, hash-admitted Eon video request and function-zero
// plan. The generation comes from the function-zero service so an old driver
// request cannot be attached to a later runtime session.
[[nodiscard]] std::optional<MillenniumDosSdlFramebufferSpec>
millennium_dos_sdl_framebuffer_spec(
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero,
    std::string& error);

// Composes only pixels for which all four EGA plane bytes are present in
// Eon-owned runtime memory. Unknown display memory stays transparent.
[[nodiscard]] std::optional<std::vector<std::uint8_t>>
millennium_dos_ega_planar_overlay_rgba(
    std::span<const NativeRuntimeMemoryCell> cells,
    const std::array<MillenniumDosVirtualVgaEonRgb6, 16>& palette,
    std::string& error);

[[nodiscard]] inline auto millennium_dos_ega_planar_overlay_rgba(
    const NativeRuntimeMemoryCheckpoint& memory,
    const std::array<MillenniumDosVirtualVgaEonRgb6, 16>& palette, std::string& error) {
    return millennium_dos_ega_planar_overlay_rgba(memory.initialized_bytes, palette, error);
}

// Present only known mode-13h aperture bytes with known DAC entries.
[[nodiscard]] std::optional<std::vector<std::uint8_t>>
millennium_dos_mcga_overlay_rgba(
    std::span<const NativeRuntimeMemoryCell> cells,
    const std::array<std::optional<MillenniumDosVirtualVgaEonRgb6>, 256>& palette,
    std::string& error);

[[nodiscard]] inline auto millennium_dos_mcga_overlay_rgba(
    const NativeRuntimeMemoryCheckpoint& memory,
    const std::array<std::optional<MillenniumDosVirtualVgaEonRgb6>, 256>& palette,
    std::string& error) {
    return millennium_dos_mcga_overlay_rgba(memory.initialized_bytes, palette, error);
}

// Convert a six-bit EGA attribute palette value to RGB6 for SDL presentation.
[[nodiscard]] std::optional<MillenniumDosVirtualVgaEonRgb6>
millennium_dos_ega_attribute_color(std::uint8_t value) noexcept;

// Owns a zero-initialized RGBA CPU frame and a streaming SDL texture at the
// selected legacy driver's native pixel dimensions. It is an Eon presentation
// resource only: it never changes the window mode, returns DOS registers, or
// completes the private INT 91h/BIOS boundary.
class MillenniumDosSdlFramebuffer final {
public:
    MillenniumDosSdlFramebuffer() = default;
    ~MillenniumDosSdlFramebuffer();
    MillenniumDosSdlFramebuffer(const MillenniumDosSdlFramebuffer&) = delete;
    MillenniumDosSdlFramebuffer& operator=(const MillenniumDosSdlFramebuffer&) = delete;
    MillenniumDosSdlFramebuffer(MillenniumDosSdlFramebuffer&& other) noexcept;
    MillenniumDosSdlFramebuffer& operator=(MillenniumDosSdlFramebuffer&& other) noexcept;

    [[nodiscard]] bool create(
        SDL_Renderer* renderer,
        const MillenniumDosVideoDriverEonCheckpoint& driver,
        const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero,
        std::string& error);
    void reset() noexcept;

    [[nodiscard]] bool valid() const noexcept { return texture_ != nullptr; }
    [[nodiscard]] const MillenniumDosSdlFramebufferSpec& spec() const noexcept {
        return spec_;
    }
    [[nodiscard]] std::span<std::uint8_t> pixels() noexcept { return pixels_; }
    [[nodiscard]] std::span<const std::uint8_t> pixels() const noexcept { return pixels_; }

    // Uploads the owned full-frame RGBA bytes to the streaming texture.
    [[nodiscard]] bool upload(std::string& error);
    // Draws this target into the supplied rectangle on the renderer used by
    // create(). The SDL renderer is borrowed and must outlive this object.
    [[nodiscard]] bool render(const SDL_FRect& destination, std::string& error) const;

private:
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;
    MillenniumDosSdlFramebufferSpec spec_{};
    std::vector<std::uint8_t> pixels_;
};

} // namespace eon

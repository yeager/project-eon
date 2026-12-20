#include "engine/millennium_dos_sdl_framebuffer.hpp"

#include <limits>
#include <array>
#include <algorithm>
#include <utility>

namespace eon {

std::optional<MillenniumDosSdlFramebufferSpec>
millennium_dos_sdl_framebuffer_spec(
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero,
    std::string& error) {
    const auto& request = driver.video_mode_request;
    if (function_zero.generation == 0
        || !driver.exact_leaf_hash_admitted
        || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed
        || !request.eon_provenance
        || request.sdl_applied
        || driver.driver_kind != function_zero.driver_kind
        || request.mode != function_zero.requested_mode) {
        error = "Millennium SDL framebuffer requires one matching active Eon video request";
        return std::nullopt;
    }

    MillenniumDosSdlFramebufferSpec spec;
    spec.generation = function_zero.generation;
    spec.driver_kind = driver.driver_kind;
    spec.requested_dos_mode = request.mode;
    switch (driver.driver_kind) {
    case MillenniumDosVideoDriverKind::mcga:
        if (request.mode != 0x13 || request.width != 320 || request.height != 200) {
            error = "Millennium MCGA SDL framebuffer request does not match the admitted profile";
            return std::nullopt;
        }
        spec.width = 320;
        spec.height = 200;
        break;
    case MillenniumDosVideoDriverKind::ega640:
        if (request.mode != 0x0e || request.width != 640 || request.height != 200) {
            error = "Millennium EGA SDL framebuffer request does not match the admitted profile";
            return std::nullopt;
        }
        spec.width = 640;
        spec.height = 200;
        break;
    default:
        error = "Unsupported Millennium DOS SDL framebuffer profile";
        return std::nullopt;
    }
    error.clear();
    return spec;
}

std::optional<MillenniumDosVirtualVgaEonRgb6>
millennium_dos_ega_attribute_color(const std::uint8_t value) noexcept {
    if (value > 0x3f) return std::nullopt;
    // EGA has two bits per channel. Bits 2..0 carry the high bits and
    // bits 5..3 the low bits of red, green and blue respectively.
    const auto channel = [value](const unsigned high_bit, const unsigned low_bit) {
        return static_cast<std::uint8_t>((((value >> high_bit) & 1U) * 2U
            + ((value >> low_bit) & 1U)) * 21U);
    };
    return MillenniumDosVirtualVgaEonRgb6{channel(2, 5), channel(1, 4), channel(0, 3)};
}

std::optional<std::vector<std::uint8_t>> millennium_dos_ega_planar_overlay_rgba(
    const std::span<const NativeRuntimeMemoryCell> cells,
    const std::array<MillenniumDosVirtualVgaEonRgb6, 16>& palette,
    std::string& error) {
    constexpr std::size_t plane_bytes = 16'000;
    std::array<std::array<std::uint8_t, plane_bytes>, 4> planes{};
    std::array<std::array<bool, plane_bytes>, 4> known{};
    for (const auto& cell : cells) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::ega_planar) continue;
        if (!cell.location.segment || *cell.location.segment >= planes.size()
            || cell.location.offset >= 0x10000U) {
            error = "EGA planar runtime memory checkpoint contains an invalid cell";
            return std::nullopt;
        }
        // The visible 640x200 page starts at offset zero. Each EGA plane
        // also owns 64 KiB of address space, including off-screen bytes.
        if (cell.location.offset >= plane_bytes) continue;
        const auto plane = static_cast<std::size_t>(*cell.location.segment);
        const auto offset = static_cast<std::size_t>(cell.location.offset);
        if (known[plane][offset] && planes[plane][offset] != cell.value) {
            error = "EGA planar runtime memory contains conflicting cells";
            return std::nullopt;
        }
        planes[plane][offset] = cell.value;
        known[plane][offset] = true;
    }

    constexpr std::size_t width = 640;
    constexpr std::size_t height = 200;
    std::vector<std::uint8_t> rgba(width * height * 4U, 0);
    bool has_visible_pixels = false;
    const auto to_rgba = [](const std::uint8_t component) {
        return static_cast<std::uint8_t>((component << 2U) | (component >> 4U));
    };
    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            const auto offset = y * 80U + x / 8U;
            bool all_planes_known = true;
            std::uint8_t color_index = 0;
            const auto bit = static_cast<std::uint8_t>(0x80U >> (x & 7U));
            for (std::size_t plane = 0; plane < planes.size(); ++plane) {
                all_planes_known = all_planes_known && known[plane][offset];
                if ((planes[plane][offset] & bit) != 0)
                    color_index = static_cast<std::uint8_t>(color_index | (1U << plane));
            }
            if (!all_planes_known) continue;
            const auto pixel = (y * width + x) * 4U;
            const auto& color = palette[color_index];
            if (color.red > 63 || color.green > 63 || color.blue > 63) {
                error = "EGA palette contains a non-RGB6 color";
                return std::nullopt;
            }
            rgba[pixel] = to_rgba(color.red);
            rgba[pixel + 1U] = to_rgba(color.green);
            rgba[pixel + 2U] = to_rgba(color.blue);
            rgba[pixel + 3U] = 0xffU;
            has_visible_pixels = true;
        }
    }
    if (!has_visible_pixels) {
        error = "EGA planar runtime memory has no pixels initialized across all four planes";
        return std::nullopt;
    }
    error.clear();
    return rgba;
}

std::optional<std::vector<std::uint8_t>> millennium_dos_mcga_overlay_rgba(
    const std::span<const NativeRuntimeMemoryCell> cells,
    const std::array<std::optional<MillenniumDosVirtualVgaEonRgb6>, 256>& palette,
    std::string& error) {
    constexpr std::size_t visible_bytes = 320U * 200U;
    struct Byte { std::uint8_t value = 0, priority = 0; bool conflict = false; };
    std::array<Byte, visible_bytes> aperture{};
    for (const auto& cell : cells) {
        const auto& location = cell.location;
        std::uint64_t physical = 0;
        std::uint8_t priority = 0;
        if (location.address_space == NativeRuntimeAddressSpace::linear) {
            if (location.segment) {
                error = "MCGA runtime memory contains an invalid linear cell";
                return std::nullopt;
            }
            physical = location.offset;
            priority = 1;
        } else if (location.address_space == NativeRuntimeAddressSpace::dos_segmented) {
            if (!location.segment || location.offset >= 0x10000U) {
                error = "MCGA runtime memory contains an invalid DOS cell";
                return std::nullopt;
            }
            physical = static_cast<std::uint64_t>(*location.segment) * 16U + location.offset;
            priority = 1;
        } else {
            continue;
        }
        if (physical < 0xa0000U || physical >= 0xa0000U + visible_bytes) continue;
        auto& byte = aperture[static_cast<std::size_t>(physical - 0xa0000U)];
        if (priority > byte.priority) byte = {cell.value, priority, false};
        else if (priority == byte.priority && byte.value != cell.value) byte.conflict = true;
    }
    std::vector<std::uint8_t> rgba(visible_bytes * 4U, 0);
    bool visible = false;
    const auto channel = [](const std::uint8_t value) {
        return static_cast<std::uint8_t>((value << 2U) | (value >> 4U));
    };
    for (std::size_t i = 0; i < aperture.size(); ++i) {
        const auto& byte = aperture[i];
        if (!byte.priority || byte.conflict || !palette[byte.value]) continue;
        const auto color = *palette[byte.value];
        if (color.red > 63 || color.green > 63 || color.blue > 63) {
            error = "MCGA palette contains a non-RGB6 color";
            return std::nullopt;
        }
        rgba[i * 4U] = channel(color.red);
        rgba[i * 4U + 1U] = channel(color.green);
        rgba[i * 4U + 2U] = channel(color.blue);
        rgba[i * 4U + 3U] = 255;
        visible = true;
    }
    if (!visible) {
        error = "MCGA aperture has no bytes with known palette entries";
        return std::nullopt;
    }
    error.clear();
    return rgba;
}

MillenniumDosSdlFramebuffer::~MillenniumDosSdlFramebuffer() {
    reset();
}

MillenniumDosSdlFramebuffer::MillenniumDosSdlFramebuffer(
    MillenniumDosSdlFramebuffer&& other) noexcept
    : renderer_(std::exchange(other.renderer_, nullptr)),
      texture_(std::exchange(other.texture_, nullptr)),
      spec_(std::exchange(other.spec_, {})),
      pixels_(std::move(other.pixels_)) {}

MillenniumDosSdlFramebuffer& MillenniumDosSdlFramebuffer::operator=(
    MillenniumDosSdlFramebuffer&& other) noexcept {
    if (this == &other) return *this;
    reset();
    renderer_ = std::exchange(other.renderer_, nullptr);
    texture_ = std::exchange(other.texture_, nullptr);
    spec_ = std::exchange(other.spec_, {});
    pixels_ = std::move(other.pixels_);
    return *this;
}

bool MillenniumDosSdlFramebuffer::create(
    SDL_Renderer* renderer,
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero,
    std::string& error) {
    reset();
    if (!renderer) {
        error = "Millennium SDL framebuffer requires an active SDL renderer";
        return false;
    }
    const auto resolved = millennium_dos_sdl_framebuffer_spec(
        driver, function_zero, error);
    if (!resolved) return false;

    const auto pixel_count = static_cast<std::size_t>(resolved->width)
        * static_cast<std::size_t>(resolved->height);
    if (pixel_count > std::numeric_limits<std::size_t>::max() / resolved->bytes_per_pixel) {
        error = "Millennium SDL framebuffer allocation size overflows";
        return false;
    }

    std::vector<std::uint8_t> next_pixels;
    try {
        next_pixels.assign(pixel_count * resolved->bytes_per_pixel, 0);
    } catch (const std::exception&) {
        error = "Unable to allocate Millennium SDL framebuffer pixels";
        return false;
    }

    SDL_Texture* next_texture = SDL_CreateTexture(renderer,
        resolved->pixel_format, SDL_TEXTUREACCESS_STREAMING,
        resolved->width, resolved->height);
    if (!next_texture) {
        error = std::string("Unable to create Millennium SDL framebuffer texture: ")
            + SDL_GetError();
        return false;
    }
    if (!SDL_SetTextureScaleMode(next_texture, SDL_SCALEMODE_NEAREST)
        || !SDL_SetTextureBlendMode(next_texture, SDL_BLENDMODE_NONE)) {
        error = std::string("Unable to configure Millennium SDL framebuffer texture: ")
            + SDL_GetError();
        SDL_DestroyTexture(next_texture);
        return false;
    }

    renderer_ = renderer;
    texture_ = next_texture;
    spec_ = *resolved;
    pixels_ = std::move(next_pixels);
    error.clear();
    return true;
}

void MillenniumDosSdlFramebuffer::reset() noexcept {
    if (texture_) SDL_DestroyTexture(texture_);
    texture_ = nullptr;
    renderer_ = nullptr;
    spec_ = {};
    pixels_.clear();
}

bool MillenniumDosSdlFramebuffer::upload(std::string& error) {
    if (!renderer_ || !texture_ || pixels_.size()
            != static_cast<std::size_t>(spec_.width) * spec_.height * spec_.bytes_per_pixel) {
        error = "Millennium SDL framebuffer is not initialized";
        return false;
    }
    const auto pitch = static_cast<int>(spec_.width) * spec_.bytes_per_pixel;
    if (!SDL_UpdateTexture(texture_, nullptr, pixels_.data(), pitch)) {
        error = std::string("Unable to upload Millennium SDL framebuffer: ") + SDL_GetError();
        return false;
    }
    error.clear();
    return true;
}

bool MillenniumDosSdlFramebuffer::render(
    const SDL_FRect& destination, std::string& error) const {
    if (!renderer_ || !texture_) {
        error = "Millennium SDL framebuffer is not initialized";
        return false;
    }
    if (!SDL_RenderTexture(renderer_, texture_, nullptr, &destination)) {
        error = std::string("Unable to render Millennium SDL framebuffer: ") + SDL_GetError();
        return false;
    }
    error.clear();
    return true;
}

} // namespace eon

#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <stdexcept>
#include <utility>
#include <vector>

namespace eon {
namespace {

constexpr std::array<std::uint32_t, 8> selection_source_addresses{{
    0x1ffc8, 0x1ee10, 0x1ffca, 0x1ffcc,
    0x1ffce, 0x1ee12, 0x1ffd0, 0x1ffd2,
}};

[[nodiscard]] std::uint16_t decode_word(const std::span<const std::uint8_t> bytes) {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytes[0]) << 8U) | bytes[1]);
}

[[nodiscard]] std::uint16_t select_word(const std::uint16_t current,
    const std::uint16_t adjustment, const std::uint16_t lower,
    const std::uint16_t upper) {
    const auto sum = static_cast<std::uint16_t>(current + adjustment);
    if (static_cast<std::int16_t>(adjustment) < 0) {
        return static_cast<std::int16_t>(sum) < 0 || sum < lower ? lower : sum;
    }
    return sum < upper ? sum : upper;
}

} // namespace

DeuterosAmigaInputSelectionEonCompatibilityService::
DeuterosAmigaInputSelectionEonCompatibilityService(const std::uint64_t generation) {
    if (generation == 0)
        throw std::invalid_argument("Deuteros Eon selection requires a nonzero generation");
    checkpoint_.generation = generation;
    checkpoint_.routine_sha256 = std::string(routine_sha256);
    checkpoint_.source_addresses = selection_source_addresses;
}

DeuterosAmigaInputSelectionEonResult
DeuterosAmigaInputSelectionEonCompatibilityService::advance_mouse_motion(
    const DeuterosAmigaInputDeviceEonResult& input,
    const std::span<const std::uint8_t> original_stage_bytes,
    const std::uint32_t stage_destination,
    NativeRuntimeMemory& memory) {
    const auto reject = [&](std::string message) {
        return DeuterosAmigaInputSelectionEonResult{
            false, std::move(message), checkpoint_};
    };
    if (!input.accepted
        || input.disposition
            != DeuterosAmigaInputDeviceEonHostEventDisposition::stopped_before_unknown_service
        || input.callback_stop_address != 0x20118
        || input.checkpoint.generation != checkpoint_.generation
        || !input.checkpoint.sdl_event_mapping_installed
        || input.checkpoint.last_event_class != std::optional<std::uint8_t>{2}
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x00ff}
        || !input.checkpoint.last_mouse_x || !input.checkpoint.last_mouse_y
        || input.checkpoint.host_event_count <= checkpoint_.last_host_event_count) {
        return reject("Deuteros Eon selection requires the next admitted mouse-motion callback at $20118");
    }
    if (stage_destination != 0x13000 || original_stage_bytes.size() != 0x6ca00
        || to_hex(sha256(original_stage_bytes)) != title_stage_sha256) {
        return reject("Unsupported Deuteros Eon selection title-stage identity");
    }
    constexpr std::uint32_t routine_address = 0x20118;
    constexpr std::size_t routine_size = 168;
    if (routine_address < stage_destination
        || routine_address - stage_destination > original_stage_bytes.size()
        || routine_size > original_stage_bytes.size() - (routine_address - stage_destination)
        || to_hex(sha256(original_stage_bytes.subspan(
            routine_address - stage_destination, routine_size))) != routine_sha256) {
        return reject("Deuteros Eon selection routine bytes changed");
    }
    // The title-stage profile is backed by ADF bytes at $6e000. The
    // preservation map binds this image to ADF offset $7afe6, so its byte
    // offset within the admitted stage source is $11fe6. The pointer's live
    // runtime address ($1ffe6) is not used as a source-buffer offset.
    constexpr std::size_t sprite_image_source_offset = 0x7afe6U - 0x6e000U;
    constexpr std::size_t sprite_image_size = 64;
    constexpr std::size_t sprite_image_header_size = 4;
    constexpr std::string_view sprite_image_sha256 =
        "c09fe3ecd5dfb52b5806fd1960a47e920a025d10195e705c8d2703daf8c2bd39";
    if (sprite_image_source_offset > original_stage_bytes.size()
        || sprite_image_size > original_stage_bytes.size() - sprite_image_source_offset) {
        return reject("Deuteros Eon selection sprite window is outside the admitted title stage");
    }
    const auto sprite_image = original_stage_bytes.subspan(
        sprite_image_source_offset, sprite_image_size);
    if (to_hex(sha256(sprite_image)) != sprite_image_sha256) {
        return reject("Deuteros Eon selection sprite image identity changed");
    }

    DeuterosAmigaInputSelectionEonCheckpoint next = checkpoint_;
    next.last_host_event_count = input.checkpoint.host_event_count;
    for (std::size_t index = 0; index < selection_source_addresses.size(); ++index) {
        const auto bytes = memory.read_linear_range(selection_source_addresses[index], 2);
        if (!bytes) return reject("Deuteros Eon selection source word is not owned");
        next.source_words[index] = decode_word(*bytes);
    }
    if (!memory.read_linear_range(next.graphics_library_base_source, 4))
        return reject("Deuteros Eon selection graphics base cell is not owned");

    next.selected_words = {{
        select_word(next.source_words[0], next.source_words[1],
            next.source_words[2], next.source_words[3]),
        select_word(next.source_words[4], next.source_words[5],
            next.source_words[6], next.source_words[7]),
    }};
    next.graphics_d0 = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(next.selected_words[0] - 0x10U) >> 1U);
    next.graphics_d1 = static_cast<std::uint16_t>(next.selected_words[1] - 6U);
    for (std::size_t row = 0; row < next.modern_sprite_pixel_rows.size(); ++row) {
        const auto row_bytes = sprite_image.subspan(sprite_image_header_size + row * 4U, 4U);
        const auto plane_zero = decode_word(row_bytes.first(2));
        const auto plane_one = decode_word(row_bytes.subspan(2));
        std::uint32_t pixels = 0;
        for (std::uint32_t x = 0; x < 16U; ++x) {
            const auto bit = static_cast<std::uint16_t>(1U << (15U - x));
            const auto code = static_cast<std::uint32_t>(
                ((plane_zero & bit) != 0 ? 1U : 0U)
                | ((plane_one & bit) != 0 ? 2U : 0U));
            pixels = (pixels << 2U) | code;
        }
        next.modern_sprite_pixel_rows[row] = pixels;
    }

    NativeRuntimeEffectBatch effects{
        "deuteros-amiga-input-selection-eon-"
            + std::to_string(checkpoint_.generation) + "-"
            + std::to_string(input.checkpoint.host_event_count),
        true,
        {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt,
                    next.destination_addresses[0]},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
                next.selected_words[0]},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt,
                    next.destination_addresses[1]},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
                next.selected_words[1]},
        },
    };
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    ++next.selection_count;
    checkpoint_ = next;
    return {true, {}, checkpoint_};
}

} // namespace eon

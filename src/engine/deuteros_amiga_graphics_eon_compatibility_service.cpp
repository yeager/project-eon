#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include "data/sha256.hpp"
#include "engine/deuteros_amiga_sprite_pixels.hpp"
#include "engine/deuteros_amiga_sprite_control.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>

namespace eon {
namespace {

constexpr std::uint32_t amiga_address_limit = 0x01000000U;
constexpr std::uint32_t allocation_size = 0x8000U;
constexpr std::uint32_t display_size = 0x7d00U;
constexpr std::uint32_t allocation_search_begin = 0x00ff0000U;
constexpr std::uint32_t allocation_search_limit = 0x00800000U;
constexpr std::uint32_t allocation_alignment = 0x1000U;

bool is_unoccupied(const NativeRuntimeMemoryCheckpoint& memory,
    const std::uint32_t begin, const std::uint32_t size) {
    const auto end = static_cast<std::uint64_t>(begin) + size;
    const NativeRuntimeLocation first{NativeRuntimeAddressSpace::linear, std::nullopt, begin};
    const auto candidate = std::lower_bound(memory.initialized_bytes.begin(),
        memory.initialized_bytes.end(), first,
        [](const NativeRuntimeMemoryCell& cell, const NativeRuntimeLocation& location) {
            return cell.location < location;
        });
    return candidate == memory.initialized_bytes.end()
        || candidate->location.address_space != NativeRuntimeAddressSpace::linear
        || candidate->location.segment.has_value()
        || candidate->location.offset >= end;
}

std::uint32_t reserve_range(const NativeRuntimeMemoryCheckpoint& memory) {
    for (std::uint32_t candidate = allocation_search_begin;
         candidate >= allocation_search_limit;
         candidate -= allocation_alignment) {
        if (static_cast<std::uint64_t>(candidate) + allocation_size <= amiga_address_limit
            && is_unoccupied(memory, candidate, allocation_size)) {
            return candidate;
        }
        if (candidate < allocation_search_limit + allocation_alignment) break;
    }
    throw std::runtime_error("No unoccupied Eon Deuteros display allocation in 24-bit space");
}

} // namespace

DeuterosAmigaGraphicsEonCompatibilityService::
DeuterosAmigaGraphicsEonCompatibilityService(
    const std::uint64_t generation,
    const DeuterosAmigaTitleGraphicsSetupProfile& setup,
    const DeuterosAmigaTitleDisplayClearProfile& clear,
    const NativeRuntimeMemory& memory) {
    if (generation == 0
        || setup.entry_address != 0x1ed80 || setup.library_name_address != 0x1ed02
        || setup.library_name != "graphics.library" || setup.exec_base_address != 4
        || setup.exec_vector != -0x228 || setup.nonzero_result_destination_address != 0x12fec
        || setup.external_display_base_source_address != 0x12ff4
        || setup.palette_destination_address != 0x12ecc
        || setup.palette_count_address != 0x12ec6 || setup.palette_count != 20
        || setup.palette_pointer_address != 0x12ec8
        || setup.palette_words.size() != 20
        || setup.external_display_base_destinations
            != std::array<std::uint32_t, 2>{0x1f168, 0x1f164}
        || setup.derived_pointer_source_address != 0x1f168
        || setup.derived_pointer_destination_address != 0x1f16e
        || setup.derived_pointer_addend != display_size
        || setup.first_callee_sha256 != open_library_caller_sha256
        || setup.following_callee_sha256 != local_setup_caller_sha256
        || setup.palette_sha256 != palette_source_sha256
        || clear.entry_address != 0x1f182
        || clear.destination_pointer_address != 0x1f168
        || clear.iteration_count != 0x1f40 || clear.value != 0
        || clear.write_width_bytes != 4 || clear.return_address != 0x1f194
        || clear.sha256 != clear_loop_sha256
        || clear.iteration_count * clear.write_width_bytes != display_size) {
        throw std::runtime_error("Unsupported Deuteros Eon graphics capability profile");
    }

    const auto increment_high = memory.read_byte(
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed70});
    const auto increment_low = memory.read_byte(
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed71});
    if (!increment_high || !increment_low) {
        throw std::runtime_error("Deuteros graphics setup counter is not initialized in owned memory");
    }

    // The admitted boot bitmap bridge uses the 512 KiB chip-memory policy.
    // The bridge must subsequently establish and verify this View link.
    constexpr std::uint32_t display = 0x8ab00;
    const auto allocation = reserve_range(memory.checkpoint());
    checkpoint_.generation = generation;
    checkpoint_.allocation_base = allocation;
    checkpoint_.library_token = allocation;
    checkpoint_.display_base = display;
    checkpoint_.display_byte_count = display_size;
    checkpoint_.allocation_byte_count = allocation_size;
    checkpoint_.stop_before_address = 0x40498;
    checkpoint_.title_plane_layout_established = false;
    checkpoint_.observation_api_mutated = false;

    const auto counter = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(*increment_high) << 8U) | *increment_low);
    const auto incremented_counter = static_cast<std::uint16_t>(counter + 1U);

    effects_ = {"deuteros-amiga-graphics-eon-compatibility-"
            + std::to_string(generation), true, {}};
    effects_.effects.reserve(allocation_size + 40U);
    const auto add = [this](const std::uint32_t address,
                            const MemoryTransferElementWidth width,
                            const std::uint32_t value) {
        effects_.effects.push_back({effects_.effects.size() + 1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };

    // Reserve the private library token and sprite registry separately from
    // the boot View's display buffer.
    for (std::uint32_t offset = 0; offset < allocation_size; ++offset) {
        add(allocation + offset, MemoryTransferElementWidth::byte, 0);
    }

    // Eon's OpenLibrary result is a capability token. The title's local
    // instructions copy the boot display base and exact original palette.
    add(setup.nonzero_result_destination_address,
        MemoryTransferElementWidth::longword, checkpoint_.library_token);
    add(0x1ed70, MemoryTransferElementWidth::word, incremented_counter);
    for (const auto address : setup.external_display_base_destinations) {
        add(address, MemoryTransferElementWidth::longword, checkpoint_.display_base);
    }
    // The caller's verified $1f182 clear initializes the display independently
    // of the private graphics-library token reservation.
    for (std::uint32_t offset = 0; offset < display_size; offset += 4)
        add(display + offset, MemoryTransferElementWidth::longword, 0);
    add(setup.palette_count_address, MemoryTransferElementWidth::word,
        setup.palette_count);
    add(setup.palette_pointer_address, MemoryTransferElementWidth::longword,
        setup.palette_destination_address);
    for (std::size_t index = 0; index < setup.palette_words.size(); ++index) {
        const auto color = setup.palette_words[index];
        if ((color & 0xf000U) != 0)
            throw std::runtime_error("Deuteros title palette exceeds RGB4 width");
        add(setup.palette_destination_address
                + static_cast<std::uint32_t>(index) * 2U,
            MemoryTransferElementWidth::word, color);
    }
    add(setup.derived_pointer_destination_address,
        MemoryTransferElementWidth::longword, checkpoint_.display_base + display_size);
    add(0x1f16c, MemoryTransferElementWidth::word, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, checkpoint_.display_base);
    add(0x410d8, MemoryTransferElementWidth::longword, checkpoint_.display_base);

    if (checkpoint_.display_base == 0 || (checkpoint_.display_base & 1U) != 0
        || static_cast<std::uint64_t>(checkpoint_.display_base) + display_size
            > amiga_address_limit) {
        throw std::runtime_error("Eon Deuteros display allocation is outside 24-bit memory");
    }
}

std::int16_t DeuterosAmigaGraphicsEonCompatibilityService::execute_title_sprite_setup(
    NativeRuntimeMemory& memory) {
    if (checkpoint_.generation == 0 || checkpoint_.title_sprite_allocated)
        throw std::runtime_error("Deuteros Eon sprite registry is unavailable");
    const auto code = memory.read_linear_range(0x20094, 102);
    const auto base = memory.read_linear_range(0x12fec, 4);
    const auto descriptor = memory.read_linear_range(0x1ffda, 12);
    if (!code || to_hex(sha256(*code)) !=
            "7427cdaa0f716496e21c5ef0f6a8d0850a9606a9b4ffe6e56df599109b0ca947"
        || !base || !descriptor
        || ((static_cast<std::uint32_t>((*base)[0]) << 24U)
            | (static_cast<std::uint32_t>((*base)[1]) << 16U)
            | (static_cast<std::uint32_t>((*base)[2]) << 8U) | (*base)[3])
            != checkpoint_.library_token)
        throw std::runtime_error("Deuteros Eon sprite inputs are not owned and hash-bound");

    // The title clears D0 for FreeSprite(0), then sets D0=-1 for
    // GetSprite. Eon's private registry starts empty, so slot zero is free.
    // GetSprite writes the number at SimpleSprite+10. The caller's later
    // descriptor stores are handled by the checked title continuation.
    NativeRuntimeEffectBatch batch{"deuteros-eon-title-sprite-allocation-"
        + std::to_string(checkpoint_.generation), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffe4},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
    }};
    const auto applied = memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    checkpoint_.title_sprite_allocated = true;
    checkpoint_.title_sprite_number = 0;
    checkpoint_.title_sprite_descriptor = 0x1ffda;
    checkpoint_.title_sprite_stop_before = 0x200f4;
    return checkpoint_.title_sprite_number;
}

void DeuterosAmigaGraphicsEonCompatibilityService::bind_title_sprite_image(
    NativeRuntimeMemory& memory) {
    if (!checkpoint_.title_sprite_allocated || checkpoint_.title_sprite_image_bound)
        throw std::runtime_error("Deuteros Eon sprite image requires a fresh allocation");
    const auto descriptor = memory.read_linear_range(checkpoint_.title_sprite_descriptor, 12);
    const auto pointer = memory.read_linear_range(0x2008e, 4);
    const auto image = memory.read_linear_range(0x1ffe6, 64);
    if (!descriptor || !pointer || !image
        || (*descriptor)[4] != 0 || (*descriptor)[5] != 12
        || (*descriptor)[6] != 0 || (*descriptor)[7] != 10
        || (*descriptor)[8] != 0 || (*descriptor)[9] != 10
        || (*descriptor)[10] != 0 || (*descriptor)[11] != checkpoint_.title_sprite_number
        || (*pointer)[0] != 0 || (*pointer)[1] != 1
        || (*pointer)[2] != 0xff || (*pointer)[3] != 0xe6
        || to_hex(sha256(*image)) !=
            "c09fe3ecd5dfb52b5806fd1960a47e920a025d10195e705c8d2703daf8c2bd39")
        throw std::runtime_error("Deuteros Eon sprite image is detached from the title");
    const auto rows = decode_deuteros_amiga_sprite_rows(*image);
    if (!rows) throw std::runtime_error("Deuteros Eon sprite rows are unavailable");

    // ChangeSprite stores A2 in SimpleSprite then enters MoveSprite.
    // The viewport and sprite-list effects remain pending.
    NativeRuntimeEffectBatch batch{"deuteros-eon-title-sprite-image-"
        + std::to_string(checkpoint_.generation), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, checkpoint_.title_sprite_descriptor},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1ffe6},
    }};
    const auto applied = memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    checkpoint_.title_sprite_image_bound = true;
    checkpoint_.title_sprite_image_address = 0x1ffe6;
    checkpoint_.title_sprite_viewport = 0x12e12;
    checkpoint_.title_sprite_x = 10;
    checkpoint_.title_sprite_y = 10;
    checkpoint_.modern_title_sprite_rows = *rows;
}

void DeuterosAmigaGraphicsEonCompatibilityService::advance_title_sprite_move_prefix(
    NativeRuntimeMemory& memory) {
    if (!checkpoint_.title_sprite_image_bound || checkpoint_.title_sprite_move_prefix_applied
        || checkpoint_.title_sprite_number != 0 || checkpoint_.eon_sprite_slots[0] != 0
        || checkpoint_.eon_sprite_slots[1] != 0)
        throw std::runtime_error("Deuteros Eon MoveSprite requires an empty linked sprite slot");
    const auto descriptor = memory.read_linear_range(checkpoint_.title_sprite_descriptor, 12);
    if (!descriptor || (*descriptor)[0] != 0 || (*descriptor)[1] != 1
        || (*descriptor)[2] != 0xff || (*descriptor)[3] != 0xe6
        || (*descriptor)[10] != 0 || (*descriptor)[11] != 0)
        throw std::runtime_error("Deuteros Eon MoveSprite descriptor is detached");

    // The ROM registers the descriptor and writes its coordinates before
    // checking the viewport. The linked sprite slot is empty in Eon's registry.
    NativeRuntimeEffectBatch batch{"deuteros-eon-title-sprite-move-"
        + std::to_string(checkpoint_.generation), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, checkpoint_.title_sprite_descriptor + 6},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, checkpoint_.title_sprite_x},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, checkpoint_.title_sprite_descriptor + 8},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, checkpoint_.title_sprite_y},
    }};
    const auto applied = memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    checkpoint_.eon_sprite_slots[0] = checkpoint_.title_sprite_descriptor;
    checkpoint_.title_sprite_move_prefix_applied = true;
    checkpoint_.title_sprite_stop_before = 0xfcee02;
}

void DeuterosAmigaGraphicsEonCompatibilityService::advance_title_sprite_control_eon(
    NativeRuntimeMemory& memory) {
    const auto policy = deuteros_amiga_eon_title_sprite_viewport();
    if (!checkpoint_.title_sprite_move_prefix_applied || checkpoint_.eon_sprite_control_written
        || checkpoint_.title_sprite_stop_before != 0xfcee02
        || checkpoint_.title_sprite_viewport != policy.viewport_address
        || checkpoint_.eon_sprite_slots[0] != checkpoint_.title_sprite_descriptor)
        throw std::runtime_error("Deuteros Eon sprite viewport is detached");
    const auto descriptor = memory.read_linear_range(checkpoint_.title_sprite_descriptor, 12);
    const auto image = memory.read_linear_range(checkpoint_.title_sprite_image_address, 4);
    const auto word = [](const std::vector<std::uint8_t>& bytes, std::size_t offset) {
        return static_cast<std::uint16_t>((std::uint16_t(bytes[offset]) << 8U) | bytes[offset + 1]);
    };
    if (!descriptor || !image || word(*descriptor, 0) != 1
        || ((std::uint32_t(word(*descriptor, 0)) << 16U) | word(*descriptor, 2))
            != checkpoint_.title_sprite_image_address || word(*descriptor, 4) != 12
        || word(*descriptor, 6) != checkpoint_.title_sprite_x
        || word(*descriptor, 8) != checkpoint_.title_sprite_y
        || word(*descriptor, 10) != 0)
        throw std::runtime_error("Deuteros Eon sprite control input is not owned");
    // The Eon graphics capability has no ROM GfxBase. Supply only the virtual
    // active View pointer and fields consumed by this calculation. No copper
    // list, raster timing or sprite-list publication is implied.
    constexpr std::uint32_t view = 0x12e00;
    const auto control = deuteros_amiga_sprite_control({word(*descriptor, 6),
        word(*descriptor, 8), word(*descriptor, 4), policy.display_x_offset,
        policy.display_y_offset, policy.viewport_y_offset, policy.viewport_mode, word(*image, 2)});
    const auto loc = [](std::uint32_t address) {
        return NativeRuntimeLocation{NativeRuntimeAddressSpace::linear, std::nullopt, address};
    };
    NativeRuntimeEffectBatch batch{"deuteros-eon-sprite-viewport-control-"
        + std::to_string(checkpoint_.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, loc(checkpoint_.library_token + 0x22), MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, view},
        {2, loc(view + 0x0c), MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, policy.display_y_offset},
        {3, loc(view + 0x0e), MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, policy.display_x_offset},
        {4, loc(policy.viewport_address + 0x1e), MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, policy.viewport_y_offset},
        {5, loc(policy.viewport_address + 0x20), MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, policy.viewport_mode},
        {6, loc(checkpoint_.title_sprite_image_address), MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, control},
    }};
    const auto applied = memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    checkpoint_.eon_sprite_viewport_initialized = true;
    checkpoint_.eon_sprite_control_written = true;
    checkpoint_.eon_sprite_control = control;
    checkpoint_.title_sprite_stop_before = 0xfceed0;
}

bool DeuterosAmigaGraphicsEonCompatibilityService::advance_title_sprite_list_eon(
    NativeRuntimeMemory& memory) {
    if (!checkpoint_.eon_sprite_control_written || checkpoint_.title_sprite_stop_before != 0xfceed0
        || checkpoint_.title_sprite_number != 0 || checkpoint_.eon_sprite_slots[0]
            != checkpoint_.title_sprite_descriptor || checkpoint_.eon_sprite_slots[1] != 0)
        throw std::runtime_error("Deuteros Eon sprite list requires an unlinked owned sprite");
    const auto descriptor = memory.read_linear_range(checkpoint_.title_sprite_descriptor, 12);
    const auto control = memory.read_linear_range(checkpoint_.title_sprite_image_address, 4);
    if (!descriptor || !control || (*descriptor)[10] || (*descriptor)[11]
        || (*descriptor)[4] != 0 || (*descriptor)[5] != 12)
        throw std::runtime_error("Deuteros Eon sprite list input is outside the bounded title case");
    const auto y = static_cast<std::int16_t>(
        (std::uint16_t((*descriptor)[8]) << 8U) | (*descriptor)[9]);
    const bool outside = y > 200 || static_cast<std::int32_t>(y) + 12 < 0;
    const auto encoded = (std::uint32_t((*control)[0]) << 24U)
        | (std::uint32_t((*control)[1]) << 16U) | (std::uint32_t((*control)[2]) << 8U)
        | (*control)[3];
    if (encoded != checkpoint_.eon_sprite_control)
        throw std::runtime_error("Deuteros Eon sprite control changed outside the owned path");

    // Private storage within the Eon capability header. The ROM helper writes
    // the two position/control words to list + 8 + 8*number + {2,6}.
    // No copper execution, chip memory or DMA is represented here.
    const auto list = checkpoint_.library_token + 0x40U;
    const auto slots = checkpoint_.library_token + 0xa0U;
    const auto loc = [](std::uint32_t address) {
        return NativeRuntimeLocation{NativeRuntimeAddressSpace::linear, std::nullopt, address};
    };
    NativeRuntimeEffectBatch batch{"deuteros-eon-sprite-list-"
        + std::to_string(checkpoint_.generation) + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, loc(address), width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(checkpoint_.library_token + 0x26, MemoryTransferElementWidth::longword, list);
    add(checkpoint_.library_token + 0xd0, MemoryTransferElementWidth::longword, slots);
    for (unsigned i = 0; i < 8; ++i)
        add(slots + i * 4U, MemoryTransferElementWidth::longword, checkpoint_.eon_sprite_slots[i]);
    add(0x12e12 + 0x1a, MemoryTransferElementWidth::word, 200);
    // Outside the viewport, ROM $fcebfa replaces the two words with the
    // address of the end marker at list+$58. The virtual marker is private.
    const auto list_words = outside ? ((list + 0x58U) & 0xffffU) : encoded & 0xffffU;
    const auto list_position = outside ? ((list + 0x58U) >> 16U) : encoded >> 16U;
    add(list + 10U, MemoryTransferElementWidth::word, list_position);
    add(list + 14U, MemoryTransferElementWidth::word, list_words);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    checkpoint_.eon_sprite_list_updated = true;
    checkpoint_.eon_sprite_list_address = list;
    checkpoint_.title_sprite_stop_before = 0xfceede;
    return true;
}

bool DeuterosAmigaGraphicsEonCompatibilityService::reenter_title_move_sprite(
    const std::uint32_t viewport, const std::uint32_t descriptor,
    const std::uint16_t x, const std::uint16_t y,
    const std::uint32_t library_base, NativeRuntimeMemory& memory) {
    if (!checkpoint_.title_sprite_move_prefix_applied || viewport != 0x12e12
        || descriptor != checkpoint_.title_sprite_descriptor
        || library_base != checkpoint_.library_token
        || checkpoint_.eon_sprite_slots[0] != descriptor) return false;
    const auto bytes = memory.read_linear_range(descriptor, 12);
    if (!bytes || (*bytes)[0] != 0 || (*bytes)[1] != 1
        || (*bytes)[2] != 0xff || (*bytes)[3] != 0xe6
        || (*bytes)[10] != 0 || (*bytes)[11] != 0) return false;
    const auto applied = memory.apply({"deuteros-eon-title-move-sprite-reentry-"
        + std::to_string(checkpoint_.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, descriptor + 6},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, x},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, descriptor + 8},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, y},
    }});
    if (!applied.accepted) return false;
    checkpoint_.title_sprite_x = x;
    checkpoint_.title_sprite_y = y;
    checkpoint_.eon_sprite_control_written = false;
    checkpoint_.eon_sprite_control = 0;
    checkpoint_.eon_sprite_list_updated = false;
    checkpoint_.title_sprite_stop_before = 0xfcee02;
    return true;
}

bool DeuterosAmigaGraphicsEonCompatibilityService::reenter_title_change_sprite(
    const std::uint32_t descriptor, const std::uint32_t image,
    const std::uint32_t library_base, NativeRuntimeMemory& memory) {
    if (!checkpoint_.title_sprite_allocated || !checkpoint_.title_sprite_image_bound
        || !checkpoint_.title_sprite_move_prefix_applied
        || descriptor != checkpoint_.title_sprite_descriptor
        || image != checkpoint_.title_sprite_image_address
        || library_base != checkpoint_.library_token
        || checkpoint_.eon_sprite_slots[0] != descriptor) return false;
    const auto bytes = memory.read_linear_range(descriptor, 12);
    const auto expected_old_image = checkpoint_.eon_title_sprite_hidden ? 0x2001eU : 0x1ffe6U;
    if (!bytes || ((std::uint32_t{(*bytes)[0]} << 24U) | (std::uint32_t{(*bytes)[1]} << 16U)
            | (std::uint32_t{(*bytes)[2]} << 8U) | (*bytes)[3]) != expected_old_image
        || (*bytes)[10] != 0 || (*bytes)[11] != 0) return false;
    const auto image_rows = memory.read_linear_range(image + 4, 60);
    if (!image_rows || to_hex(sha256(*image_rows)) !=
            "736df0d747af5874535b674b8dfec6749b6a91ed8881d926aa69a321714a14e6")
        return false;
    const auto original_image = memory.read_linear_range(image, 64);
    const auto rows = original_image ? decode_deuteros_amiga_sprite_rows(*original_image)
                                     : std::nullopt;
    if (!rows) return false;
    const auto applied = memory.apply({"deuteros-eon-title-change-sprite-reentry-"
        + std::to_string(checkpoint_.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, descriptor},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, image},
    }});
    if (!applied.accepted) return false;
    checkpoint_.eon_title_sprite_hidden = false;
    checkpoint_.modern_title_sprite_rows = *rows;
    return true;
}

bool DeuterosAmigaGraphicsEonCompatibilityService::hide_title_sprite_eon(
    const std::uint32_t descriptor, const std::uint32_t image,
    const std::uint32_t library_base, NativeRuntimeMemory& memory) {
    if (!checkpoint_.title_sprite_allocated || !checkpoint_.title_sprite_image_bound
        || !checkpoint_.title_sprite_move_prefix_applied || descriptor != 0x1ffda
        || descriptor != checkpoint_.title_sprite_descriptor || image != 0x2001e
        || library_base != checkpoint_.library_token || checkpoint_.eon_sprite_slots[0] != descriptor)
        return false;
    const auto bytes = memory.read_linear_range(descriptor, 12);
    const auto empty = memory.read_linear_range(image, 16);
    if (!bytes || !empty || to_hex(sha256(*empty)) !=
            "374708fff7719dd5979ec875d56cd2286f6d3cf7ec317a3b25632aab28ec37bb"
        || (*bytes)[0] != 0 || (*bytes)[1] != 1
        || (*bytes)[2] != (checkpoint_.eon_title_sprite_hidden ? 0 : 0xff)
        || (*bytes)[3] != (checkpoint_.eon_title_sprite_hidden ? 0x1e : 0xe6)
        || (*bytes)[10] != 0 || (*bytes)[11] != 0) return false;
    const auto applied = memory.apply({"deuteros-eon-title-hide-sprite-"
        + std::to_string(checkpoint_.generation) + "-" + std::to_string(memory.revision()), true, {{
        1, {NativeRuntimeAddressSpace::linear, std::nullopt, descriptor},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, image}}});
    if (!applied.accepted) return false;
    checkpoint_.eon_title_sprite_hidden = true;
    checkpoint_.modern_title_sprite_rows.fill(0);
    return true;
}

} // namespace eon

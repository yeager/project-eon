#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>

namespace eon {
namespace {

constexpr std::uint32_t amiga_address_limit = 0x01000000U;
constexpr std::uint32_t allocation_size = 0x8000U;
constexpr std::uint32_t library_header_size = 0x100U;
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

    const auto allocation = reserve_range(memory.checkpoint());
    checkpoint_.generation = generation;
    checkpoint_.allocation_base = allocation;
    checkpoint_.library_token = allocation;
    checkpoint_.display_base = allocation + library_header_size;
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

    // The range is Eon-managed storage, not original RAM or a copied media
    // image. Zero-initializing the full reservation makes overlap and later
    // allocation checks explicit in NativeRuntimeMemory.
    for (std::uint32_t offset = 0; offset < allocation_size; ++offset) {
        add(allocation + offset, MemoryTransferElementWidth::byte, 0);
    }

    // Eon's OpenLibrary result is a capability token. The title's local
    // instructions then store it, copy the Eon display base and exact original
    // palette words, derive the end pointer, and perform their verified clear.
    add(setup.nonzero_result_destination_address,
        MemoryTransferElementWidth::longword, checkpoint_.library_token);
    add(0x1ed70, MemoryTransferElementWidth::word, incremented_counter);
    add(setup.external_display_base_source_address,
        MemoryTransferElementWidth::longword, checkpoint_.display_base);
    for (const auto address : setup.external_display_base_destinations) {
        add(address, MemoryTransferElementWidth::longword, checkpoint_.display_base);
    }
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

} // namespace eon

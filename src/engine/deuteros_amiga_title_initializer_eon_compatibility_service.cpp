#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace eon {
namespace {

[[nodiscard]] std::uint16_t read_be16(const std::span<const std::uint8_t> bytes,
    const std::size_t offset) {
    if (offset > bytes.size() || 2U > bytes.size() - offset)
        throw std::runtime_error("Deuteros initializer word is outside the verified title image");
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(bytes[offset]) << 8U)
        | bytes[offset + 1U]);
}

} // namespace

DeuterosAmigaTitleInitializerEonCompatibilityService::
DeuterosAmigaTitleInitializerEonCompatibilityService(
    const std::uint64_t generation,
    const DeuterosAmigaTitlePostAdjustedCallerIndirectPlan& caller,
    const std::span<const std::uint8_t> original_stage_bytes,
    const NativeRuntimeMemory& memory) {
    constexpr std::uint32_t stage_base = 0x13000;
    constexpr std::uint32_t initializer_address = 0x20cfe;
    constexpr std::size_t initializer_size = 104;
    constexpr std::uint32_t local_entry = 0x20e18;
    constexpr std::size_t local_prefix_size = 0x52;
    constexpr std::uint32_t table_word_address = 0x19646;
    constexpr std::string_view expected_caller_prefix_hash =
        "58b17754e42e00bee2c320083fbe09c0fe79b0bda626b71f98fc043598033752";

    if (generation == 0 || caller.entry_address != 0x40536
        || caller.pointer_literal != initializer_address
        || caller.call_address != 0x4053c || caller.call_target != initializer_address
        || caller.return_address != 0x4053e
        || caller.prefix_sha256 != expected_caller_prefix_hash
        || original_stage_bytes.size() != 0x6ca00
        || to_hex(sha256(original_stage_bytes)) != title_stage_sha256) {
        throw std::runtime_error("Deuteros Eon initializer does not match the owned call and title image");
    }

    const auto initializer_offset = static_cast<std::size_t>(initializer_address - stage_base);
    const auto local_offset = static_cast<std::size_t>(local_entry - stage_base);
    const auto table_offset = static_cast<std::size_t>(table_word_address - stage_base);
    if (initializer_offset > original_stage_bytes.size()
        || initializer_size > original_stage_bytes.size() - initializer_offset
        || local_offset > original_stage_bytes.size()
        || local_prefix_size > original_stage_bytes.size() - local_offset
        || table_offset > original_stage_bytes.size()
        || 2U > original_stage_bytes.size() - table_offset) {
        throw std::runtime_error("Deuteros Eon initializer spans exceed the owned title image");
    }
    const auto initializer = original_stage_bytes.subspan(initializer_offset, initializer_size);
    const auto local_prefix = original_stage_bytes.subspan(local_offset, local_prefix_size);
    if (to_hex(sha256(initializer)) != initializer_prefix_sha256
        || to_hex(sha256(local_prefix)) != local_prefix_sha256) {
        throw std::runtime_error("Deuteros Eon initializer source bytes changed");
    }

    // The verified entry executes MOVEQ #0,D0; BSR.W $20e18. This is the
    // only register input to the local prefix and is sourced from guest code.
    if (initializer[0] != 0x70 || initializer[1] != 0x00
        || initializer[2] != 0x61 || initializer[3] != 0x00
        || initializer[4] != 0x01 || initializer[5] != 0x16) {
        throw std::runtime_error("Deuteros initializer no longer enters $20e18 with D0=0");
    }

    const auto current_initializer = memory.read_linear_range(initializer_address, initializer_size);
    const auto current_local = memory.read_linear_range(local_entry, local_prefix_size);
    const auto current_table_word = memory.read_linear_range(table_word_address, 2);
    if (!current_initializer
        || *current_initializer != std::vector<std::uint8_t>(initializer.begin(), initializer.end())
        || !current_local
        || *current_local != std::vector<std::uint8_t>(local_prefix.begin(), local_prefix.end())
        || !current_table_word
        || *current_table_word != std::vector<std::uint8_t>(
            original_stage_bytes.begin() + static_cast<std::ptrdiff_t>(table_offset),
            original_stage_bytes.begin() + static_cast<std::ptrdiff_t>(table_offset + 2U))) {
        throw std::runtime_error("Deuteros Eon initializer code or lookup word is not owned in runtime memory");
    }

    const auto table_word = read_be16(original_stage_bytes, table_offset);
    checkpoint_.generation = generation;
    checkpoint_.write_values = {{0, 0x13050, 0x13008, 0x13024, table_word, 0x1303a}};
    checkpoint_.initializer_prefix_sha256 = std::string(initializer_prefix_sha256);
    checkpoint_.local_prefix_sha256 = std::string(local_prefix_sha256);
    effects_ = {"deuteros-amiga-title-initializer-eon-"
            + std::to_string(generation), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13006},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13052},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x13050},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1301a},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x13008},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13036},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x13024},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13126},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, table_word},
        {6, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1304c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1303a},
    }};
}

} // namespace eon

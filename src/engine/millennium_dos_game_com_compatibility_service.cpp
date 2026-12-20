#include "engine/millennium_dos_game_com_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <stdexcept>

namespace eon {

MillenniumDosGameComCompatibilityService::MillenniumDosGameComCompatibilityService(
    const std::span<const std::uint8_t> game_executable,
    const std::span<const std::uint8_t> exact_launcher_bytes,
    const MillenniumDosParagraphAllocation process_allocation,
    const MillenniumDosParagraphAllocation environment_allocation,
    const std::uint8_t eon_command_tail_mode_byte) {
    constexpr std::string_view launcher_sha256 =
        "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e";
    constexpr std::size_t launcher_tail_offset = 0x588;
    constexpr std::size_t launcher_tail_size = 9;
    constexpr std::string_view launcher_tail_sha256 =
        "44d18dc82c27d2a18c578373495f49db01c77323ece50a71314ee0c400d21e0f";
    const auto process_end = static_cast<std::uint32_t>(process_allocation.segment)
        + process_allocation.paragraph_count;
    const auto environment_end = static_cast<std::uint32_t>(environment_allocation.segment)
        + environment_allocation.paragraph_count;
    if (game_executable.size() != game_size
        || to_hex(sha256(game_executable)) != game_sha256
        || exact_launcher_bytes.size() != 1'445
        || to_hex(sha256(exact_launcher_bytes)) != launcher_sha256
        || launcher_tail_offset > exact_launcher_bytes.size()
        || launcher_tail_size > exact_launcher_bytes.size() - launcher_tail_offset
        || to_hex(sha256(exact_launcher_bytes.subspan(launcher_tail_offset, launcher_tail_size)))
            != launcher_tail_sha256
        || eon_command_tail_mode_byte < 1 || eon_command_tail_mode_byte > 4
        || process_allocation.generation == 0
        || process_allocation.generation != environment_allocation.generation
        || process_allocation.allocation_id == 0 || environment_allocation.allocation_id == 0
        || process_allocation.provenance
            != MillenniumDosParagraphProvenance::native_compatibility_arena
        || environment_allocation.provenance
            != MillenniumDosParagraphProvenance::native_compatibility_arena
        || process_allocation.paragraph_count != process_paragraphs()
        || environment_allocation.paragraph_count != environment_paragraphs()
        || process_allocation.segment == 0 || environment_allocation.segment == 0
        || process_end > 0x10000U || environment_end > 0x10000U
        || environment_allocation.segment < process_end
        || game_executable.size() > 0x10000U - 0x0100U) {
        throw std::runtime_error("Unsupported Eon-owned 2200AD.EXE COM process contract");
    }

    checkpoint_.generation = process_allocation.generation;
    checkpoint_.process_allocation = process_allocation;
    checkpoint_.environment_allocation = environment_allocation;
    checkpoint_.admitted_image_byte_count = game_executable.size();
    checkpoint_.image_sha256 = std::string(game_sha256);
    checkpoint_.command_tail_source_sha256 = std::string(launcher_sha256);
    checkpoint_.command_tail_mode_byte = eon_command_tail_mode_byte;
    std::copy_n(exact_launcher_bytes.begin() + launcher_tail_offset, launcher_tail_size,
        checkpoint_.psp_command_tail_prefix.begin());
    checkpoint_.psp_command_tail_prefix[2] = static_cast<std::uint8_t>(
        static_cast<std::uint8_t>('0') + eon_command_tail_mode_byte);
    checkpoint_.cs = process_allocation.segment;
    checkpoint_.ds = process_allocation.segment;
    checkpoint_.es = process_allocation.segment;
    checkpoint_.dx = process_allocation.segment;
    checkpoint_.ss = process_allocation.segment;
    checkpoint_.exact_leaf_admitted = true;
    checkpoint_.minimal_psp_initialized = true;
    checkpoint_.empty_environment_initialized = true;
    checkpoint_.initial_com_return_word_initialized = true;
    checkpoint_.dos2_com_entry_register_contract_applied = true;
    checkpoint_.exact_launcher_tail_prefix_admitted = true;
    checkpoint_.eon_command_tail_mode_policy_applied = true;

    // The caller revokes the old allocation before publishing these bytes.
    // Allocation alone supplies no values for unused PSP, heap or stack bytes.
    effects_.reserve(game_executable.size() + 38U);
    const auto put = [&](const std::uint16_t offset, const std::uint8_t value) {
        effects_.push_back({process_allocation.segment, offset, value});
    };
    put(0, 0xcd);
    put(1, 0x20);
    put(2, static_cast<std::uint8_t>(process_end));
    put(3, static_cast<std::uint8_t>(process_end >> 8U));
    // MS-DOS 2 SETMEM clamps the paragraph difference to MAXDIF before
    // shifting it into the CALL-5 offset. The segment makes the far address
    // wrap to interrupt vector 30h at physical $c0 on an 8086.
    // The reserved byte at +4 is inherited as zero from Eon's virtual parent.
    const auto difference = std::min<std::uint32_t>(process_allocation.paragraph_count, 0x0fffU);
    const auto call_offset = static_cast<std::uint16_t>(difference << 4U);
    const auto call_segment = static_cast<std::uint16_t>(0x000cU - difference);
    put(4, 0);
    put(5, 0x9a);
    put(6, static_cast<std::uint8_t>(call_offset));
    put(7, static_cast<std::uint8_t>(call_offset >> 8U));
    put(8, static_cast<std::uint8_t>(call_segment));
    put(9, static_cast<std::uint8_t>(call_segment >> 8U));
    put(0x2c, static_cast<std::uint8_t>(environment_allocation.segment));
    put(0x2d, static_cast<std::uint8_t>(environment_allocation.segment >> 8U));
    for (std::size_t index = 0; index < checkpoint_.psp_command_tail_prefix.size(); ++index)
        put(static_cast<std::uint16_t>(0x80U + index), checkpoint_.psp_command_tail_prefix[index]);
    for (std::size_t index = 0; index < game_executable.size(); ++index)
        put(static_cast<std::uint16_t>(0x0100U + index), game_executable[index]);
    put(0xfffe, 0);
    put(0xffff, 0);
    effects_.push_back({environment_allocation.segment, 0, 0});
    effects_.push_back({environment_allocation.segment, 1, 0});
}

} // namespace eon

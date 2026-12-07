#pragma once

#include "engine/millennium_dos_title_child_compatibility_service.hpp"
#include "engine/millennium_dos_title_library_read_eon_compatibility.hpp"
#include "engine/millennium_dos_virtual_vga_eon_palette_block.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

enum class MillenniumDosTitleDosVectorZeroEonProvenance : std::uint8_t {
    eon_hash_bound_local_prefix,
};

struct MillenniumDosTitleDosVectorZeroEonRegisterEffect {
    std::uint16_t instruction_address = 0;
    std::string register_name;
    std::uint16_t value = 0;
};

struct MillenniumDosTitleDosVectorZeroEonBoundary {
    std::uint16_t instruction_address = 0x10f4;
    std::uint16_t return_address = 0x10f6;
    std::uint8_t interrupt_number = 0x21;
    std::uint8_t ah = 0x35;
    std::uint8_t al = 0x00;
    std::uint16_t ax = 0x3500;
    std::uint16_t ds = 0;
    std::uint16_t es = 0;
    std::uint16_t helper_return_address = 0x1ab3;
};

struct MillenniumDosTitleDosVectorZeroEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosTitleDosVectorZeroEonProvenance provenance =
        MillenniumDosTitleDosVectorZeroEonProvenance::eon_hash_bound_local_prefix;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    std::uint8_t selected_mode = 1;
    std::uint16_t title_segment = 0;
    std::vector<MillenniumDosTitleDosVectorZeroEonRegisterEffect> local_register_effects;
    std::optional<MillenniumDosTitleDosVectorZeroEonBoundary> next_boundary;
    bool exact_title_leaf_admitted = false;
    bool caller_return_hash_admitted = false;
    bool setup_entry_hash_admitted = false;
    bool get_vector_helper_hash_admitted = false;
    bool ds_es_restored_from_cs = false;
    bool direction_flag_cleared = false;
    bool dos_vector_result_supplied = false;
    bool vector_table_mutated = false;
    bool original_dos_observed = false;
    bool observer_api_advanced = false;
};

struct MillenniumDosTitleDosVectorZeroEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosTitleDosVectorZeroEonCheckpoint checkpoint;
};

// Continues only the exact local caller/helper prefix and stops before DOS
// INT 21h/AH=35, AL=0. It neither reads nor seeds the vector table.
class MillenniumDosTitleDosVectorZeroEonCompatibilityService final {
public:
    [[nodiscard]] MillenniumDosTitleDosVectorZeroEonResult execute(
        std::span<const std::uint8_t> exact_title_bytes,
        const MillenniumDosTitleComCompatibilityCheckpoint& process,
        const MillenniumDosTitleLibraryReadEonCheckpoint& library_read,
        const std::optional<MillenniumDosVirtualVgaEonPaletteBlockCheckpoint>&
            palette_block = std::nullopt) const;
};

} // namespace eon

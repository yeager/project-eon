#pragma once

#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosVideoFunctionFourEonMemoryEffect {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
};

struct MillenniumDosVideoFunctionFourEonInt10Boundary {
    std::uint16_t instruction_address = 0;
    std::uint8_t interrupt_number = 0x10;
    std::uint8_t ah = 0x10;
    std::uint8_t al = 0x10;
    std::uint16_t bx = 0;
    std::uint16_t cx = 0;
    std::uint16_t ds = 0;
    std::uint16_t es = 0;
    std::uint16_t si = 0;
    std::optional<std::uint8_t> dh;
};

struct MillenniumDosVideoFunctionFourEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosVideoDriverEonProvenance provenance =
        MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    std::uint16_t driver_segment = 0;
    std::uint16_t title_segment = 0;
    std::uint16_t interrupt_address = 0x0127;
    std::uint16_t request_ax = 0x0004;
    std::uint16_t request_bx = 0x1ac5;
    std::uint16_t wrapper_return_address = 0x1ad1;
    std::uint16_t function_address = 0;
    std::uint8_t input_record_byte = 0;
    std::uint16_t state_address = 0;
    std::uint8_t state_before = 0;
    std::uint8_t state_after = 0;
    std::uint16_t driver_return_ax = 0;
    std::vector<MillenniumDosVideoFunctionFourEonMemoryEffect> memory_effects;
    std::optional<MillenniumDosVideoFunctionFourEonInt10Boundary> first_int10;
    bool exact_title_hash_admitted = false;
    bool exact_driver_hash_admitted = false;
    bool selected_caller_admitted = false;
    bool driver_bytes_match_loaded_state = false;
    bool original_bios_observed = false;
    bool observer_api_advanced = false;
};

struct MillenniumDosVideoFunctionFourEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosVideoFunctionFourEonCheckpoint checkpoint;
};

// Continues only the exact Eon-prepared TITLES.EXE AX=$0004 request after the
// selected AX=$0000 caller. It applies the admitted driver swap and the
// hash-bound caller prefix, then stops at that route's first unimplemented
// INT 10h. It is not an original DOS/BIOS observation.
class MillenniumDosVideoFunctionFourEonCompatibilityService final {
public:
    [[nodiscard]] MillenniumDosVideoFunctionFourEonResult execute(
        std::span<const std::uint8_t> exact_driver_bytes,
        std::span<const std::uint8_t> exact_title_bytes,
        const MillenniumDosVideoDriverEonCheckpoint& driver,
        const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero,
        const MillenniumDosVirtualVgaEonCheckpoint& virtual_vga,
        std::uint16_t title_segment,
        std::uint8_t loaded_record_byte,
        std::uint8_t loaded_driver_state_byte) const;
};

} // namespace eon

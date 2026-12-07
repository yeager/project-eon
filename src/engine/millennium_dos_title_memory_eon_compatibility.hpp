#pragma once

#include "engine/millennium_dos_compatibility_runner.hpp"
#include "engine/millennium_dos_title_child_compatibility_service.hpp"
#include "engine/millennium_dos_virtual_vga_eon_palette.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

enum class MillenniumDosTitleMemoryEonProvenance : std::uint8_t {
    eon_compatibility_paragraph_arena,
};

enum class MillenniumDosTitleMemoryEonStop : std::uint8_t {
    next_file_open_request,
    first_buffer_allocation_failure,
    second_buffer_allocation_failure,
};

struct MillenniumDosTitleMemoryEonCall {
    std::uint16_t instruction_address = 0;
    std::uint16_t return_address = 0;
    std::uint8_t interrupt_number = 0x21;
    std::uint8_t ah = 0;
    std::uint8_t al = 0;
    std::uint16_t bx = 0;
    std::uint16_t es = 0;
    std::uint16_t result_ax = 0;
    std::uint16_t result_bx = 0;
    std::uint16_t result_flags = 0x0202;
    bool carry = false;
    bool result_eon_compatibility = true;
    bool caller_ignores_carry = false;
};

struct MillenniumDosTitleMemoryEonWrite {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
};

struct MillenniumDosTitleMemoryEonOpenBoundary {
    std::uint16_t instruction_address = 0x1af9;
    std::uint16_t return_address = 0x1afb;
    std::uint8_t interrupt_number = 0x21;
    std::uint16_t ax = 0x3d00;
    std::uint16_t bx = 0x0fa1;
    std::uint16_t ds = 0;
    std::uint16_t dx = 0x0e4e;
    std::uint16_t filename_length = 10;
    std::string filename_sha256;
};

struct MillenniumDosTitleMemoryEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    MillenniumDosTitleMemoryEonProvenance provenance =
        MillenniumDosTitleMemoryEonProvenance::eon_compatibility_paragraph_arena;
    std::uint16_t title_segment = 0;
    std::uint16_t process_paragraphs = 0;
    std::array<MillenniumDosTitleMemoryEonCall, 5> calls{};
    std::size_t completed_call_count = 0;
    std::vector<MillenniumDosTitleMemoryEonWrite> memory_writes;
    std::optional<MillenniumDosTitleMemoryEonOpenBoundary> next_open_boundary;
    std::optional<MillenniumDosTitleMemoryEonStop> stop;
    std::uint16_t failure_address = 0;
    std::uint16_t oversized_allocation_maximum = 0;
    std::optional<std::uint16_t> first_buffer_segment;
    std::optional<std::uint16_t> second_buffer_segment;
    std::uint64_t runner_last_sequence = 0;
    MillenniumDosParagraphArenaCheckpoint title_arena_after;
    bool resize_matched_eon_process_block = false;
    bool oversized_allocation_failed_in_eon_arena = false;
    bool invalid_free_failure_ignored = false;
    bool original_dos_observed = false;
    bool observer_api_advanced = false;
};

struct MillenniumDosTitleMemoryEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosTitleMemoryEonCheckpoint checkpoint;
};

// Models only the exact hash-bound title memory service chain against Eon's
// existing paragraph arena. DOS result codes are Eon compatibility outcomes,
// never observations of an original DOS allocator.
class MillenniumDosTitleMemoryEonCompatibilityService final {
public:
    [[nodiscard]] MillenniumDosTitleMemoryEonResult execute(
        std::span<const std::uint8_t> exact_title_bytes,
        const MillenniumDosVirtualVgaEonPaletteCheckpoint& palette,
        const MillenniumDosTitleComCompatibilityCheckpoint& process,
        MillenniumDosCompatibilityRunner& runner) const;
};

} // namespace eon

#pragma once

#include "engine/millennium_dos_compatibility_runner.hpp"
#include "engine/millennium_dos_title_child_compatibility_service.hpp"
#include "engine/millennium_dos_title_memory_eon_compatibility.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

enum class MillenniumDosTitleFileEonProvenance : std::uint8_t {
    eon_verified_read_only_title_library,
};

enum class MillenniumDosTitleFileEonStop : std::uint8_t {
    next_library_read_request,
    sized_library_allocation_failure,
};

enum class MillenniumDosTitleFileEonWriteWidth : std::uint8_t {
    byte,
    word,
};

struct MillenniumDosTitleFileEonCall {
    std::uint16_t instruction_address = 0;
    std::uint16_t return_address = 0;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t cx = 0;
    std::uint16_t dx = 0;
    std::uint16_t ds = 0;
    std::uint16_t es = 0;
    std::uint16_t result_ax = 0;
    std::uint16_t result_bx = 0;
    std::uint16_t result_cx = 0;
    std::uint16_t result_dx = 0;
    std::uint16_t result_flags = 0x0202;
    bool carry = false;
    bool caller_ignores_carry = false;
};

struct MillenniumDosTitleFileEonWrite {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
    MillenniumDosTitleFileEonWriteWidth width = MillenniumDosTitleFileEonWriteWidth::word;
};

struct MillenniumDosTitleFileEonReadBoundary {
    std::uint16_t instruction_address = 0x057c;
    std::uint16_t return_address = 0x057e;
    std::uint16_t ax = 0x3f00;
    std::uint16_t bx = 0;
    std::uint16_t cx = 0x8000;
    std::uint16_t ds = 0;
    std::uint16_t dx = 0;
    std::uint16_t requested_library_offset = 0;
    std::uint32_t verified_source_size = 0;
    std::string source_sha256;
};

struct MillenniumDosTitleFileEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosTitleFileEonProvenance provenance =
        MillenniumDosTitleFileEonProvenance::eon_verified_read_only_title_library;
    MillenniumDosTitleFileEonStop stop =
        MillenniumDosTitleFileEonStop::next_library_read_request;
    std::uint16_t title_segment = 0;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    std::uint8_t selected_mode = 1;
    std::uint16_t input_buffer_segment = 0;
    std::uint16_t input_buffer_paragraphs = 0;
    std::uint16_t title_library_segment = 0;
    std::uint16_t title_library_paragraphs = 0;
    std::uint16_t first_open_eon_handle = 0;
    std::uint16_t loader_open_eon_handle = 0;
    std::uint32_t verified_library_size = 0;
    std::uint16_t rounded_library_size = 0;
    std::uint16_t requested_library_paragraphs = 0;
    std::array<MillenniumDosTitleFileEonCall, 8> calls{};
    std::size_t completed_call_count = 0;
    std::vector<MillenniumDosTitleFileEonWrite> memory_writes;
    std::optional<MillenniumDosTitleFileEonReadBoundary> next_read_boundary;
    std::uint16_t failure_address = 0;
    std::uint64_t runner_last_sequence = 0;
    MillenniumDosParagraphArenaCheckpoint title_arena_after;
    bool exact_title_hash_admitted = false;
    bool exact_title_library_hash_admitted = false;
    bool exact_caller_hashes_admitted = false;
    bool exact_title_library_name_admitted = false;
    bool input_buffer_owned = false;
    bool eon_handles_only = true;
    bool title_library_read_only = true;
    bool original_dos_observed = false;
    bool observer_api_advanced = false;
};

struct MillenniumDosTitleFileEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosTitleFileEonCheckpoint checkpoint;
};

// Models Eon's read-only access to the verified English TITLE.LIB leaf. It
// never performs a host file operation or supplies a DOS/BIOS observation.
class MillenniumDosTitleFileEonCompatibilityService final {
public:
    [[nodiscard]] MillenniumDosTitleFileEonResult execute(
        std::span<const std::uint8_t> exact_title_bytes,
        std::span<const std::uint8_t> exact_title_library_bytes,
        const MillenniumDosTitleMemoryEonCheckpoint& memory_chain,
        const MillenniumDosTitleComCompatibilityCheckpoint& process,
        MillenniumDosCompatibilityRunner& runner) const;
};

} // namespace eon

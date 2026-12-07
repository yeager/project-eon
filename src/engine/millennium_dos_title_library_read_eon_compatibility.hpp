#pragma once

#include "engine/millennium_dos_title_file_eon_compatibility.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

enum class MillenniumDosTitleLibraryReadEonProvenance : std::uint8_t {
    eon_fixed_read_only_leaf_stream,
};

enum class MillenniumDosTitleLibraryReadEonStop : std::uint8_t {
    next_palette_bios_request,
    next_opaque_setup_call,
};

struct MillenniumDosTitleLibraryReadEonBoundary {
    std::uint16_t instruction_address = 0;
    std::uint16_t return_address = 0;
    std::uint8_t interrupt_number = 0;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0;
    std::uint16_t cx = 0;
    std::uint16_t dx = 0;
    std::uint16_t ds = 0;
    std::uint16_t es = 0;
    std::uint16_t call_target = 0;
};

struct MillenniumDosTitleLibraryReadEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosTitleLibraryReadEonProvenance provenance =
        MillenniumDosTitleLibraryReadEonProvenance::eon_fixed_read_only_leaf_stream;
    MillenniumDosTitleLibraryReadEonStop stop =
        MillenniumDosTitleLibraryReadEonStop::next_palette_bios_request;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    std::uint8_t selected_mode = 1;
    std::uint16_t title_segment = 0;
    std::uint16_t title_library_segment = 0;
    std::uint16_t title_library_paragraphs = 0;
    std::uint16_t eon_handle = 0;
    std::array<MillenniumDosTitleFileEonCall, 10> calls{};
    std::size_t completed_call_count = 0;
    std::uint32_t source_bytes_returned = 0;
    std::uint32_t eof_zero_return_count = 0;
    std::vector<MillenniumDosTitleFileEonWrite> memory_writes;
    std::optional<MillenniumDosTitleLibraryReadEonBoundary> next_boundary;
    std::uint64_t runner_last_sequence = 0;
    MillenniumDosParagraphArenaCheckpoint title_arena_after;
    std::string source_sha256;
    std::string source_prefix_sha256;
    bool exact_title_loader_hash_admitted = false;
    bool exact_title_palette_path_hash_admitted = false;
    bool exact_title_library_hash_admitted = false;
    bool all_read_destinations_bounded = false;
    bool fixed_nine_read_calls_executed = false;
    bool close_return_eon_owned = false;
    bool original_dos_observed = false;
    bool original_bios_observed = false;
    bool observer_api_advanced = false;
};

struct MillenniumDosTitleLibraryReadEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosTitleLibraryReadEonCheckpoint checkpoint;
};

// Replays only the hash-bound fixed read loop against the immutable verified
// English leaf and Eon's paragraph arena; all service returns are Eon-owned.
class MillenniumDosTitleLibraryReadEonCompatibilityService final {
public:
    [[nodiscard]] MillenniumDosTitleLibraryReadEonResult execute(
        std::span<const std::uint8_t> exact_title_bytes,
        std::span<const std::uint8_t> exact_title_library_bytes,
        const MillenniumDosTitleFileEonCheckpoint& file_chain,
        MillenniumDosCompatibilityRunner& runner) const;
};

} // namespace eon

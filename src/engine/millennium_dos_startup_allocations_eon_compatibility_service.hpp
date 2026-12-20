#pragma once

#include "data/millennium_dos_game_flow.hpp"
#include "engine/millennium_dos_startup_static_data_eon_compatibility_service.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosStartupAllocationsEonCall {
    std::uint16_t instruction_address = 0;
    std::uint16_t request_ax = 0;
    std::uint16_t request_bx = 0;
    std::uint16_t request_dx = 0;
    std::uint16_t result_ax = 0;
    bool carry = false;
};

struct MillenniumDosStartupAllocationsEonWordWrite {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
};

struct MillenniumDosStartupAllocationsEonNextOpen {
    std::uint16_t instruction_address = 0x054d;
    std::uint8_t interrupt_number = 0x21;
    std::uint8_t ah = 0x3d;
    std::uint8_t al = 0x02;
    std::uint16_t request_ax = 0x3d02;
    std::uint16_t ds = 0;
    std::uint16_t dx = 0;
    std::string filename;
    bool original_dos_return_observed = false;
    bool file_bytes_read = false;
};

struct MillenniumDosStartupAllocationsEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t process_segment = 0;
    std::uint32_t gx_source_size = 0;
    std::string executable_sha256;
    std::string gx_source_sha256;
    std::string helper_sha256;
    std::string startup_span_sha256;
    MillenniumDosGxOverlayLoadEvidence gx_loader_evidence;
    MillenniumDosStartupZeroPathBoundary zero_path_evidence;
    std::vector<MillenniumDosStartupAllocationsEonCall> calls;
    std::vector<MillenniumDosStartupAllocationsEonWordWrite> memory_writes;
    std::vector<MillenniumDosParagraphAllocation> allocations;
    std::uint16_t gx_rounded_paragraphs = 0;
    std::uint16_t returned_ax = 0;
    std::uint16_t returned_dx = 0;
    std::uint16_t next_call_address = 0x00d2f5;
    std::uint16_t next_call_target = 0x1161;
    std::uint16_t mode_byte_address = 0xda05;
    std::optional<std::uint8_t> mode_byte_value;
    std::uint16_t selected_name_address = 0;
    bool mode_byte_eon_owned = false;
    MillenniumDosStartupAllocationsEonNextOpen next_open;
    MillenniumDosParagraphArenaCheckpoint title_arena_after;
    bool exact_executable_admitted = false;
    bool exact_gx_leaf_admitted = false;
    bool eon_owned_compatibility_semantics = true;
    bool historical_dos_equivalence_claimed = false;
    bool original_dos_observed = false;
    std::uint16_t mode_file_destination_segment = 0;
    std::uint16_t mode_file_eon_handle = 0;
    std::uint32_t mode_file_bytes_read = 0;
    std::string mode_file_sha256;
    std::uint16_t next_local_call_address = 0;
    std::uint16_t next_local_call_target = 0;
    bool mode_file_payload_copied_to_eon_memory = false;
    bool mode_file_eon_handle_open = false;
    bool mode_file_eon_handle_closed = false;
    bool mode_file_eon_close_succeeded = false;
    bool mode_file_int93_vector_installed_by_eon = false;
    bool mode_file_previous_int93_vector_known = false;
    std::uint16_t mode_file_int93_handler_offset = 0;
    std::uint16_t mode_file_int93_handler_segment = 0;
    bool startup_tail_mode_decoded_by_eon = false;
    std::uint8_t startup_tail_psp_byte = 0;
    std::uint8_t startup_tail_decoded_mode = 0;
    std::uint16_t next_eon_continuation_address = 0;
    std::uint16_t next_dos_interrupt_address = 0;
    std::optional<std::uint16_t> next_dos_ax;
    std::uint8_t next_dos_ah = 0;
    bool next_dos_al_known = false;
    std::uint8_t next_dos_interrupt_number = 0;
};

struct MillenniumDosStartupAllocationsEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosStartupAllocationsEonCheckpoint checkpoint;
};

// Replays the source-ordered Eon-owned allocator sequence following the AD4
// buffer setup. It probes the exact GX leaf and records the selector-chosen
// DOS open request. Its separate mode-file step copies only a hash-locked,
// bounded source leaf into that Eon-owned destination buffer.
class MillenniumDosStartupAllocationsEonCompatibilityService {
public:
    [[nodiscard]] MillenniumDosStartupAllocationsEonResult execute(
        std::span<const std::uint8_t> exact_game_bytes,
        std::span<const std::uint8_t> exact_gx_bytes,
        std::optional<std::uint8_t> eon_mode_byte,
        const MillenniumDosStartupStaticDataEonCheckpoint& previous,
        MillenniumDosCompatibilityRunner& runner) const;

    [[nodiscard]] MillenniumDosStartupAllocationsEonResult read_selected_mode_file(
        std::span<const std::uint8_t> exact_game_bytes,
        std::span<const std::uint8_t> exact_mode_file_bytes,
        const MillenniumDosStartupAllocationsEonCheckpoint& previous) const;

    // Closes the Eon-owned read-only file handle using the hash-locked source
    // close path, then stops at the following DOS get-vector request.
    [[nodiscard]] MillenniumDosStartupAllocationsEonResult close_selected_mode_file(
        std::span<const std::uint8_t> exact_game_bytes,
        const MillenniumDosStartupAllocationsEonCheckpoint& previous) const;

    // Applies the source's hash-bound INT 93h SetVect target after the
    // read-only EG6TXT leaf has been loaded. The previous DOS vector remains
    // unknown and is not fabricated.
    [[nodiscard]] MillenniumDosStartupAllocationsEonResult install_mode_file_int93_vector(
        std::span<const std::uint8_t> exact_game_bytes,
        const MillenniumDosStartupAllocationsEonCheckpoint& previous) const;

    // Executes only the source-bound PSP byte decode and CS:$0122 store,
    // stopping before the helper call whose incoming registers are unknown.
    [[nodiscard]] MillenniumDosStartupAllocationsEonResult decode_startup_tail_mode(
        std::span<const std::uint8_t> exact_game_bytes,
        const MillenniumDosStartupAllocationsEonCheckpoint& previous,
        std::uint8_t observed_psp_byte) const;
};

} // namespace eon

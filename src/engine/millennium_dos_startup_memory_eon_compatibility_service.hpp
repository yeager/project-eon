#pragma once

#include "engine/millennium_dos_compatibility_runner.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace eon {

struct MillenniumDosNativeStartupDosMemoryRequest;

struct MillenniumDosStartupMemoryEonCall {
    std::uint16_t instruction_address = 0;
    std::uint8_t ah = 0;
    std::uint16_t bx = 0;
    std::uint16_t es = 0;
    std::uint16_t result_ax = 0;
    std::uint16_t result_bx = 0;
    bool carry = false;
    bool eon_owned = true;
    std::optional<std::uint16_t> request_ax;
};

struct MillenniumDosStartupMemoryEonWordWrite {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
};

struct MillenniumDosStartupMemoryEonOpenRequest {
    std::uint16_t call_address = 0xd22d;
    std::uint16_t interrupt_instruction_address = 0xd1d4;
    std::uint16_t interrupt_return_address = 0xd1d6;
    std::uint8_t interrupt_number = 0x21;
    std::uint8_t ah = 0x3d;
    std::uint8_t al = 0x00;
    std::uint16_t ds = 0;
    std::uint16_t dx = 0x100d;
    std::string filename = "2200AD4.BIN";
    bool original_dos_return_observed = false;
    bool file_bytes_read = false;
};

struct MillenniumDosStartupMemoryEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t process_segment = 0;
    std::string executable_sha256;
    std::string callee_span_sha256;
    std::string helper_span_sha256;
    std::string filename_span_sha256;
    std::vector<MillenniumDosStartupMemoryEonCall> calls;
    std::vector<MillenniumDosStartupMemoryEonWordWrite> memory_writes;
    std::optional<MillenniumDosParagraphAllocation> small_allocation;
    MillenniumDosParagraphArenaCheckpoint title_arena_after;
    std::uint16_t oversized_error_ax = 0;
    std::uint16_t oversized_maximum_paragraphs = 0;
    std::uint16_t invalid_free_error_ax = 0;
    MillenniumDosStartupMemoryEonOpenRequest next_open;
    bool resize_matched_eon_process_block = false;
    bool oversized_allocation_failed_in_eon_arena = false;
    bool invalid_free_failure_ignored = false;
    bool eon_owned_compatibility_semantics = true;
    bool historical_dos_equivalence_claimed = false;
};

struct MillenniumDosStartupMemoryEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosStartupMemoryEonCheckpoint checkpoint;
};

// Models only the exact English game's initial allocator sequence using
// Project Eon's owned paragraph arena, stopping before opening 2200AD4.BIN.
// It neither reads that file nor claims historical DOS allocator behavior.
class MillenniumDosStartupMemoryEonCompatibilityService {
public:
    [[nodiscard]] MillenniumDosStartupMemoryEonResult execute(
        std::span<const std::uint8_t> exact_game_bytes,
        const MillenniumDosNativeStartupDosMemoryRequest& request,
        std::uint16_t process_segment,
        MillenniumDosCompatibilityRunner& runner) const;
};

} // namespace eon

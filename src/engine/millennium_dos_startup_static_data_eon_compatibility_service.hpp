#pragma once

#include "data/millennium_dos_game_flow.hpp"
#include "engine/millennium_dos_compatibility_runner.hpp"
#include "engine/millennium_dos_startup_memory_eon_compatibility_service.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosStartupStaticDataEonCall {
    std::uint16_t instruction_address = 0;
    std::uint16_t request_ax = 0;
    std::uint16_t request_bx = 0;
    std::uint16_t request_cx = 0;
    std::uint16_t request_dx = 0;
    std::uint16_t result_ax = 0;
    std::uint16_t result_bx = 0;
    std::uint16_t result_dx = 0;
    bool carry = false;
    bool eon_owned = true;
};

struct MillenniumDosStartupStaticDataEonWordWrite {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
};

struct MillenniumDosStartupStaticDataEonNextDosRequest {
    std::uint16_t instruction_address = 0xd23e;
    std::uint16_t interrupt_return_address = 0xd240;
    std::uint8_t interrupt_number = 0x21;
    std::uint8_t ah = 0x48;
    std::uint16_t ax = 0;
    std::uint16_t bx = 0x00c0;
    bool original_dos_return_observed = false;
};

struct MillenniumDosStartupStaticDataEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t process_segment = 0;
    std::uint16_t eon_file_handle = 1;
    std::uint32_t source_size = 0;
    std::string executable_sha256;
    std::string source_sha256;
    std::string helper_sha256;
    MillenniumDosStaticDataLoadEvidence source_evidence;
    std::vector<MillenniumDosStartupStaticDataEonCall> calls;
    std::optional<MillenniumDosParagraphAllocation> destination_allocation;
    std::vector<MillenniumDosStartupStaticDataEonWordWrite> memory_writes;
    MillenniumDosStartupStaticDataEonNextDosRequest next_dos_request;
    std::uint16_t rounded_paragraphs = 0;
    std::uint16_t rounded_byte_capacity = 0;
    MillenniumDosParagraphArenaCheckpoint title_arena_after;
    bool exact_executable_admitted = false;
    bool exact_data_leaf_admitted = false;
    bool source_bytes_copied = false;
    bool dos_read_performed = false;
    bool original_dos_observed = false;
    bool historical_dos_equivalence_claimed = false;
};

struct MillenniumDosStartupStaticDataEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosStartupStaticDataEonCheckpoint checkpoint;
};

// Models the exact 2200AD4.BIN size probe and allocates its Eon-owned,
// paragraph-rounded destination. It stops before the next DOS allocation
// request and never copies or reads the source payload into guest memory.
class MillenniumDosStartupStaticDataEonCompatibilityService {
public:
    [[nodiscard]] MillenniumDosStartupStaticDataEonResult execute(
        std::span<const std::uint8_t> exact_game_bytes,
        std::span<const std::uint8_t> exact_static_data_bytes,
        const MillenniumDosStartupMemoryEonCheckpoint& previous,
        MillenniumDosCompatibilityRunner& runner) const;
};

} // namespace eon

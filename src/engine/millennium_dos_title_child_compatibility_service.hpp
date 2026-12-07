#pragma once

#include "engine/millennium_dos_paragraph_arena.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace eon {

struct MillenniumDosTitleChildImageByte {
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
};

struct MillenniumDosTitleChildCompatibilityCheckpoint {
    MillenniumDosParagraphAllocation allocation;
    std::size_t admitted_image_byte_count = 0;
    std::uint16_t image_load_offset = 0x0100;
    std::uint16_t entry_ip = 0x0100;
    std::uint16_t recovered_prefix_destination = 0x1b80;
    bool exact_leaf_admitted = false;
    bool psp_modeled = false;
    bool environment_modeled = false;
    bool parent_exec_return_observed = false;
};

enum class MillenniumDosTitleComCompatibilityProvenance : std::uint8_t {
    eon_owned_com_process_contract,
};

enum class MillenniumDosTitleComCompatibilityState : std::uint8_t {
    loaded_com_entry,
    title_entry_prefix_executed,
};

struct MillenniumDosTitleComCompatibilityMemoryEffect {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
    constexpr bool operator==(const MillenniumDosTitleComCompatibilityMemoryEffect&) const = default;
};

struct MillenniumDosTitleComCompatibilityCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosParagraphAllocation process_allocation;
    MillenniumDosParagraphAllocation environment_allocation;
    MillenniumDosTitleComCompatibilityProvenance provenance =
        MillenniumDosTitleComCompatibilityProvenance::eon_owned_com_process_contract;
    MillenniumDosTitleComCompatibilityState state =
        MillenniumDosTitleComCompatibilityState::loaded_com_entry;
    std::uint16_t cs = 0;
    std::uint16_t ds = 0;
    std::uint16_t es = 0;
    std::uint16_t ss = 0;
    std::uint16_t ip = 0x0100;
    std::uint16_t sp = 0xfffe;
    std::uint16_t psp_offset = 0;
    std::uint16_t psp_size = 0x0100;
    std::uint16_t environment_offset = 0;
    std::uint16_t environment_size = 2;
    bool exact_leaf_admitted = false;
    bool minimal_psp_fields_initialized = false;
    bool empty_environment_initialized = false;
    bool initial_com_return_word_initialized = false;
    bool parent_exec_return_modeled = false;
    bool inherited_dos_state_modeled = false;
    bool historical_dos_equivalence_claimed = false;
    std::uint64_t last_sequence = 0;
};

// A deliberately narrow native replacement for the deterministic part of
// DOS child loading. It admits one exact TITLES.EXE leaf into an isolated
// compatibility-arena segment. It does not create a PSP/environment or claim
// anything about the parent's INT 21h/4b00 return.
class MillenniumDosTitleChildCompatibilityService {
public:
    MillenniumDosTitleChildCompatibilityService(
        std::span<const std::uint8_t> titles_executable,
        MillenniumDosParagraphAllocation allocation);
    [[nodiscard]] const std::vector<MillenniumDosTitleChildImageByte>&
    image_effects() const noexcept { return effects_; }
    [[nodiscard]] MillenniumDosTitleChildCompatibilityCheckpoint checkpoint() const;

    [[nodiscard]] static constexpr std::uint16_t required_paragraphs() {
        return 455; // ceil(($0100 + 7022) / 16)
    }

private:
    MillenniumDosParagraphAllocation allocation_;
    std::vector<MillenniumDosTitleChildImageByte> effects_;
};

// An explicitly Eon-owned COM process contract for the exact TITLES.EXE leaf.
// Its PSP, empty environment, allocation, and initial stack are compatibility
// choices; this type never represents an observed or historical DOS process.
class MillenniumDosTitleComCompatibilityService {
public:
    MillenniumDosTitleComCompatibilityService(
        std::span<const std::uint8_t> titles_executable,
        MillenniumDosParagraphAllocation process_allocation,
        MillenniumDosParagraphAllocation environment_allocation,
        std::uint64_t sequence_after_allocations);

    [[nodiscard]] const std::vector<MillenniumDosTitleComCompatibilityMemoryEffect>&
    load_effects() const noexcept { return load_effects_; }
    [[nodiscard]] const std::vector<MillenniumDosTitleComCompatibilityMemoryEffect>&
    prefix_effects() const noexcept { return prefix_effects_; }
    void execute_exact_entry_prefix(std::uint64_t sequence,
        std::uint16_t prefix_address, std::uint16_t jump_address,
        std::uint16_t jump_destination);
    [[nodiscard]] MillenniumDosTitleComCompatibilityCheckpoint checkpoint() const;

    [[nodiscard]] static constexpr std::uint16_t process_paragraphs() {
        return 0x1000; // Eon contract provides one 64-KiB COM segment.
    }
    [[nodiscard]] static constexpr std::uint16_t environment_paragraphs() {
        return 2;
    }

private:
    MillenniumDosTitleComCompatibilityCheckpoint checkpoint_;
    std::vector<MillenniumDosTitleComCompatibilityMemoryEffect> load_effects_;
    std::vector<MillenniumDosTitleComCompatibilityMemoryEffect> prefix_effects_;
};

} // namespace eon

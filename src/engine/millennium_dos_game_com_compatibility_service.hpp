#pragma once

#include "engine/millennium_dos_paragraph_arena.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace eon {

struct MillenniumDosGameComCompatibilityCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosParagraphAllocation process_allocation;
    MillenniumDosParagraphAllocation environment_allocation;
    std::size_t admitted_image_byte_count = 0;
    std::string image_sha256;
    std::string command_tail_source_sha256;
    std::uint8_t command_tail_mode_byte = 0;
    std::array<std::uint8_t, 9> psp_command_tail_prefix{};
    std::uint16_t cs = 0;
    std::uint16_t ds = 0;
    std::uint16_t es = 0;
    std::uint16_t dx = 0;
    std::uint16_t ss = 0;
    std::uint16_t ip = 0x0100;
    std::uint16_t sp = 0xfffe;
    bool exact_leaf_admitted = false;
    bool minimal_psp_initialized = false;
    bool empty_environment_initialized = false;
    bool initial_com_return_word_initialized = false;
    bool dos2_com_entry_register_contract_applied = false;
    bool exact_launcher_tail_prefix_admitted = false;
    bool eon_command_tail_mode_policy_applied = false;
    bool historical_dos_equivalence_claimed = false;
    std::string_view provenance = "eon-owned-2200ad-com-process-contract";
};

struct MillenniumDosGameComMemoryEffect {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
};

// Eon's bounded child-process contract for the exact English 2200AD.EXE leaf.
// It initializes an isolated COM image, PSP, environment and entry stack. The
// DOS 2.0 EXEC source contract sets DX to the COM load block (the PSP/CS
// segment); recording that register fact does not claim an observed game run
// or historical allocator choices.
class MillenniumDosGameComCompatibilityService {
public:
    static constexpr std::string_view game_sha256 =
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57";
    static constexpr std::size_t game_size = 54'391;

    MillenniumDosGameComCompatibilityService(
        std::span<const std::uint8_t> game_executable,
        std::span<const std::uint8_t> exact_launcher_bytes,
        MillenniumDosParagraphAllocation process_allocation,
        MillenniumDosParagraphAllocation environment_allocation,
        std::uint8_t eon_command_tail_mode_byte);

    [[nodiscard]] const MillenniumDosGameComCompatibilityCheckpoint& checkpoint()
        const noexcept { return checkpoint_; }
    [[nodiscard]] const std::vector<MillenniumDosGameComMemoryEffect>& effects()
        const noexcept { return effects_; }
    [[nodiscard]] static constexpr std::uint16_t process_paragraphs() { return 0x1000; }
    [[nodiscard]] static constexpr std::uint16_t environment_paragraphs() { return 2; }

private:
    MillenniumDosGameComCompatibilityCheckpoint checkpoint_;
    std::vector<MillenniumDosGameComMemoryEffect> effects_;
};

} // namespace eon

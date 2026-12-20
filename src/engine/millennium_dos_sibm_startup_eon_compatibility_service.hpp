#pragma once

#include "data/millennium_dos_game_flow.hpp"
#include "engine/millennium_dos_compatibility_runner.hpp"
#include "engine/millennium_dos_sibm_irq0_model.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosSibmStartupEonMemoryWrite {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
};

struct MillenniumDosSibmFunctionBRequest {
    std::uint16_t instruction_address = 0x0d0bf;
    std::uint16_t wrapper_address = 0x0cfb9;
    std::uint16_t interrupt_instruction_address = 0x0cf98;
    std::uint8_t interrupt_number = 0x95;
    std::uint16_t function_number = 0x000b;
    std::uint16_t filename_address = 0xcfdd;
    std::uint16_t game_segment = 0;
    std::uint16_t entry_index = 1;
    std::string filename = "SFX1.VOC";
    std::array<std::uint16_t, 4> stack_words{};
};

struct MillenniumDosSibmStartupEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t driver_segment = 0;
    std::string game_executable_sha256;
    std::string driver_sha256;
    std::string function_zero_sha256;
    std::string function_c_sha256;
    std::string caller_sha256;
    std::string first_filename_table_sha256;
    std::uint16_t function_zero_return_ax = 0;
    std::uint16_t function_c_return_ax = 0;
    std::uint8_t pc_speaker_port_61_after_reset = 0;
    std::uint16_t eon_prior_int08_offset = 0;
    std::uint16_t eon_prior_int08_segment = 0;
    std::uint16_t installed_int08_offset = 0x034d;
    std::uint16_t installed_int08_segment = 0;
    bool function_zero_first_call = false;
    bool pc_speaker_reset_eon_owned = false;
    bool int08_prior_vector_eon_owned = false;
    bool int08_vector_installed_eon_owned = false;
    std::optional<MillenniumDosSibmIrq0InitialState> owned_irq0_initial_state;
    // Function zero does not program PIT channel 0.
    bool pit_channel0_programmed = false;
    bool original_dos_vector_result_observed = false;
    bool original_dos_allocation_result_observed = false;
    bool original_process_registers_observed = false;
    bool original_dos_equivalence_claimed = false;
    std::vector<MillenniumDosParagraphAllocation> allocations;
    std::vector<MillenniumDosSibmStartupEonMemoryWrite> memory_writes;
    MillenniumDosSibmFunctionBRequest next_function_b_request;
    bool stopped_before_function_b = true;
};

struct MillenniumDosSibmStartupEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosSibmStartupEonCheckpoint checkpoint;
};

// Recompiles the source-bound first SIBM call and the immediately following
// function-C allocation path. All DOS-like results are explicitly Eon-owned;
// the service stops before the first function-B VOC read.
class MillenniumDosSibmStartupEonCompatibilityService final {
public:
    [[nodiscard]] MillenniumDosSibmStartupEonResult execute(
        std::span<const std::uint8_t> exact_game_executable,
        std::span<const std::uint8_t> exact_sibm_driver,
        std::uint64_t generation,
        std::uint16_t game_segment,
        std::uint16_t driver_segment,
        const MillenniumDosStartupInt95RequestProfile& first_request,
        std::uint8_t prior_pc_speaker_port_61,
        std::uint16_t eon_prior_int08_offset,
        std::uint16_t eon_prior_int08_segment,
        MillenniumDosCompatibilityRunner& runner,
        const NativeRuntimeMemory* owned_memory = nullptr) const;
};

} // namespace eon

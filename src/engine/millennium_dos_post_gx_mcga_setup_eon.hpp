#pragma once

#include "engine/millennium_dos_video_function_six_mcga_register_setup_session.hpp"
#include "engine/millennium_dos_video_function_six_mcga_caller_session.hpp"
#include "engine/millennium_dos_video_function_six_mcga_overlay_call_session.hpp"
#include "engine/native_runtime_memory.hpp"
#include "data/millennium_dos_video_driver.hpp"
#include "engine/millennium_dos_post_gx_caller_preparation_eon.hpp"
#include "engine/millennium_dos_paragraph_arena.hpp"

namespace eon {
struct MillenniumDosPostGxSequenceCheckpoint;
struct MillenniumDosPostGxSequenceCheckpoint;

// Resolves only the MCGA register setup against owned descriptor bytes.
// The caller supplies its explicitly allocated Eon scratch stack.
[[nodiscard]] MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome
execute_millennium_dos_post_gx_mcga_setup(std::span<const std::uint8_t> driver,
    MillenniumDosVideoFunctionSixMcgaRegisterSnapshot registers,
    const NativeRuntimeMemory& memory);

[[nodiscard]] MillenniumDosVideoFunctionSixMcgaHelperOutcome
execute_millennium_dos_mcga_function_six_helper(std::span<const std::uint8_t> driver,
    const MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome& setup,
    const NativeRuntimeMemory& memory);

[[nodiscard]] MillenniumDosVideoFunctionSixMcgaCallerOutcome
execute_millennium_dos_mcga_function_six_return(std::span<const std::uint8_t> driver,
    const MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome& setup,
    const MillenniumDosVideoFunctionSixMcgaHelperOutcome& helper,
    const NativeRuntimeMemory& memory, std::uint16_t return_ip, bool direction_flag);

struct MillenniumDosPostGxMcgaPrefix {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, driver_segment = 0;
    std::uint16_t return_ip = 0x5b85;
    MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome setup;
    NativeRuntimeEffectBatch effects;
};

[[nodiscard]] MillenniumDosPostGxMcgaPrefix execute_millennium_dos_post_gx_mcga_sprite_prefix(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxSequenceCheckpoint& caller, std::uint16_t driver_segment,
    const MillenniumDosParagraphAllocation& scratch, const NativeRuntimeMemory& memory);

struct MillenniumDosPostGxMcgaCaller {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, driver_segment = 0;
    MillenniumDosVideoFunctionSixMcgaCallerOutcome outcome;
    std::uint16_t return_ip = 0x5b85;
};

struct MillenniumDosPostGxMcgaCopy {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, driver_segment = 0, return_ip = 0;
    std::uint64_t bytes_written = 0;
    bool overlay = false;
};

// Executes the selected bounded memory operation on a private copy.
[[nodiscard]] MillenniumDosPostGxMcgaCopy execute_millennium_dos_post_gx_mcga_copy(
    std::span<const std::uint8_t> driver, const MillenniumDosPostGxMcgaCaller& caller,
    NativeRuntimeMemory& memory);

[[nodiscard]] MillenniumDosPostGxMcgaCaller execute_millennium_dos_post_gx_mcga_next(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxMcgaPrefix& prefix, const NativeRuntimeMemory& memory);

// Resolve the admitted function-six prefix through POP CX. The scratch
// segment is an Eon allocation used for the bounded interrupt frame.
[[nodiscard]] MillenniumDosPostGxMcgaPrefix execute_millennium_dos_post_gx_mcga_prefix(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxCallerPreparationCheckpoint& caller, std::uint16_t driver_segment,
    const MillenniumDosParagraphAllocation& scratch, const NativeRuntimeMemory& memory);

// Completes local helper and caller stack operations using an isolated shadow
// stack. The return IP must come from the caller's owned frame.
[[nodiscard]] MillenniumDosVideoFunctionSixMcgaCallerOutcome
execute_millennium_dos_post_gx_mcga_caller(std::span<const std::uint8_t> driver,
    const MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome& setup,
    const NativeRuntimeMemory& memory, std::uint16_t return_ip, bool direction_flag);

// Applies the overlay to a private memory copy and publishes only on success.
[[nodiscard]] MillenniumDosVideoFunctionSixMcgaOverlayCallOutcome
execute_millennium_dos_post_gx_mcga_overlay(std::span<const std::uint8_t> driver,
    const MillenniumDosVideoFunctionSixMcgaCallerOutcome& caller,
    NativeRuntimeMemory& memory, std::string batch_id, std::uint16_t owned_return_ip);

} // namespace eon

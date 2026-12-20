#pragma once

#include "engine/millennium_dos_paragraph_arena.hpp"
#include "engine/millennium_dos_post_gx_caller_preparation_eon.hpp"
#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_six_ega_address_call_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_alignment_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_setup_session.hpp"
#include "engine/millennium_dos_ega_unaligned_entry_session.hpp"

namespace eon {

struct MillenniumDosPostGxSequenceCheckpoint;

struct MillenniumDosPostGxEgaBridgeOutcome {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, driver_segment = 0;
    // This allocation is a host policy for bounded scratch frames, not a
    // recovered DOS stack. The original BP remains unknown.
    MillenniumDosParagraphAllocation scratch;
    std::uint16_t scratch_entry_sp = 0, driver_entry_sp = 0;
    MillenniumDosVideoFunctionSixEgaRegisterSelectOutcome register_select;
    MillenniumDosVideoFunctionSixEgaPrepareOutcome prepared;
    MillenniumDosVideoFunctionSixEgaAddressCallOutcome address_call;
    MillenniumDosVideoFunctionSixEgaLookupOutcome lookup;
    MillenniumDosVideoFunctionSixEgaAlignmentOutcome alignment;
    bool eon_owned = true, original_execution_observed = false;
    std::optional<MillenniumDosVideoFunctionSixEgaSetupOutcome> sprite_setup;
    std::uint16_t sprite_height = 0;
    std::optional<MillenniumDosEgaUnalignedEntryOutcome> sprite_unaligned;
};

struct MillenniumDosPostGxEgaBridgeResult {
    std::optional<MillenniumDosPostGxEgaBridgeOutcome> outcome;
    std::string error;
};

// Resolves the owned function-six descriptor through the aligned/unaligned
// boundary. Stack and PUSHF values are Eon scratch policy. No device or
// process memory is modified, and no original interrupt is observed.
class MillenniumDosPostGxEgaBridgeEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxEgaBridgeResult execute_sprite(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver_bytes,
        const MillenniumDosVideoDriverEonCheckpoint& driver,
        const MillenniumDosPostGxSequenceCheckpoint& caller,
        const MillenniumDosParagraphAllocation& scratch, const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxEgaBridgeResult execute(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver_bytes,
        const MillenniumDosVideoDriverEonCheckpoint& driver,
        const MillenniumDosPostGxCallerPreparationCheckpoint& caller,
        const MillenniumDosPostGxRecordRenderCheckpoint& render,
        const MillenniumDosParagraphAllocation& scratch, const NativeRuntimeMemory& memory);
};

} // namespace eon

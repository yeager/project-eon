#pragma once

#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace eon {

struct MillenniumDosGameFunctionFourEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::ega640;
    std::uint16_t game_segment = 0;
    std::uint16_t driver_segment = 0;
    std::uint16_t first_private_return_ax = 0;
    std::uint16_t caller_entry = 0;
    std::uint16_t private_call_address = 0;
    std::uint16_t record_address = 0xd19f;
    std::uint16_t function_address = 0;
    std::uint16_t state_address = 0;
    std::uint8_t record_byte = 0;
    std::uint8_t state_before = 0;
    std::uint8_t state_after = 0;
    std::uint16_t return_ax = 0;
    std::uint16_t next_call_address = 0;
    std::uint16_t next_call_target = 0;
    bool exact_game_hash_admitted = false;
    bool exact_driver_hash_admitted = false;
    bool caller_bytes_admitted = false;
    bool loaded_record_and_state_used = false;
    bool eon_owned_result = true;
    bool original_private_return_observed = false;
};

struct MillenniumDosGameFunctionFourEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosGameFunctionFourEonCheckpoint checkpoint;
};

// Models only the hash-locked game startup call to the admitted video
// driver's function $0004. Input bytes must come from the active native
// process and driver segments; this does not create an observation record.
class MillenniumDosGameFunctionFourEonCompatibilityService final {
public:
    [[nodiscard]] static MillenniumDosGameFunctionFourEonResult execute(
        std::span<const std::uint8_t> exact_game_bytes,
        std::span<const std::uint8_t> exact_driver_bytes,
        const MillenniumDosVideoDriverEonCheckpoint& driver,
        std::uint64_t generation, std::uint16_t game_segment,
        std::uint16_t call_address, std::uint16_t first_private_return_ax,
        std::uint8_t loaded_record_byte, std::uint8_t loaded_driver_state_byte);
};

} // namespace eon

#pragma once

#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"

#include <cstdint>
#include <span>
#include <string>

namespace eon {

struct MillenniumDosVideoFunctionNineteenEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::ega640;
    MillenniumDosVideoDriverEonProvenance driver_provenance =
        MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference;
    std::uint16_t driver_segment = 0;
    std::uint16_t interrupt_address = 0x0127;
    std::uint16_t request_ax = 0x0019;
    std::uint16_t request_record_offset = 0x0fe9;
    std::uint16_t dispatcher_table_entry_address = 0x0052;
    std::uint16_t handler_address = 0x0234;
    std::uint16_t dispatcher_iret_address = 0x0012;
    std::uint16_t title_call_address = 0x1c11;
    std::uint16_t title_resume_address = 0x1c14;
    std::string dispatcher_sha256;
    std::string table_entry_sha256;
    std::string handler_sha256;
    std::string title_caller_sha256;
    bool exact_title_admitted = false;
    bool exact_driver_admitted = false;
    bool handler_is_noop_ret = false;
    bool stack_call_ret_iret_balanced = false;
    bool eon_noop_continuation = false;
    bool original_result_observed = false;
    bool observer_api_advanced = false;
};

struct MillenniumDosVideoFunctionNineteenEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosVideoFunctionNineteenEonCheckpoint checkpoint;
};

// Continues only the exact English EGA640 AX=$0019 handler. The one-byte RET
// has no handler side effects; the common dispatcher returns through IRET.
// This is an Eon-owned native no-op policy, never a captured INT $91 result.
class MillenniumDosVideoFunctionNineteenEonCompatibilityService final {
public:
    [[nodiscard]] MillenniumDosVideoFunctionNineteenEonResult execute(
        std::span<const std::uint8_t> exact_driver_bytes,
        std::span<const std::uint8_t> exact_title_bytes,
        const MillenniumDosVideoDriverEonCheckpoint& driver,
        std::uint64_t expected_generation, std::uint16_t title_segment,
        std::uint16_t interrupt_address, std::uint16_t request_ax,
        std::uint16_t request_record_segment, std::uint16_t request_record_offset,
        std::uint16_t title_call_address) const;
};

} // namespace eon

#pragma once

#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosVideoFunctionSixEgaPlaneWrite {
    std::uint8_t plane = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
};

struct MillenniumDosVideoFunctionSixEgaPlaneCopyOutcome {
    std::uint16_t destination_offset = 0;
    std::uint16_t source_offset = 0;
    std::uint16_t source_plane_stride = 0;
    std::uint16_t width_bytes = 0;
    std::uint16_t height = 0;
    std::uint16_t next_instruction_address = 0x09fd;
    std::vector<MillenniumDosVideoFunctionSixEgaPlaneWrite> writes;
    std::string copied_source_sha256;
};

// Models only the observed English EGA640 aligned full-byte loop. The
// hash-bound native routine runs one BP-row pass for each CH plane mask 1,2,4,8.
class MillenniumDosVideoFunctionSixEgaPlaneCopySession final {
public:
    MillenniumDosVideoFunctionSixEgaPlaneCopySession(
        std::span<const std::uint8_t> driver,
        const NativeRuntimeMemory& source_memory,
        std::uint16_t source_segment, std::uint16_t source_offset,
        std::uint16_t source_plane_stride, std::uint16_t source_width_groups,
        std::uint16_t source_row_advance, std::uint16_t destination_segment,
        std::uint16_t destination_offset, std::uint16_t destination_row_advance,
        std::uint16_t width_bytes, std::uint16_t height,
        std::uint8_t first_mask, std::uint8_t second_mask,
        std::uint8_t graphics_function, std::uint16_t entry_address,
        std::uint8_t plane_control_mask);

    [[nodiscard]] const MillenniumDosVideoFunctionSixEgaPlaneCopyOutcome&
    outcome() const noexcept { return outcome_; }

private:
    MillenniumDosVideoFunctionSixEgaPlaneCopyOutcome outcome_;
};

} // namespace eon

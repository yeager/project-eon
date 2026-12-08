#pragma once

#include "engine/millennium_dos_ega_latch_xchg.hpp"

#include <cstdint>
#include <span>
#include <string>

namespace eon {

struct MillenniumDosEgaUnalignedCopyOutcome {
    std::uint16_t xchg_instruction_address = 0;
    std::uint16_t next_instruction_address = 0;
    std::uint16_t source_segment = 0;
    std::uint16_t source_offset = 0;
    std::uint16_t destination_offset = 0;
    std::uint8_t first_source_byte = 0;
    std::uint8_t second_source_byte = 0;
    std::uint8_t shift_count = 0;
    std::uint8_t cpu_data_written = 0;
    MillenniumDosEgaLatchXchgOutcome xchg;
    bool stopped_at_next_instruction_boundary = false;
};

// Replays one source-byte pair and one XCHG from the exact English EGA640
// $0a5d routine. It deliberately stops after that instruction; it does not
// derive the caller registers, masks, or row loop.
class MillenniumDosEgaUnalignedCopySession final {
public:
    [[nodiscard]] static MillenniumDosEgaUnalignedCopyOutcome execute_first_xchg(
        std::span<const std::uint8_t> exact_ega_driver,
        const MillenniumDosEgaLatchRegisterState& registers,
        NativeRuntimeMemory& memory, std::uint16_t source_segment,
        std::uint16_t source_offset, std::uint16_t destination_offset,
        std::uint8_t shift_count, std::uint16_t xchg_instruction_address,
        std::string effect_id);
};

} // namespace eon

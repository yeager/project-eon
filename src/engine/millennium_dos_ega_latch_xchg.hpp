#pragma once

#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosEgaLatchRegisterState {
    std::array<std::uint8_t, 9> graphics_controller{};
    std::uint16_t graphics_controller_known_mask = 0;
    std::uint8_t sequencer_map_mask = 0;
    bool sequencer_map_mask_known = false;
};

struct MillenniumDosEgaLatchXchgOutcome {
    std::uint16_t instruction_address = 0;
    std::uint16_t destination_offset = 0;
    std::uint8_t cpu_data_before_read = 0;
    std::uint8_t read_data_returned_in_al = 0;
    std::uint8_t bit_mask = 0;
    std::uint8_t sequencer_map_mask = 0;
    std::array<std::uint8_t, 4> latches_before_write{};
    std::array<std::uint8_t, 4> plane_values_after_write{};
    std::uint8_t plane_write_mask = 0;
    bool memory_applied = false;
};

// Models only one hash-bound XCHG AL,[ES:DI] in the admitted EGA640
// unaligned routine. Caller register derivation, port-write chronology, and
// row iteration are intentionally inputs owned by the caller.
class MillenniumDosEgaLatchXchg final {
public:
    [[nodiscard]] static MillenniumDosEgaLatchXchgOutcome execute(
        std::span<const std::uint8_t> exact_ega_driver,
        const MillenniumDosEgaLatchRegisterState& registers,
        std::uint16_t instruction_address, std::uint16_t destination_offset,
        std::uint8_t cpu_data, NativeRuntimeMemory& memory, std::string effect_id);
};

} // namespace eon

#pragma once

#include "engine/millennium_amiga_table_gate_prefix.hpp"
#include "engine/millennium_amiga_table_row_prefix.hpp"
#include "engine/millennium_amiga_table_loop_prefix.hpp"
#include "engine/millennium_amiga_table_finish_prefix.hpp"

namespace eon {

// Source-bound local table initialization. The caller owns the call frame
// and flag; no graphics service or interrupt is implied by these stores.
struct MillenniumAmigaTableInitialization {
    std::array<MillenniumAmigaTableLoopRow, 5> rows{};
    std::uint32_t source_end = 0, return_instruction = 0;
    bool initialized = false, write_flag = false;
};

[[nodiscard]] inline std::optional<MillenniumAmigaTableInitialization>
millennium_amiga_table_initialization(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a3, std::uint8_t flag) {
    const auto gate = millennium_amiga_table_gate_prefix(stage, entry, a3, flag);
    if (!gate) return std::nullopt;
    MillenniumAmigaTableInitialization result;
    if (gate->already_initialized) {
        result.return_instruction = 0x49f50;
        return result;
    }
    const auto first = millennium_amiga_table_row_prefix(stage, gate->next_instruction, a3);
    if (!first) return std::nullopt;
    const auto rest = millennium_amiga_table_loop_prefix(stage, first->next_instruction,
        first->next_source, first->next_destination, 4);
    if (!rest) return std::nullopt;
    const auto finish = millennium_amiga_table_finish_prefix(stage, rest->next_instruction,
        rest->final_source, a3);
    if (!finish) return std::nullopt;
    result.rows[0] = {first->destination, first->next_source, first->half_length, first->quotient};
    for (std::size_t i = 0; i < rest->rows.size(); ++i) result.rows[i+1] = rest->rows[i];
    result.source_end = finish->source;
    result.return_instruction = finish->return_instruction;
    result.initialized = result.write_flag = true;
    return result;
}

} // namespace eon

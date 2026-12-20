#pragma once

#include "engine/deuteros_amiga_research_turn_status_eon.hpp"

namespace eon {

struct DeuterosResearchTeamAllocationEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, turn = 0;
    std::uint32_t team = 0, stop_before_address = 0;
};

// $22e86 reaches $22ec4 when the first training queue expires with
// no Research team. $22d86 reserves the first free bitmap slot in
// most-significant-bit order and clears its eight-byte team record.
// The caller must own the turn and stop at $22ec4; this covers only the
// allocation and its immediate store, leaving the rest of the tick pending.
[[nodiscard]] inline DeuterosResearchTeamAllocationEon
advance_deuteros_research_team_allocation(std::uint64_t generation, std::uint64_t turn,
    std::uint32_t caller_address, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTeamAllocationEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!generation || !turn || caller_address != 0x22ec4
        || !matches(memory, 0x22d86, 0x50, "531dfde360c4cc0e7871f5c8ca2cad2ad9f0e61d15f7d08a3846da8d77436b5c")
        || !matches(memory, 0x22e86, 0x42, "3965bb9a4ab0cc8356cb0ec8633827432888b0adef3c5782c9558c200366ef9e")
        || !matches(memory, 0x22ec4, 0xc, "4435e7261b103f726c022263e0dca162a2199c7d144a87f69792dfd7233f7fe4")
        || read(memory, 0x19dfc, 2) != 0 || read(memory, 0x19d64, 2) != 1
        || read(memory, 0x2e432, 1) != 3)
        return reject("Deuteros Research team allocation lacks its owned expired training caller");
    const auto trainees = read(memory, 0x19d5a, 2);
    const auto bitmap = memory.read_linear_range(0x137f7, 22);
    if (!trainees || !*trainees || !bitmap)
        return reject("Deuteros Research team allocation lacks its training queue or bitmap");
    std::uint32_t team = 0, byte = 0, mask = 0;
    for (std::uint32_t i = 0; i < bitmap->size() && !team; ++i) {
        for (std::uint32_t bit = 0; bit < 8; ++bit) {
            const auto candidate = 1U + i * 8U + bit;
            const auto flag = 0x80U >> bit;
            if (!((*bitmap)[i] & flag)) { team = candidate; byte = i; mask = flag; break; }
        }
    }
    if (!team || team > 170 || !memory.read_linear_range(0x197c2U + (team - 1U) * 8U, 8))
        return reject("Deuteros Research team allocation has no supported free slot");
    NativeRuntimeEffectBatch batch{"deuteros-research-team-allocation-" + std::to_string(generation)
        + "-" + std::to_string(turn), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x137f7U + byte, MemoryTransferElementWidth::byte, (*bitmap)[byte] | mask);
    for (std::uint32_t i = 0; i < 8; ++i)
        add(0x197c2U + (team - 1U) * 8U + i, MemoryTransferElementWidth::byte, 0);
    add(0x19dfc, MemoryTransferElementWidth::word, team);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject("Deuteros Research team allocation could not be applied");
    result.accepted = true; result.generation = generation; result.turn = turn;
    result.team = team; result.stop_before_address = 0x22eca;
    return result;
}

} // namespace eon

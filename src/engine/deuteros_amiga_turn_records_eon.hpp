#pragma once

#include "engine/deuteros_amiga_turn_fraction_eon.hpp"

namespace eon {

struct DeuterosTurnRecordsEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t records_processed = 0, stop_before_address = 0;
};

// $230f4 processes sixteen records on a fraction carry. $1f42c uses
// the indexed word table and clock value, and advances its stored seed.
[[nodiscard]] inline DeuterosTurnRecordsEon advance_deuteros_turn_records(
    const DeuterosTurnFractionEon& fraction, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosTurnRecordsEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto mask = read(memory, 0x19d6e, 2), factor = read(memory, 0x19d6d, 1);
    const auto ship = read(memory, 0x1965a, 1);
    if (!fraction.accepted || fraction.original_execution_observed || !fraction.generation || !fraction.pulse
        || !fraction.carry_flags || fraction.carry_flags > 3 || fraction.stop_before_address != 0x230f4
        || !mask || !factor || !ship || *ship > 98
        || !matches(memory, 0x230f4, 0xec, "b45375018ead13fec95978845faa92961362af4555594e007743e16fa4e85048")
        || !matches(memory, 0x1f42c, 0x26, "0087503a20d2178e56d9407fe18b999e5cfeb26bab0ab87b48d9ef1a075a5050"))
        return reject("Deuteros turn records lack their owned caller or source");
    auto next = memory;
    unsigned sequence = 0;
    const auto write = [&next, &sequence, &fraction](std::uint32_t at, Width width, std::uint32_t value) {
        return next.apply({"deuteros-turn-record-" + std::to_string(fraction.generation) + "-"
            + std::to_string(fraction.pulse) + "-" + std::to_string(sequence++), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted;
    };
    std::uint32_t destination = 0x19d86;
    if (*ship) {
        const auto address = 0x13810U + (*ship - 1U) * 0xf6U;
        const auto type = read(next, address + 0xee, 1), flags = read(next, address + 0x36, 1);
        if (!type || !flags) return reject("Deuteros turn ship is unowned");
        if (*type == 8 && (*flags & 0x40U)) destination = address + 0x38;
    }
    const auto random = [&]() -> std::optional<std::uint32_t> {
        const auto seed = read(next, 0x1f42a, 2), clock = read(next, 0x20284, 2);
        if (!seed || !clock) return std::nullopt;
        const auto value = read(next, 0x20aa6U + (*seed & 0x3ffeU), 2);
        if (!value) return std::nullopt;
        const auto generated = (*value + *clock) & 0xffffU;
        if (!write(0x1f42a, Width::word, (*seed + generated) & 0xffffU)) return std::nullopt;
        return generated;
    };
    unsigned timer_index = 0;
    for (unsigned i = 0; i < 16; ++i) {
        if (!(*mask & (1U << i))) continue;
        const auto timer_at = 0x19d70U + timer_index++ * 2U;
        const auto timer = read(next, timer_at, 2), parameter = read(next, 0x1c398U + i * 2U, 2);
        if (!timer || !parameter) return reject("Deuteros turn record is unowned");
        if (!(*timer & 0x8000U) && (fraction.carry_flags & 1U)) {
            std::uint32_t value = *timer;
            if (value) --value;
            if (!value) {
                const auto generated = random();
                if (!generated) return reject("Deuteros turn random table is unowned");
                value = ((*generated & 0x7fffU) * (*parameter & 0xffU) | 0x8032U) & 0xffffU;
            }
            if (!write(timer_at, Width::word, value)) return reject("Deuteros turn timer could not be stored");
        }
        if (!(fraction.carry_flags & 2U)) continue;
        const auto current = read(next, timer_at, 2);
        if (!current) return reject("Deuteros turn timer is unowned");
        const auto increment = ((*parameter & 0xff00U) * *factor) >> 8U;
        const auto low = *current & 0x7fffU;
        if (low < increment) {
            const auto generated = random();
            if (!generated || !write(timer_at, Width::word, (*generated & 7U) * (*parameter & 0xffU)))
                return reject("Deuteros turn random timer could not be stored");
            continue;
        }
        const auto target = destination + i * 2U;
        const auto previous = read(next, target, 2);
        if (!previous || !write(timer_at, Width::word, (low - increment) | 0x8000U))
            return reject("Deuteros turn accumulation is unowned");
        const auto total = (*previous + increment) & 0xffffU;
        if (!write(target, Width::word, total >= 50000U ? 50000U : total))
            return reject("Deuteros turn accumulation could not be stored");
    }
    result.generation = fraction.generation; result.pulse = fraction.pulse;
    result.records_processed = 16; result.stop_before_address = 0x231e0; result.accepted = true;
    memory = std::move(next); return result;
}

} // namespace eon

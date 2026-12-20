#pragma once

#include "engine/deuteros_amiga_title_clock_prefix_eon.hpp"

namespace eon {

struct DeuterosAmigaTitleClockStatusEonResult {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    bool paused = false, counter_wrapped = false, period_wrapped = false, subperiod_wrapped = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t counter_before = 0, counter_after = 0, stop_before_address = 0;
    std::uint16_t period_after = 0, subperiod_after = 0;
};

// $203de processes the next bounded clock interval. At $20462 the
// caller may require further services; this adapter stops before them.
[[nodiscard]] inline DeuterosAmigaTitleClockStatusEonResult
advance_deuteros_amiga_title_clock_status(const DeuterosAmigaTitleClockPrefixEonResult& prefix,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTitleClockStatusEonResult result;
    if (!prefix.accepted || !prefix.eon_applied || prefix.original_execution_observed
        || !prefix.generation || !prefix.pulse || prefix.stop_before_address != 0x203de
        || !matches(memory, 0x203de, 0x84, "6fb6b4c0edec1919e24cec83005d43fb3c74968dee7796c3d0b07e5f4b899a3e")
        || !matches(memory, 0x20462, 0x16, "db2bc0807cee40062a2dca6eb243060f26434102458146f83ad42c60cef0ad29")
        || read(memory, 0x13788, 2) != prefix.ticks_after
        || read(memory, 0x1378a, 4) != prefix.date_after
        || read(memory, 0x40410, 4) != prefix.elapsed_after) {
        result.error = "Deuteros clock status lacks its owned prefix or caller"; return result;
    }
    const auto pause = read(memory, 0x20291, 1), counter = read(memory, 0x20278, 4);
    if (!pause || !counter) { result.error = "Deuteros clock status is unowned"; return result; }
    result.generation = prefix.generation; result.pulse = prefix.pulse;
    result.paused = *pause != 0;
    result.counter_before = result.counter_after = *counter;
    result.stop_before_address = 0x20462;
    NativeRuntimeEffectBatch effects{"deuteros-title-clock-status-" + std::to_string(prefix.generation)
        + "-" + std::to_string(prefix.pulse), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    if (!result.paused) {
        result.counter_after = *counter + 4U;
        result.counter_wrapped = result.counter_after < *counter;
        add(0x20278, MemoryTransferElementWidth::longword, result.counter_after);
        if (!result.counter_wrapped) {
            const auto period = read(memory, 0x2027c, 2), limit = read(memory, 0x2027e, 2);
            if (!period || !limit) { result.error = "Deuteros clock period is unowned"; return result; }
            auto next_period = (*period + 4U) & 0xffffU;
            result.period_wrapped = next_period >= *limit;
            if (result.period_wrapped) {
                next_period = (next_period - *limit) & 0xffffU;
                const auto increment = read(memory, 0x20280, 4);
                const auto subperiod = read(memory, 0x202c2, 2);
                const auto aggregate = read(memory, 0x1378e, 4);
                if (!increment || !subperiod || !aggregate || !memory.read_linear_range(0x13792, 25U * 4U)) {
                    result.error = "Deuteros clock rollover state is unowned"; return result;
                }
                add(0x20291, MemoryTransferElementWidth::byte, 1);
                for (std::uint32_t i = 0; i < 25; ++i)
                    add(0x13792U + i * 4U, MemoryTransferElementWidth::longword,
                        *read(memory, 0x13792U + i * 4U, 4) + *increment);
                add(0x1378e, MemoryTransferElementWidth::longword, *aggregate + *increment);
                auto next_subperiod = (*subperiod + *increment) & 0xffffU;
                result.subperiod_wrapped = next_subperiod >= 10000U;
                if (result.subperiod_wrapped) {
                    next_subperiod -= 10000U;
                    add(0x20292, MemoryTransferElementWidth::byte, 1);
                }
                result.subperiod_after = static_cast<std::uint16_t>(next_subperiod);
                add(0x202c2, MemoryTransferElementWidth::word, next_subperiod);
            }
            result.period_after = static_cast<std::uint16_t>(next_period);
            add(0x2027c, MemoryTransferElementWidth::word, next_period);
        }
    }
    if (!effects.effects.empty()) {
        const auto applied = memory.apply(effects);
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    result.accepted = result.eon_applied = true;
    return result;
}

} // namespace eon

#pragma once

#include "engine/runtime_host.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace eon::test {

// Reopening an existing shuttle displays its record. It must not build
// another shuttle or spend another chassis or fuel unit.
struct DeuterosShuttleRepeatState {
    std::array<std::uint8_t,24> record{};
    std::uint8_t chassis=0, drive=0, fuel=0;
};

inline DeuterosShuttleRepeatState deuteros_shuttle_repeat_state(
    const NativeRuntimeMemoryCheckpoint& memory) {
    const auto byte=[&](std::uint32_t address) {
        const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear,std::nullopt,address};
        const auto& cells=memory.initialized_bytes;
        const auto it=std::lower_bound(cells.begin(),cells.end(),location,
            [](const auto& cell,const auto& key) { return cell.location<key; });
        if (it==cells.end() || it->location!=location)
            throw std::runtime_error("Deuteros Shuttle repeat state is unowned");
        return it->value;
    };
    DeuterosShuttleRepeatState out;
    for (unsigned i=0;i<out.record.size();++i) out.record[i]=byte(0x1a376U+i);
    out.chassis=byte(0x19da8); out.drive=byte(0x19da9); out.fuel=byte(0x19db5);
    return out;
}

inline void check_deuteros_shuttle_repeat_state(const DeuterosShuttleRepeatState& before,
    const NativeRuntimeMemoryCheckpoint& memory) {
    const auto after=deuteros_shuttle_repeat_state(memory);
    if (before.record!=after.record || before.chassis!=after.chassis
        || before.drive!=after.drive || before.fuel!=after.fuel)
        throw std::runtime_error("Deuteros reopening Shuttle changed its record or consumed stock");
}

} // namespace eon::test

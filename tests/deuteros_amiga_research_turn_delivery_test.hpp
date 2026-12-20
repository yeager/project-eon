#pragma once

#include "engine/deuteros_amiga_research_turn_delivery_eon.hpp"
#include <cassert>

namespace eon::test {
// Invoke with a genuine loaded title-stage memory image. Only runtime state
// is controlled here; code is never synthesized for the hash checks.
inline void check_deuteros_amiga_research_turn_delivery(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::string id,
                        std::initializer_list<std::pair<std::uint32_t, std::uint32_t>> bytes) {
        NativeRuntimeEffectBatch batch{std::move(id), true, {}};
        for (const auto& [address, value] : bytes)
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
        assert(target.apply(batch).accepted);
    };
    set(memory, "research-delivery-fixture", {{0x20291, 1}, {0x1c397, 0},
        {0x1ffd4, 0}, {0x1ffd5, 1}, {0x20278, 0}, {0x20279, 0},
        {0x2027a, 0}, {0x2027b, 4}, {0x19d5a, 0}, {0x19d5b, 0},
        {0x19d64, 0xff}, {0x19d65, 0xff}, {0x2e432, 0xff}});
    DeuterosAmigaTitleClockStatusEonResult clock;
    clock.accepted = clock.eon_applied = clock.period_wrapped = true;
    clock.generation = 1; clock.pulse = 2; clock.counter_after = 4;
    DeuterosAmigaActionButtonEonCheckpoint button;
    button.eon_applied = true; button.generation = 1; button.host_event_count = 1;
    button.phase = DeuterosAmigaActionButtonPhase::waiting_release;
    button.stop_before_address = 0x23f96;
    auto damaged = memory;
    set(damaged, "research-delivery-damaged", {{0x23f78, *read(damaged, 0x23f78, 1) ^ 1U}});
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_research_turn_delivery(clock, button, damaged).accepted
        && damaged.checksum() == checksum);
    auto expires = memory;
    set(expires, "research-delivery-expiry", {{0x1c397, 1}, {0x3940a, 0}, {0x3940b, 2}});
    const auto expiry = advance_deuteros_amiga_research_turn_delivery(clock, button, expires);
    assert(expiry.accepted && expiry.stop_before_address == 0x36498
        && read(expires, 0x1c397, 1) == 0 && read(expires, 0x3940a, 2) == 1);
    const auto delivered = advance_deuteros_amiga_research_turn_delivery(clock, button, memory);
    assert(delivered.accepted && delivered.stop_before_address == 0x23cda
        && delivered.generation == clock.generation && delivered.pulse == clock.pulse
        && read(memory, 0x19d64, 2) == 0 && read(memory, 0x2e432, 1) == 0
        && read(memory, 0x38cba, 2) == 0);
    clock.period_wrapped = false;
    assert(!advance_deuteros_amiga_research_turn_delivery(clock, button, memory).accepted);
}
} // namespace eon::test

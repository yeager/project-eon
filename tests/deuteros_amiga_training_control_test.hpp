#pragma once

#include "engine/deuteros_amiga_training_control_eon.hpp"

#include <cassert>
#include <tuple>

// Invoke on the live post-Training-completion checkpoint, before a later
// callback replaces $222b2. All bytes come from the admitted title stage.
inline void test_deuteros_amiga_training_control(const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto at = [&memory](std::uint16_t x, std::uint16_t y) {
        return resolve_deuteros_amiga_training_control(memory, x, y);
    };
    for (const auto& [x, y, slot, identity, index, target] :
        std::array<std::tuple<std::uint16_t, std::uint16_t, std::uint16_t,
            std::uint16_t, std::uint16_t, std::uint32_t>, 4>{{
            {266, 120, 0, 43, 23, 0x242fa}, {301, 135, 0, 43, 23, 0x242fa},
            {302, 120, 1, 44, 24, 0x2433e}, {319, 135, 1, 44, 24, 0x2433e}}}) {
        const auto hit = at(x, y);
        assert(hit && hit->slot == slot && hit->identity == identity
            && hit->index == index && hit->target == target);
    }
    assert(!at(265, 120) && !at(266, 119) && !at(266, 136) && !at(320, 120));
    auto corrupt = memory;
    assert(corrupt.apply({"test-deuteros-training-control-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x215b8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0xff}}}).accepted);
    assert(!resolve_deuteros_amiga_training_control(corrupt, 266, 120));
    assert(at(266, 120));
}

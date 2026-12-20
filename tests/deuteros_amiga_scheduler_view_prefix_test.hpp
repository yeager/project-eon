#pragma once

#include "data/amiga_adf.hpp"
#include "engine/deuteros_amiga_scheduler_view_prefix_eon.hpp"

#include <stdexcept>

// The plan and register cells are synthetic. Code bytes come directly from
// the supplied ADF, not from a fixture copy.
inline void test_deuteros_amiga_scheduler_view_prefix(const eon::AmigaAdf& disk) {
    using namespace eon;
    struct Plan {
        std::uint32_t pending_read_instruction = 0x216d0, pending_read_address = 0x21696;
        std::uint32_t next_call_address = 0x216ee, next_return_address = 0x216f2;
        std::uint32_t local_call_target = 0;
        std::int16_t next_vector = -0xde;
    } plan;
    const auto require = [](bool condition) {
        if (!condition) throw std::runtime_error("Deuteros scheduler view prefix fixture failed");
    };
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-deuteros-scheduler-view-code", true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&setup](std::uint32_t address, W width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (const auto& range : {std::pair{0x21380U, 18U}, std::pair{0x21430U, 122U},
                              std::pair{0x216d0U, 46U}}) {
        const auto bytes = disk.bytes(range.first - 0x1a800U, range.second);
        for (std::size_t i = 0; i < bytes.size(); ++i)
            add(range.first + static_cast<std::uint32_t>(i), W::byte, bytes[i]);
    }
    add(0x12fec, W::longword, 0xff0000);
    add(0x21696, W::word, 2);
    require(memory.apply(setup).accepted);
    const auto revision = memory.revision();
    const auto even = validate_deuteros_amiga_scheduler_view_prefix_eon(plan, 1, memory);
    require(even.accepted && even.view == 0x12e00 && even.library == 0xff0000
        && even.call == 0x216ee && even.return_address == 0x216f2
        && even.vector == -0xde && !even.original_execution_observed
        && memory.revision() == revision);
    require(!validate_deuteros_amiga_scheduler_view_prefix_eon(plan, 0, memory).accepted);
    auto detached = plan;
    detached.pending_read_instruction = 0x2143a;
    require(!validate_deuteros_amiga_scheduler_view_prefix_eon(detached, 1, memory).accepted);
    require(memory.apply({"test-deuteros-scheduler-view-odd", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x21696}, W::word,
        NativeRuntimeByteOrder::big_endian, 3}}}).accepted);
    const auto odd = validate_deuteros_amiga_scheduler_view_prefix_eon(plan, 1, memory);
    require(odd.accepted && odd.view == 0x12f00);
    require(memory.apply({"test-deuteros-scheduler-view-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x214a2}, W::byte,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    require(!validate_deuteros_amiga_scheduler_view_prefix_eon(plan, 1, memory).accepted);
}

#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// $302b8 selects the new-shuttle callback. $30002/$30b08 select
// descriptor $40 for a type-zero record; $3fbf8 queues rows 0 and 1.
// The status/display continuation is handled by the shuttle status service.
[[nodiscard]] inline bool advance_deuteros_shuttle_callback_eon(
    NativeRuntimeMemory& memory, std::uint32_t record, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    if (identity.empty() || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18
        || (record - 0x1a376) % 0x18 || read(memory, 0x19d30, 4) != record
        || read(memory, record + 2, 2) != 1 || read(memory, 0x3f752, 1) != 0
        || !read(memory, 0x3f7be, 2)
        || !memory.read_linear_range(0x3f7c2, 28)
        || !memory.read_linear_range(0x222b2, 8)
        || !memory.read_linear_range(0x22d34, 2) || !memory.read_linear_range(0x309bd, 1))
        return false;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x302b8, 0x40, "1a1883330190bb714aeb05c3b9b56099248a464b3d88bb084a90b741ce3e9a21"},
        {0x30002, 0xc, "c1b155309c8ec95142f5302089a353262bdce5aa917944247fb450e274019541"},
        {0x2fff8, 0xa, "b2fa4160c2a4f8e2017f7df069cda6b9fa7be6403eb22e29195501031976a447"},
        {0x30b08, 0x26, "8276a9725bd6922ad3f9dff079b4c1ea5823ad0ade6104ce0ccfc54cb940a9c7"},
        {0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2"},
        {0x3fb7a, 14, "ef3b71d0b75c4e0bc6c22483ad3d494e3c00167f728fcf7fb5e3e69c05c18251"}})
        if (!matches(memory, at, size, hash)) return false;
    const auto flags = read(memory, 0x3f7be, 2);
    const auto row = memory.read_linear_range(0x3fb7a, 14);
    if (!flags || !row) return false;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x222b2, W::longword, 0x21982);
    add(0x222b6, W::longword, 0);
    add(0x22d34, W::word, 7);
    add(0x309bd, W::byte, 0);
    add(0x3f7be, W::word, *flags | 3U);
    for (const auto destination : {0x3f7c2U, 0x3f7d0U})
        for (unsigned i = 0; i < row->size(); ++i) add(destination + i, W::byte, (*row)[i]);
    return memory.apply(batch).accepted;
}

} // namespace eon

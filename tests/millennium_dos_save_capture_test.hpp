#pragma once

#include "engine/millennium_dos_save_session.hpp"
#include "engine/native_runtime_memory.hpp"

#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_capture(std::span<const std::uint8_t> game,
    const MillenniumDosSaveSession& save) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"millennium-save-capture-fixture", true, {}};
    const auto put = [&](unsigned offset, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, length] : {std::pair{0xc875U, 0x10U}, {0xc8f2U, 0x2aU},
            {0xc69fU, 0x0aU}, {0xc6b6U, 0x0dU}, {0xc6ccU, 9U}})
        for (unsigned i = 0; i < length; ++i) put(start + i, game[start + i - 0x100U]);
    for (unsigned row = 0; row < 38; ++row) {
        const auto& entry = save.state_record(row);
        const unsigned at = 0x2aa6U + row * 0x1cU;
        for (const auto& [offset, value] : {std::pair{0U, entry.runtime_offset_0},
                {4U, entry.runtime_offset_4}, {6U, entry.runtime_offset_6}, {8U, entry.runtime_offset_8}}) {
            put(at + offset, static_cast<std::uint8_t>(value));
            put(at + offset + 1U, static_cast<std::uint8_t>(value >> 8U));
        }
    }
    assert(!capture_millennium_dos_state_table(memory, 0x3000, game));
    assert(memory.apply(seed).accepted);
    const auto captured = capture_millennium_dos_state_table(memory, 0x3000, game);
    assert(captured);
    const auto projected = save.project_state_table(*captured);
    assert(std::equal(projected.begin(), projected.end(), save.serialized_bytes().begin()));
    assert(!capture_millennium_dos_state_table(memory, 0x3001, game));
    auto changed = std::vector<std::uint8_t>(game.begin(), game.end());
    changed[0] ^= 1;
    assert(!capture_millennium_dos_state_table(memory, 0x3000, changed));
}
} // namespace eon::test

#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_dos_save_session.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// Model $c8f2..$c91c with DS/ES set by the source to CS. The caller must
// establish DF clear for LODSW. The first 38 pairs come from live scratch;
// the next successful read replaces its first 76 bytes before the final copy.
[[nodiscard]] inline bool restore_millennium_dos_save_loader_c8f2(
    const MillenniumDosSaveSession& save, NativeRuntimeMemory& memory,
    std::uint16_t cs, std::span<const std::uint8_t> game, bool direction_flag_clear) {
    if (!direction_flag_clear || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return false;
    for (const auto& [start, size] : {std::pair{0xc8f2U, 0x2aU}, {0xc6b6U, 0x0dU},
            {0xc6ccU, 9U}, {0xc685U, 0x0cU}}) {
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return false;
    }
    const auto bytes = save.serialized_bytes();
    if (bytes.size() != MillenniumDosSaveLayout::serialized_size) return false;
    std::array<std::uint8_t, 0x98> scratch{};
    for (unsigned i = 0; i < scratch.size(); ++i) {
        const auto value = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc56cU + i));
        if (!value) return false;
        scratch[i] = *value;
    }
    NativeRuntimeEffectBatch effects{"millennium-save-c8f2-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned row = 0; row < 38; ++row) {
        const unsigned at = 0x2aa6U + 0x1cU * row;
        for (unsigned j = 0; j < 4; ++j) {
            const unsigned dest = at + (j < 2 ? j : j + 2U);
            if (!memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(dest))) return false;
            put(dest, scratch[row * 4U + j]);
        }
    }
    for (unsigned i = 0; i < 0x4cU; ++i) put(0xc56cU + i, bytes[0x24f6U + i]);
    for (unsigned row = 0; row < 38; ++row) {
        const unsigned at = 0x2aa6U + 0x1cU * row + 8U;
        for (unsigned j = 0; j < 2; ++j) {
            if (!memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at + j))) return false;
            put(at + j, bytes[0x24f6U + row * 2U + j]);
        }
    }
    return memory.apply(effects).accepted;
}

} // namespace eon

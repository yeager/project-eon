#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_dos_save_session.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// Model the four successful full reads at $c8ce..$c8f2. The last read
// replaces the scratch buffer used by the subsequent $c8f2 table copies.
// This models a local stream positioned at $21c3, without DOS file I/O.
// Require every destination byte to be owned before publishing any write.
[[nodiscard]] inline bool restore_millennium_dos_save_loader_c8ce(
    const MillenniumDosSaveSession& save, NativeRuntimeMemory& memory,
    std::uint16_t cs, std::span<const std::uint8_t> game) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return false;
    for (const auto& [start, size] : {std::pair{0xc8ceU, 0x24U}, {0xc685U, 0x0cU}}) {
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return false;
    }
    const auto bytes = save.serialized_bytes();
    if (bytes.size() != MillenniumDosSaveLayout::serialized_size) return false;
    struct Read { unsigned destination, file_offset, size; };
    constexpr std::array<Read, 4> reads{{
        {0xdb1c, 0x21c3, 0x38}, {0xdb19, 0x21fb, 3},
        {0x97c2, 0x21fe, 0x260}, {0xc56c, 0x245e, 0x98}
    }};
    NativeRuntimeEffectBatch effects{"millennium-save-c8ce-" + std::to_string(memory.revision()), true, {}};
    for (const auto& read : reads) {
        if (read.file_offset + read.size > bytes.size()
            || read.destination + read.size > 0x10000U) return false;
        for (unsigned i = 0; i < read.size; ++i) {
            const auto offset = static_cast<std::uint16_t>(read.destination + i);
            if (!memory.read_dos_owned_byte(cs, offset)) return false;
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                bytes[read.file_offset + i]});
        }
    }
    return memory.apply(effects).accepted;
}

} // namespace eon

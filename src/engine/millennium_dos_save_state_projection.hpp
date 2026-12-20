#pragma once

#include "engine/millennium_dos_save_direct_blocks.hpp"
#include "engine/millennium_dos_save_secondary_table.hpp"
#include "engine/millennium_dos_save_far_block.hpp"
#include "engine/millennium_dos_save_partial_prefix.hpp"

namespace eon {

// A partial state projection. The template supplies all still-opaque bytes.
// The caller must retain the template for any subsequent projection.
[[nodiscard]] inline std::optional<std::vector<std::uint8_t>>
capture_millennium_dos_save_projection(const MillenniumDosSaveSession& save,
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::span<const std::uint8_t> game) {
    const auto primary = capture_millennium_dos_state_table(memory, cs, game);
    const auto secondary = capture_millennium_dos_secondary_save_table(memory, cs, game);
    const auto direct = capture_millennium_dos_save_direct_blocks(memory, cs, game);
    const auto far = capture_millennium_dos_save_far_block(memory, cs, game);
    const auto prefix = capture_millennium_dos_save_partial_prefix(memory, cs, game);
    if (!primary || !secondary || !direct || !far || !prefix) return std::nullopt;
    auto bytes = save.project_state_table(*primary);
    const MillenniumDosSaveSession primary_save(bytes);
    bytes = project_millennium_dos_secondary_save_table(primary_save, *secondary);
    const MillenniumDosSaveSession secondary_save(bytes);
    const auto direct_bytes = project_millennium_dos_save_direct_blocks(secondary_save, *direct);
    if (!direct_bytes) return std::nullopt;
    const MillenniumDosSaveSession direct_save(*direct_bytes);
    const auto far_bytes = project_millennium_dos_save_far_block(direct_save, *far);
    if (!far_bytes) return std::nullopt;
    return project_millennium_dos_save_partial_prefix(MillenniumDosSaveSession(*far_bytes), *prefix);
}

// Restore only the proven fields to already owned memory. No file is written.
// A detached loader or missing destination rejects the entire operation.
[[nodiscard]] inline bool restore_millennium_dos_save_projection(const MillenniumDosSaveSession& save,
    NativeRuntimeMemory& memory, std::uint16_t cs, std::span<const std::uint8_t> game) {
    const auto far = capture_millennium_dos_save_far_block(memory, cs, game);
    if (!far || !capture_millennium_dos_save_projection(save, memory, cs, game)) return false;
    NativeRuntimeEffectBatch effects{"millennium-save-projection-restore-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned offset, MemoryTransferElementWidth width, std::uint16_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, offset}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    for (unsigned i = 0; i < save.layout().state_table.size(); ++i) {
        const auto& row = save.state_record(i);
        const unsigned at = 0x2aa6U + 0x1cU * i;
        put(at, W::word, row.runtime_offset_0); put(at + 4U, W::word, row.runtime_offset_4);
        put(at + 6U, W::word, row.runtime_offset_6); put(at + 8U, W::word, row.runtime_offset_8);
        const unsigned source = 0x212bU + 4U * i, dest = 0x5dd2U + 0x0cU * i;
        const auto bytes = save.serialized_bytes();
        put(dest, W::word, static_cast<std::uint16_t>(bytes[source] | (static_cast<unsigned>(bytes[source + 1U]) << 8U)));
        put(dest + 6U, W::byte, bytes[source + 2U]); put(dest + 8U, W::byte, bytes[source + 3U]);
    }
    for (const auto block : millennium_dos_save_direct_blocks)
        for (unsigned i = 0; i < block.size; ++i)
            put(block.runtime_offset + i, W::byte, save.serialized_bytes()[block.file_offset + i]);
    for (unsigned i = 0; i < 0xa50U; ++i)
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, far->segment, far->offset + i},
            W::byte, NativeRuntimeByteOrder::little_endian, save.serialized_bytes()[0x14cU + i]});
    for (unsigned i = 0; i < 0x117U; ++i)
        if (i != 3) put(0xda02U + i, W::byte, save.serialized_bytes()[2U + i]);
    for (unsigned i = 0; i < 5; ++i) {
        const unsigned at = 0x2099U + 4U * i;
        const auto bytes = save.serialized_bytes();
        put(0x27feU + 6U * i, W::word,
            static_cast<std::uint16_t>(bytes[at] | (static_cast<unsigned>(bytes[at + 1U]) << 8U)));
    }
    return memory.apply(effects).accepted;
}

} // namespace eon

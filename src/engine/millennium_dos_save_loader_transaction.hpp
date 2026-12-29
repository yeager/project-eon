#pragma once

#include "engine/millennium_dos_save_far_block.hpp"
#include "engine/millennium_dos_save_loader_c8ce.hpp"
#include "engine/millennium_dos_save_loader_c8f2.hpp"
#include "engine/millennium_dos_save_loader_post_close.hpp"
#include "engine/millennium_dos_startup_memory_eon_compatibility_service.hpp"
#include <map>
#include <utility>

namespace eon {

struct MillenniumDosSaveLoadInputs {
    std::uint16_t far_segment = 0, far_offset = 0;
    std::optional<std::uint16_t> returned_close_handle;
    bool direction_flag_clear = false;
    const MillenniumDosStartupMemoryEonCheckpoint* startup_allocation = nullptr;
};

// Restore the verified in-memory effects of the successful English load
// path through $c955. The caller establishes the far allocation, DF and
// returned DOS close. No file operation or continuation at $9cdd occurs.
[[nodiscard]] inline bool restore_millennium_dos_save_transaction(
    const MillenniumDosSaveSession& save, NativeRuntimeMemory& memory,
    std::uint16_t cs, std::span<const std::uint8_t> game,
    const MillenniumDosSaveLoadInputs& inputs) {
    if (!cs || !inputs.direction_flag_clear || !inputs.returned_close_handle
        || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return false;
    const auto bytes = save.serialized_bytes();
    if (bytes.size() != MillenniumDosSaveLayout::serialized_size) return false;
    for (const auto& [start, size] : {std::pair{0xc7feU, 0x11eU}, {0xc685U, 0x50U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return false;
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (word(0x2fb0) != MillenniumDosSaveLayout::expected_version
        || word(0x112) != inputs.far_offset || word(0x114) != inputs.far_segment
        || word(0xda00) != inputs.returned_close_handle
        || !millennium_dos_save_far_range_is_separate(cs, inputs.far_segment, inputs.far_offset))
        return false;

    // An allocation can be owned before any byte in it has been initialized.
    // Accept that case only for the exact blocks recorded by Eon's startup arena.
    bool allocated = false;
    if (const auto* checkpoint = inputs.startup_allocation) {
        const auto& arena = checkpoint->title_arena_after;
        const auto has_block = [&](std::uint16_t segment, std::uint16_t paragraphs) {
            return std::any_of(arena.allocations.begin(), arena.allocations.end(), [&](const auto& block) {
                return block.segment == segment && block.paragraph_count == paragraphs
                    && block.generation == checkpoint->generation
                    && block.provenance == MillenniumDosParagraphProvenance::native_compatibility_arena;
            });
        };
        allocated = checkpoint->generation != 0 && arena.generation == checkpoint->generation
            && checkpoint->resize_matched_eon_process_block && checkpoint->process_segment == cs
            && checkpoint->small_allocation && checkpoint->small_allocation->segment == inputs.far_segment
            && checkpoint->small_allocation->paragraph_count == 0x00a6
            && checkpoint->small_allocation->generation == checkpoint->generation
            && checkpoint->small_allocation->provenance == MillenniumDosParagraphProvenance::native_compatibility_arena
            && has_block(cs, 0x1000) && has_block(inputs.far_segment, 0x00a6)
            && static_cast<unsigned>(inputs.far_offset) + 0x0a50U <= 0x0a60U;
        if (!allocated) return false;
    }

    // Collect the final effects of $c814..$c8cc. Several reads reuse the
    // scratch buffer. Its final contents come from the $c8a9 read.
    using Address = std::pair<std::uint16_t, std::uint16_t>;
    std::map<Address, std::uint8_t> writes;
    bool owned = true;
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        const bool reserved = allocated && ((segment == inputs.far_segment
            && at >= inputs.far_offset && at < static_cast<unsigned>(inputs.far_offset) + 0x0a50U)
            || (segment == cs && at >= 0xdb48U && at < 0xdb54U));
        if (at > 0xffffU || (!reserved && !memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at)))) {
            owned = false;
            return;
        }
        writes[{segment, static_cast<std::uint16_t>(at)}] = value;
    };
    const auto copy = [&](std::uint16_t segment, unsigned dest, unsigned source, unsigned size) {
        if (source > bytes.size() || size > bytes.size() - source) {
            owned = false;
            return;
        }
        for (unsigned i = 0; i < size; ++i) put(segment, dest + i, bytes[source + i]);
    };
    // $c826 restores the prior byte at $da05 after the first read.
    for (unsigned i = 0; i < 0x146U; ++i) {
        if (i == 3) {
            if (!memory.read_dos_owned_byte(cs, 0xda05)) owned = false;
        } else put(cs, 0xda02U + i, bytes[2U + i]);
    }
    copy(cs, 0x93bb, 0x148, 4);
    copy(inputs.far_segment, inputs.far_offset, 0x14c, 0xa50);
    copy(cs, 0x12cc, 0x0b9c, 0x14f8);
    copy(cs, 0x2aa2, 0x2094, 3);
    // $c864..$c86a advances DI by two and STOSW advances it by two more.
    for (unsigned i = 0; i < 5; ++i) copy(cs, 0x27feU + 4U * i, 0x2099U + 4U * i, 2);
    unsigned source = 0x20ab;
    for (const auto& [base, count] : {std::pair{0x2aa6U, 38U}, {0x281cU, 7U},
            {0x29f8U, 2U}, {0x28e0U, 10U}, {0x2a30U, 4U}}) {
        for (unsigned i = 0; i < count; ++i, source += 2U)
            copy(cs, base + i * 0x1cU + 6U, source, 2);
    }
    copy(cs, 0xc56c, 0x212b, 0x98);
    // $c8ce reads these bytes from the save. Seed them for its ownership check.
    if (allocated) copy(cs, 0xdb48, 0x21ef, 0x0c);
    for (unsigned i = 0; i < 38; ++i) {
        const unsigned at = 0x5dd2U + 0x0cU * i, src = 0x212bU + 4U * i;
        copy(cs, at, src, 2);
        copy(cs, at + 6U, src + 2U, 1);
        copy(cs, at + 8U, src + 3U, 1);
    }
    if (!owned) return false;
    NativeRuntimeMemory staged = memory;
    NativeRuntimeEffectBatch effects{"millennium-save-load-prefix-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [address, value] : writes)
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, address.first, address.second},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    if (!staged.apply(effects).accepted
        || !restore_millennium_dos_save_loader_c8ce(save, staged, cs, game)
        || !restore_millennium_dos_save_loader_c8f2(save, staged, cs, game, true)
        || !restore_millennium_dos_save_loader_post_close(staged, cs, game, inputs.returned_close_handle))
        return false;
    memory = std::move(staged);
    return true;
}

} // namespace eon

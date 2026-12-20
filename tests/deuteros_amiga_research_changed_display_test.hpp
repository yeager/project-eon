#pragma once

#include "engine/deuteros_amiga_research_changed_display_eon.hpp"

#include <cassert>

namespace eon::test {
// Replay the changed-cache boundary using the live owned title state. The
// receipt is explicitly a test condition; no host input is manufactured.
inline void check_deuteros_amiga_research_changed_display(
    const DeuterosAmigaResearchActionReturnEon& returned, const DeuterosAmigaResearchEntryEon& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemoryCheckpoint& checkpoint) {
    assert(returned.accepted && !returned.cache_updated && returned.stop_before_address == 0x2239e);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"research-changed-display-test-seed", true, {}};
    const auto within = [](std::uint64_t address, std::uint32_t start, std::uint32_t size) {
        return address >= start && address - start < size;
    };
    for (const auto& cell : checkpoint.initialized_bytes) {
        const auto address = cell.location.offset;
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear
            || !(within(address, graphics.display_base, 0x7d00) || within(address, 0x1be86, 0xa)
                || within(address, 0x1c482, 0xd60) || within(address, 0x1d600, 0x200)
                || within(address, 0x1e882, 0x1800) || within(address, 0x2a854, 0x16)
                || within(address, 0x2ba98, 4) || within(address, 0x20af4, 0x2c)
                || within(address, 0x1ffd4, 0x10) || within(address, 0x20ad2, 0x1a)
                || within(address, 0x2022a, 0x24) || within(address, 0x22390, 0x34)
                || within(address, 0x223aa, 0x10) || within(address, 0x222be, 1))) continue;
        seed.effects.push_back({seed.effects.size() + 1U, cell.location,
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, cell.value});
    }
    assert(memory.apply(seed).accepted);
    auto changed = returned;
    changed.cache_updated = true; changed.stop_before_address = 0x20ae2;
    auto stale = changed; ++stale.selection_sequence;
    const auto checksum = memory.checksum();
    auto descriptor_memory = memory;
    DeuterosResearchDescriptorStatusTailEon tail;
    tail.accepted = true;
    tail.generation = changed.generation;
    tail.selection_sequence = changed.selection_sequence;
    tail.comparison.accepted = true;
    tail.comparison.path = DeuterosResearchAfterNonePath::status_marker;
    auto invalid_tail = tail;
    ++invalid_tail.selection_sequence;
    assert(!advance_deuteros_research_descriptor_changed_display(changed, invalid_tail,
        graphics, entry.host_event_count, descriptor_memory).accepted
        && descriptor_memory.checksum() == checksum);
    const auto descriptor_display = advance_deuteros_research_descriptor_changed_display(
        changed, tail, graphics, entry.host_event_count, descriptor_memory);
    assert(descriptor_display.accepted && descriptor_display.input.waiting_for_release);
    assert(!advance_deuteros_amiga_research_changed_display(stale, entry, graphics,
        entry.host_event_count, memory).accepted && memory.checksum() == checksum);
    const auto display = advance_deuteros_amiga_research_changed_display(changed, entry, graphics,
        entry.host_event_count, memory);
    if (!display.accepted) throw std::runtime_error("Deuteros Research changed display replay: " + display.error);
    assert(display.stream.eon_rendered && display.text.eon_rendered && display.label.eon_rendered
        && display.input.accepted && display.input.waiting_for_release
        && display.input.stop_before_address == 0x1f3ea);
}
} // namespace eon::test

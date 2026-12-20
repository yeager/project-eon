#pragma once

#include "engine/deuteros_amiga_research_action_return_eon.hpp"

#include <cassert>

namespace eon::test {
// Call with the genuine suffix receipt and memory immediately after rendering.
inline void check_deuteros_amiga_research_action_return(
    const DeuterosResearchMarkerSuffixTextEon& suffix,
    const DeuterosAmigaResearchEntryEon& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    auto next = memory;
    const auto checksum = next.checksum();
    auto stale = entry;
    ++stale.selection_sequence;
    assert(!advance_deuteros_amiga_research_action_return(suffix, stale, graphics, next).accepted);
    assert(next.checksum() == checksum);

    auto damaged = memory;
    const auto opcode = read(damaged, 0x255ce, 1);
    assert(opcode);
    const auto mutation = damaged.apply({"test-research-return-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x255ce},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *opcode ^ 1U}}});
    assert(mutation.accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_research_action_return(suffix, entry, graphics, damaged).accepted);
    assert(damaged.checksum() == damaged_checksum);

    const auto gate = read(next, 0x222be, 1);
    const auto value = read(next, 0x19d48, 1), detail = read(next, 0x19d1a, 1);
    const auto cached_value = read(next, 0x1be88, 4), cached_detail = read(next, 0x1be8c, 4);
    assert(gate && *gate <= 1 && value && detail && cached_value && cached_detail);
    const auto returned = advance_deuteros_amiga_research_action_return(suffix, entry, graphics, next);
    assert(returned.accepted && returned.generation == entry.generation
        && returned.selection_sequence == entry.selection_sequence
        && returned.host_event_count == entry.host_event_count);
    assert(read(next, 0x1f98c, 1) == 0 && read(next, 0x1be86, 1) == 1
        && read(next, 0x22d34, 2) == 5 && read(next, 0x222b2, 4) == 0x21684);
    if (*gate) {
        assert(returned.stop_before_address == 0x223aa && !returned.cache_updated);
    } else {
        const auto expected_value = 0x80000000U | *value;
        const auto expected_detail = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
        const bool changed = *cached_value != expected_value || *cached_detail != expected_detail;
        assert(returned.value == expected_value && returned.detail == expected_detail
            && returned.cache_updated == changed
            && returned.stop_before_address == (changed ? 0x20ae2U : 0x2239eU));
        assert(read(next, 0x1be88, 4) == expected_value && read(next, 0x1be8c, 4) == expected_detail);
        if (!changed) {
            using Width = MemoryTransferElementWidth;
            const auto set = [](NativeRuntimeMemory& mem, std::uint32_t address, Width width, std::uint32_t value) {
                return mem.apply({"test-research-input-state-" + std::to_string(address) + "-" + std::to_string(value),
                    true, {{1,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                    NativeRuntimeByteOrder::big_endian, value}}}).accepted;
            };
            assert(set(next, 0x1ee16, Width::byte, 0));
            assert(set(next, 0x1ffd8, Width::byte, 1));
            assert(set(next, 0x1ffd4, Width::word, 1));
            const auto held = advance_deuteros_amiga_research_input_wait(returned, std::nullopt,
                returned.host_event_count, next);
            assert(held.accepted && held.waiting_for_release && held.stop_before_address == 0x1f3ea);
            assert(set(next, 0x1ffd4, Width::word, 0));
            assert(!advance_deuteros_amiga_research_input_wait(returned, held, returned.host_event_count, next).accepted);
            const auto released = advance_deuteros_amiga_research_input_wait(returned, held,
                returned.host_event_count + 1U, next);
            assert(released.accepted && !released.waiting_for_release && released.stop_before_address == 0x223f0);
            auto bypass = next;
            assert(set(bypass, 0x1ee16, Width::byte, 1));
            assert(set(bypass, 0x1ffd4, Width::word, 2));
            auto bit_two_memory = bypass;
            const auto alternate = advance_deuteros_amiga_research_input_wait(returned, std::nullopt,
                returned.host_event_count, bypass);
            assert(alternate.accepted && alternate.stop_before_address == 0x223bc);
            assert(set(bit_two_memory, 0x1ffd4, Width::word, 4));
            const auto bit_two = advance_deuteros_amiga_research_input_wait(returned, std::nullopt,
                returned.host_event_count, bit_two_memory);
            assert(bit_two.accepted && bit_two.stop_before_address == 0x223f0);
        }
    }
}
} // namespace eon::test

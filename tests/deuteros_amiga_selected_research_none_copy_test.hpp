#pragma once

#include "engine/deuteros_amiga_selected_research_none_copy_eon.hpp"
#include "engine/deuteros_amiga_selected_research_control_copy_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_zero_control_copy(bool english,
    const NativeRuntimeMemory& source, const NativeRuntimeMemory& destination) {
    auto next = destination;
    const auto checksum = next.checksum();
    assert(!transfer_deuteros_research_zero_control(0, english, source, next) && next.checksum() == checksum);
    auto damaged = source;
    const std::uint32_t target = english ? 0x1ce7fU : 0x1cf52U;
    const std::uint32_t at = english ? target : 0x29540U + target - 0x1c482U;
    const auto first = deuteros_action_button_detail::read(damaged, at, 1);
    assert(first && damaged.apply({"test-research-zero-control-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *first ^ 1U}}}).accepted);
    assert(!transfer_deuteros_research_zero_control(1, english, damaged, next) && next.checksum() == checksum);
    assert(transfer_deuteros_research_zero_control(1, english, source, next));
    assert(next.read_linear_range(target, 3) == source.read_linear_range(at, 3));
    assert(next.read_linear_range(0x1c582, 2) == source.read_linear_range(english ? 0x1c582U : 0x29640U, 2));
    const auto copied_checksum = next.checksum();
    assert(transfer_deuteros_research_zero_control(1, english, source, next) && next.checksum() == copied_checksum);
    assert(transfer_deuteros_research_zero_control(2, english, source, next));
}
// Supply the actual selected German read-buffer image and the resident
// destination before the bounded transfer.
inline void check_deuteros_research_none_german_copy(
    const NativeRuntimeMemory& source, const NativeRuntimeMemory& destination) {
    using namespace deuteros_action_button_detail;
    auto next = destination;
    const auto checksum = next.checksum();
    assert(!transfer_deuteros_research_none_german(0, source, next) && next.checksum() == checksum);
    auto damaged = source;
    const auto byte = read(damaged, 0x29bb1, 1);
    assert(byte && damaged.apply({"test-research-none-source-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x29bb1},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}}).accepted);
    assert(!transfer_deuteros_research_none_german(1, damaged, next) && next.checksum() == checksum);
    const auto source_checksum = source.checksum();
    assert(transfer_deuteros_research_none_german(1, source, next));
    assert(source.checksum() == source_checksum);
    assert(next.read_linear_range(0x1c516, 2) == source.read_linear_range(0x295d4, 2));
    assert(next.read_linear_range(0x1caf3, 6) == source.read_linear_range(0x29bb1, 6));
    assert(transfer_deuteros_research_none_german(2, source, next));
}
} // namespace eon::test

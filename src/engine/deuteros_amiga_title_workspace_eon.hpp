#pragma once

#include "data/sha256.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_post_language_dispatch_eon.hpp"

#include <algorithm>

namespace eon {

struct DeuterosAmigaTitleWorkspaceEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t allocation_address = 0;
    std::uint32_t allocation_bytes = 0x2ec00;
    std::uint32_t reserved_bytes = 0x30200;
    std::uint32_t eon_guard_bytes = 0x1600;
    std::uint32_t requested_flags = 4;
    std::uint32_t stop_before_address = 0x38964;
    bool eon_reserved = false;
    bool original_allocation_observed = false;
    bool availability_query_called = false;
};

struct DeuterosAmigaTitleWorkspaceEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitleWorkspaceEonCheckpoint checkpoint;
};

// Eon's bounded virtual arena owns one workspace and an adjacent guard
// track for the source's larger transfer. AllocMem without MEMF_CLEAR does
// not initialize its bytes. Exhaustion remains an explicit boundary.
[[nodiscard]] inline DeuterosAmigaTitleWorkspaceEonResult
reserve_deuteros_amiga_title_workspace(
    const DeuterosAmigaPostLanguageDispatchEonCheckpoint& dispatch,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaTitleWorkspaceEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto initial = memory.read_linear_range(0x12fdc, 4);
    if (!dispatch.eon_completed || !dispatch.generation || dispatch.generation != graphics.generation
        || dispatch.stop_before_address != 0x404fe || !initial
        || !std::ranges::all_of(*initial, [](std::uint8_t byte) { return byte == 0; })
        || !matches(0x404fe, 6, "c27986ed91064acda5e52a749080636a04a04c8d8d24f498560f0dfac78f2e43")
        || !matches(0x38912, 0x56, "05fd62a35b20ff412eba04fd27a070da1b9552aaed0db6bd038527506e154101"))
        return reject("Deuteros workspace allocation lacks its owned caller or zero cell");

    constexpr std::uint32_t size = 0x30200;
    constexpr std::uint32_t arena_low = 0x800000;
    constexpr std::uint32_t arena_high = 0x1000000;
    constexpr std::uint32_t alignment = 0x1000;
    const auto snapshot = memory.checkpoint();
    const auto occupied = [&](std::uint32_t begin) {
        const auto end = static_cast<std::uint64_t>(begin) + size;
        const auto graphics_end = static_cast<std::uint64_t>(graphics.allocation_base)
            + graphics.allocation_byte_count;
        if (begin < graphics_end && graphics.allocation_base < end) return true;
        const NativeRuntimeLocation first{NativeRuntimeAddressSpace::linear, std::nullopt, begin};
        const auto cell = std::lower_bound(snapshot.initialized_bytes.begin(),
            snapshot.initialized_bytes.end(), first,
            [](const NativeRuntimeMemoryCell& item, const NativeRuntimeLocation& location) {
                return item.location < location;
            });
        return cell != snapshot.initialized_bytes.end()
            && cell->location.address_space == NativeRuntimeAddressSpace::linear
            && !cell->location.segment && cell->location.offset < end;
    };
    std::optional<std::uint32_t> address;
    for (std::uint32_t candidate = (arena_high - size) & ~(alignment - 1U);
         candidate >= arena_low; candidate -= alignment) {
        if (!occupied(candidate)) { address = candidate; break; }
        if (candidate == arena_low) break;
    }
    if (!address) return reject("Deuteros Eon workspace arena is exhausted");
    const auto applied = memory.apply({"deuteros-title-workspace-"
        + std::to_string(dispatch.generation), true, {{
            1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12fdc},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, *address}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = dispatch.generation;
    result.checkpoint.allocation_address = *address;
    result.checkpoint.eon_reserved = true;
    result.accepted = true;
    return result;
}

} // namespace eon

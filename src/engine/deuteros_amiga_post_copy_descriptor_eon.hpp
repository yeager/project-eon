#pragma once

#include "engine/deuteros_amiga_post_descriptor_copy_loop_eon.hpp"

namespace eon {

struct DeuterosAmigaPostCopyDescriptorEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t source = 0, source_cursor = 0, destination = 0, output_bytes = 0;
    std::uint32_t stop_before_address = 0x20c80;
    std::uint16_t saved_word = 0, descriptor = 0, width = 0, height = 0, packet_count = 0;
    bool eon_decoded = false, original_execution_observed = false;
};

struct DeuterosAmigaPostCopyDescriptorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostCopyDescriptorEonCheckpoint checkpoint;
};

// Restore the caller's saved pointer word, select $bd, and decode the
// high-height stream's single extended repeat. The geometry ends one word
// before the declared repeat count.
[[nodiscard]] inline DeuterosAmigaPostCopyDescriptorEonResult
decode_deuteros_amiga_post_copy_descriptor(
    const DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaPostCopyDescriptorEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!previous.eon_completed || !previous.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x20c58 || previous.saved_word != 1
        || previous.helper_calls != 9 || previous.d6_word != 0xffff
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(0x20c58, 0x24, "3cc1f7a6e7b19947966e380eccda748f676cb084160a8d7ac3e0aa32fc233242")
        || read(0x20a10, 1) != std::optional<std::uint32_t>{0}
        || !matches(0x416b4, 14, "08030167a64eba6e911a1461433da5326927850249f8a933eee643c0d14450d9")
        || !matches(0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(0x41c72, 0x1d0, "2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b")
        || read(0x4229e, 4) != std::optional<std::uint32_t>{0x34b2a}
        || read(0x1f168, 4) != std::optional{graphics.display_base}
        || !matches(0x76e24, 8, "7056103f4df9ff8ed478abed0dd9cffff8385cbd18377665e026c532e9d57d43"))
        return reject("Deuteros post-copy descriptor lacks its owned caller, geometry or source");
    const auto header = read(0x76e24, 4);
    const auto packet = read(0x76e28, 4);
    if (header != std::optional<std::uint32_t>{0x000c8010} || !packet
        || ((*packet >> 30U) & 3U) != 2U || ((*packet >> 16U) & 0x3fffU) != 193U
        || (*packet & 0xffffU) != 0)
        return reject("Deuteros post-copy descriptor packet is unsupported");
    const auto groups = (((*header >> 16U) - 1U) >> 2U) + 1U;
    const auto rows = *header & 0xffU;
    if (groups != 3 || rows != 16 || groups * rows * 4U != 192U)
        return reject("Deuteros post-copy descriptor geometry changed");
    const auto destination = graphics.display_base + 0x88U * 0x28U;
    NativeRuntimeEffectBatch effects{"deuteros-post-copy-descriptor-"
        + std::to_string(previous.generation) + deuteros_amiga_execution_suffix(invocation, memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x416b4, MemoryTransferElementWidth::word, 0xbd);
    add(0x410c8, MemoryTransferElementWidth::word, 12);
    add(0x410ca, MemoryTransferElementWidth::word, 0x8010);
    add(0x410cc, MemoryTransferElementWidth::word, groups);
    add(0x410ce, MemoryTransferElementWidth::word, rows);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < rows; ++row)
            for (std::uint32_t column = 0; column < groups * 2U; ++column) {
                const auto address = destination + plane * 0x1f40U + row * 0x28U + column;
                if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                    return reject("Deuteros post-copy descriptor destination is unowned");
                add(address, MemoryTransferElementWidth::byte, 0);
            }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.source = 0x76e24;
    result.checkpoint.source_cursor = 0x76e2a; // A4 still points at the repeated pair.
    result.checkpoint.destination = destination;
    result.checkpoint.output_bytes = 384;
    result.checkpoint.saved_word = previous.saved_word;
    result.checkpoint.descriptor = 0xbd;
    result.checkpoint.width = 12;
    result.checkpoint.height = 0x8010;
    result.checkpoint.packet_count = 1;
    result.checkpoint.eon_decoded = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

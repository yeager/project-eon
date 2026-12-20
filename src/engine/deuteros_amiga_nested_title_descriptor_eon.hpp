#pragma once

#include "engine/deuteros_amiga_nested_palette_eon.hpp"
#include "engine/deuteros_amiga_descriptor_stream_eon.hpp"

namespace eon {

struct DeuterosAmigaNestedTitleDescriptorEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t record = 0x4143e, source = 0, destination = 0, return_address = 0x20d18;
    std::uint16_t command = 0, source_index = 0;
    DeuterosAmigaDescriptorStreamEonCheckpoint stream;
    bool eon_decoded = false, original_execution_observed = false;
};

struct DeuterosAmigaNestedTitleDescriptorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedTitleDescriptorEonCheckpoint checkpoint;
};

// Resolve the actual command after LoadRGB4 and execute the checked high
// descriptor stream. The stream and record are independently hash-bound.
[[nodiscard]] inline DeuterosAmigaNestedTitleDescriptorEonResult
advance_deuteros_amiga_nested_title_descriptor(
    const DeuterosAmigaNestedPaletteEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaNestedTitleDescriptorEonResult result;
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
    if (!previous.eon_load_rgb4 || !previous.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x20d12 || previous.next_d0_word != 0x1e
        || !matches(0x20d0e, 10, "906a8c8d8e49c9b750f0690acb1f8bcce57013bb05c066cb294cbbedb5ec56da")
        || !matches(0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(0x4143e, 14, "2225175428bd3e6cb6305561361f3d43a560d1951d2b5abba1c1c2800bffe579"))
        return reject("Deuteros nested descriptor lacks its owned caller or record");
    const auto command = read(0x20d10, 2);
    const auto index = read(0x4143e, 2);
    if (command != std::optional<std::uint32_t>{0x1e} || !index || (*index & 0x8000U)
        || (*index & 0xffU) != 0x18U || 0x4129aU + *command * 14U != 0x4143eU
        || !matches(0x4200a, 4, "36a68288dabc1e78cfd000054f1e9875113ed395ef726ca902a94781751a47d0"))
        return reject("Deuteros nested descriptor index is unsupported");
    const auto y = read(0x41440, 2), x = read(0x41442, 2);
    const auto target = read(0x41444, 4), planes = read(0x41448, 2), stride = read(0x4144a, 2);
    const auto offset = read(0x4200a, 4), display = read(0x1f168, 4);
    if (!x || !y || !target || *target || !planes || !stride || !offset || !display
        || *display != graphics.display_base || *stride != 0x28 || *planes != 0x1f3e
        || *offset > 0xffffffU - 0x422faU)
        return reject("Deuteros nested descriptor geometry is unsupported");
    const auto source = 0x422faU + *offset;
    const auto origin = static_cast<std::uint64_t>(*x) * *stride + *y * 2U;
    const auto wrap = (static_cast<std::uint64_t>(*planes) + 2U) * 4U;
    if (source != 0x572f0 || origin != 0x286 || wrap != 0x7d00
        || static_cast<std::uint64_t>(*display) + wrap > 0x1000000U)
        return reject("Deuteros nested descriptor source or display is outside the admitted route");
    const DeuterosAmigaDescriptorStreamEonRequest request{previous.generation, source,
        *display + static_cast<std::uint32_t>(origin), *display + static_cast<std::uint32_t>(wrap),
        static_cast<std::uint32_t>(wrap - 2U), *stride};
    auto next = memory;
    const auto decoded = decode_deuteros_amiga_descriptor_stream(request, graphics, next, scope);
    if (!decoded.accepted) { result.error = decoded.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.command = static_cast<std::uint16_t>(*command);
    result.checkpoint.source_index = static_cast<std::uint16_t>(*index & 0xffU);
    result.checkpoint.source = source;
    result.checkpoint.destination = request.destination;
    result.checkpoint.stream = decoded.checkpoint;
    result.checkpoint.eon_decoded = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

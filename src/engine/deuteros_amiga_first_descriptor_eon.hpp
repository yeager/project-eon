#pragma once

#include "engine/deuteros_amiga_post_workspace_eon.hpp"

namespace eon {

struct DeuterosAmigaFirstDescriptorEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t caller = 0x4050e, return_address = 0x40514;
    std::uint32_t source = 0, destination = 0, wrap_address = 0, wrap_subtract = 0;
    std::uint16_t command = 0, source_index = 0, stride = 0;
    std::uint32_t stop_before_address = 0x41c72;
    bool eon_resolved = false, original_execution_observed = false;
};

struct DeuterosAmigaFirstDescriptorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaFirstDescriptorEonCheckpoint checkpoint;
};

// Resolve the first post-workspace descriptor using the live title tables.
// The decoder's first source read remains a separate transition.
[[nodiscard]] inline DeuterosAmigaFirstDescriptorEonResult
resolve_deuteros_amiga_first_descriptor(
    const DeuterosAmigaPostWorkspaceEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    DeuterosAmigaFirstDescriptorEonResult result;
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
        || previous.stop_before_address != 0x4050a
        || !matches(0x4050a, 10, "e8a86c327ff93ced1da3f39b1d55b9c414632895cda733bc2cc3f4345aec4b5e")
        || !matches(0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(0x416d0, 14, "dd1ef0e747524f3b48c3cca3e81f9601b7f19587cfdb841064e4072324e8c3d7")
        || !matches(0x422ae, 4, "08512d1c9cc7d8b5d700c917e2b750cddc6816bd7946ef45cc44c486ec2919ff"))
        return reject("Deuteros first descriptor lacks its owned caller or table");
    const auto command = read(0x4050c, 2);
    if (!command || *command != 0x4d || 0x4129aU + *command * 14U != 0x416d0U)
        return reject("Deuteros first descriptor command is unsupported");
    const auto index = read(0x416d0, 2);
    if (!index || (*index & 0x8000U) || (*index & 0xffU) != 0xc1U
        || 0x41faaU + (*index & 0xffU) * 4U != 0x422aeU)
        return reject("Deuteros first descriptor source index is unsupported");
    const auto offset = read(0x422ae, 4);
    const auto y = read(0x416d2, 2);
    const auto x = read(0x416d4, 2);
    const auto target = read(0x416d6, 4);
    const auto planes = read(0x416da, 2);
    const auto stride = read(0x416dc, 2);
    if (!offset || !x || !y || !target || !planes || !stride
        || *offset > 0xffffffU - 0x422faU || !*planes || !*stride)
        return reject("Deuteros first descriptor fields are outside the owned range");
    const auto base = *target ? target : read(0x1f168, 4);
    const auto source = 0x422faU + *offset;
    const auto destination = base ? static_cast<std::uint64_t>(*base) + *x * *stride + *y * 2U : 0;
    const auto wrap = base ? static_cast<std::uint64_t>(*base) + (*planes + 2U) * 4U : 0;
    const auto subtract = (*planes + 2U) * 4U - 2U;
    if (!base || *target != 0 || *base != graphics.display_base
        || destination > 0xffffffU || wrap > 0xffffffU
        || destination != static_cast<std::uint64_t>(graphics.display_base) + 0x1cc6U
        || wrap != static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U
        || subtract != 0x7cfe || *stride != 0x28
        || !matches(source, 7, "96c277c906c4179741d1de3383fa161bc415b93771dad9b8377f9d9190491ce9"))
        return reject("Deuteros first descriptor source or display is not owned");
    result.checkpoint.generation = previous.generation;
    result.checkpoint.command = static_cast<std::uint16_t>(*command);
    result.checkpoint.source_index = static_cast<std::uint16_t>(*index & 0xffU);
    result.checkpoint.source = source;
    result.checkpoint.destination = static_cast<std::uint32_t>(destination);
    result.checkpoint.wrap_address = static_cast<std::uint32_t>(wrap);
    result.checkpoint.wrap_subtract = subtract;
    result.checkpoint.stride = static_cast<std::uint16_t>(*stride);
    result.checkpoint.eon_resolved = true;
    result.accepted = true;
    return result;
}

} // namespace eon

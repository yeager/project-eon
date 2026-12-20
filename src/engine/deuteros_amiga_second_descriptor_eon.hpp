#pragma once

#include "engine/deuteros_amiga_descriptor_stream_eon.hpp"

namespace eon {

// The first decoder's RTS returns to $40514. The next caller selects the
// adjacent direct descriptor, without entering the $4128e redirect path.
[[nodiscard]] inline DeuterosAmigaFirstDescriptorEonResult
resolve_deuteros_amiga_second_descriptor(
    const DeuterosAmigaDescriptorStreamEonCheckpoint& previous,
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
    if (!previous.eon_decoded || !previous.generation || previous.generation != graphics.generation
        || previous.source_end != 0x78c71 || previous.stop_before_address != 0x41e40
        || !matches(0x40514, 10, "cbf8b7085186c39ae9c90f58bdad2c50a0d86d935d61c04231cab5a22c78a349")
        || !matches(0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(0x416de, 14, "32638511c8219c7a132dcc35a59b40c2a1fa028e48c0d4c6891a383d08e79162")
        || !matches(0x422b2, 4, "acf20393858e975c2b8e9674523830117781a9c0b12ae6b40469418a95be9cf1"))
        return reject("Deuteros second descriptor lacks its owned caller or table");
    const auto command = read(0x40516, 2);
    const auto index = read(0x416de, 2);
    const auto y = read(0x416e0, 2);
    const auto x = read(0x416e2, 2);
    const auto target = read(0x416e4, 4);
    const auto planes = read(0x416e8, 2);
    const auto stride = read(0x416ea, 2);
    const auto offset = read(0x422b2, 4);
    const auto display = read(0x1f168, 4);
    if (!command || *command != 0x4e || 0x4129aU + *command * 14U != 0x416de
        || !index || *index != 0xc2 || 0x41faaU + *index * 4U != 0x422b2
        || !y || *y != 15 || !x || *x != 0 || !target || *target != 0
        || !planes || *planes != 0x1f3e || !stride || *stride != 0x28
        || !offset || *offset != 0x36978 || !display || *display != graphics.display_base
        || static_cast<std::uint64_t>(*display) + 0x7d00U > 0x1000000U)
        return reject("Deuteros second descriptor fields are outside the direct route");
    result.checkpoint.generation = previous.generation;
    result.checkpoint.caller = 0x40518;
    result.checkpoint.return_address = 0x4051e;
    result.checkpoint.command = static_cast<std::uint16_t>(*command);
    result.checkpoint.source_index = static_cast<std::uint16_t>(*index);
    result.checkpoint.source = 0x422faU + *offset;
    result.checkpoint.destination = *display + *x * *stride + *y * 2U;
    result.checkpoint.wrap_address = *display + (*planes + 2U) * 4U;
    result.checkpoint.wrap_subtract = (*planes + 2U) * 4U - 2U;
    result.checkpoint.stride = static_cast<std::uint16_t>(*stride);
    result.checkpoint.eon_resolved = true;
    result.accepted = true;
    return result;
}

} // namespace eon

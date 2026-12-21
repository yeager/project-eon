#pragma once

#include "engine/deuteros_amiga_compressed_title_text_eon.hpp"

namespace eon {

struct DeuterosAmigaPostTitleTextEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t table_address = 0, selected_longword = 0;
    std::uint32_t stop_before_address = 0, call_target = 0;
    std::uint16_t d0_word = 0, d1_word = 0, d5_word = 0, d6_word = 0, d7_word = 0;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaPostTitleTextEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostTitleTextEonCheckpoint checkpoint;
};

// Both returns from $22bca join at the same planar caller. This function
// reads the live operands only after the selected value has been stored.
[[nodiscard]] inline DeuterosAmigaPostTitleTextEonResult
prepare_deuteros_amiga_post_title_loop(std::uint64_t generation, const NativeRuntimeMemory& memory) {
    DeuterosAmigaPostTitleTextEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view expected) {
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
    if (!generation || !matches(0x20ba8, 0x48, "c21dd0c26bc4505173d4fbba2f43b13fa32f0dc6a652c50bfc9f2e415a36e459")
        || !matches(0x20a14, 16, "d461e6eee3a928119d2f0b100477680f6fbf86cea1dd9f7db931e26951bad31d")
        || read(0x13006, 2) != std::optional<std::uint32_t>{0}
        || read(0x1301a, 4) != std::optional<std::uint32_t>{0x13008})
        return reject("Deuteros post-title planar caller or loop code is unowned");
    const auto selected = read(0x13792, 4);
    const auto bits = read(0x13008, 2);
    const auto counter = read(0x202bc, 2);
    const auto first_pair = read(0x20a14, 4);
    if (!selected || !bits || !counter || !first_pair)
        return reject("Deuteros post-title loop operands are unavailable");
    if (read(0x1378e, 4) != selected)
        return reject("Deuteros post-title loop selected value was not copied");
    const auto d7 = static_cast<std::uint16_t>((*bits & 0xff00U) | ((*bits & 0xffU) >> 1U));
    const auto d5 = static_cast<std::uint16_t>((*counter & 0xff00U) | ((*counter - 1U) & 0xffU));
    if (!(*bits & 1U) || !(d5 & 0xffU))
        return reject("Deuteros post-title loop outcome is unsupported");
    auto& checkpoint = result.checkpoint;
    checkpoint.generation = generation;
    checkpoint.table_address = 0x13792;
    checkpoint.selected_longword = *selected;
    checkpoint.stop_before_address = 0x20be4;
    checkpoint.call_target = 0x41a68;
    checkpoint.d0_word = static_cast<std::uint16_t>(*first_pair >> 16U);
    checkpoint.d1_word = static_cast<std::uint16_t>(*first_pair);
    checkpoint.d5_word = d5;
    checkpoint.d6_word = 7;
    checkpoint.d7_word = d7;
    checkpoint.eon_completed = true;
    result.accepted = true;
    return result;
}

// Follow the local post-text selector and the proven zero-byte return from
// $22bca. Stop before the first opaque helper in the bounded $20ba8 loop.
[[nodiscard]] inline DeuterosAmigaPostTitleTextEonResult
advance_deuteros_amiga_post_title_text(
    const DeuterosAmigaCompressedTitleTextEonCheckpoint& previous, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaPostTitleTextEonResult result;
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
    if (!previous.eon_rendered || !previous.generation || previous.stop_before_address != 0x20e80)
        return reject("Deuteros post-title selector lacks its rendered caller");
    if (!matches(0x20e80, 0x1c, "b1414e1c39536f947007fb67341cada29f1fa2a0c1faf998ae2f61592f557cc0"))
        return reject("Deuteros post-title selector caller code is unowned");
    if (!matches(0x22bca, 10, "739769a0e536b753470996a550d647195772a0dd44f3563927c145f3ed1d1a83"))
        return reject("Deuteros post-title selector return code is unowned");
    if (!matches(0x20ba8, 0x48, "c21dd0c26bc4505173d4fbba2f43b13fa32f0dc6a652c50bfc9f2e415a36e459")
        || !matches(0x20a14, 16, "d461e6eee3a928119d2f0b100477680f6fbf86cea1dd9f7db931e26951bad31d"))
        return reject("Deuteros post-title selector loop code is unowned");
    if (read(0x13006, 2) != std::optional<std::uint32_t>{0})
        return reject("Deuteros post-title selector requires zero index at $13006");
    if (read(0x1301a, 4) != std::optional<std::uint32_t>{0x13008})
        return reject("Deuteros post-title selector requires owned pointer at $1301a");
    const auto callback_flag = read(0x137f6, 1);
    if (!callback_flag)
        return reject("Deuteros post-title selector flag at $137f6 is unowned");
    if (*callback_flag != 0)
        return reject("Deuteros post-title selector reached the $22bd8 nonzero numeric path");
    const auto selected = read(0x13792, 4);
    if (!selected)
        return reject("Deuteros post-title selector or loop operands are unowned");
    NativeRuntimeEffectBatch effects{"deuteros-post-title-text-" + std::to_string(previous.generation)
        + deuteros_amiga_execution_suffix(invocation, previous.render_revision),
        true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1378e},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, *selected}}};
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    const auto loop = prepare_deuteros_amiga_post_title_loop(previous.generation, next);
    if (!loop.accepted) return loop;
    result.checkpoint = loop.checkpoint;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

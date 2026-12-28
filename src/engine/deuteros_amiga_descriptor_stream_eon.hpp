#pragma once

#include "engine/deuteros_amiga_first_descriptor_eon.hpp"

#include <algorithm>

namespace eon {

struct DeuterosAmigaDescriptorStreamEonRequest {
    std::uint64_t generation = 0;
    std::uint32_t source = 0, destination = 0, wrap_address = 0, wrap_subtract = 0, stride = 0;
};

struct DeuterosAmigaDescriptorStreamEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t source_end = 0, output_bytes = 0, packet_count = 0;
    std::array<std::uint32_t, 4> packet_families{};
    std::uint32_t stop_before_address = 0x41e40;
    std::string output_sha256;
    bool eon_decoded = false, original_execution_observed = false;
};

struct DeuterosAmigaDescriptorStreamEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaDescriptorStreamEonCheckpoint checkpoint;
};

// Only source extents reached by the checked caller chain are admitted.
// The direct high decoder uses four planes, a row stride and a wrapping
// destination. This bounded subset admits rectangles that fit each plane.
[[nodiscard]] inline DeuterosAmigaDescriptorStreamEonResult
decode_deuteros_amiga_descriptor_stream(
    const DeuterosAmigaDescriptorStreamEonRequest& request,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaDescriptorStreamEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    struct Profile {
        std::uint32_t address, bytes, display_offset;
        std::string_view input_hash, output_hash;
        std::array<std::uint32_t, 4> families;
    };
    static constexpr std::array<Profile, 7> profiles{{
        {0x78aa8, 457, 0x1cc6, "9d94908e3c3025754ef4c789ffee11082b33100f66ee0000fac964a5e4570ea6",
            "500c618cbe15f3b4e15461b77221cde4b924b4184b4ae5a229481286a5901dfe", {65, 64, 1, 0}},
        {0x78c72, 233, 0x1e, "ce49354c992b9bfd0ef442d249f9431e125e9c0fa05b653e2352609bd39897a4",
            "120fdce54035a9966e52a293aa19bb5160cede2dc7665ccf68d879b2ed095c51", {33, 32, 1, 0}},
        {0x572f0, 17301, 0x286, "2f268a19381b35c3f7e9b62659ff9c82a193921c8a74063fff9eff220aefa8a5",
            "894e731f77487071a5b3356be112b827aff3d95c7814ba7568c6e948933bf7d5", {769, 724, 3, 26}},
        {0x6cc24, 318, 0xaba, "8ec96b8cea91b1ce191e01f3c2c627514b92b6b5c8ba7b7d59f5adc53f560d5a",
            "0eaff2fedb5613c3609548d605ed1823aaa4802e6e821fe4d5ba3a522fe3e86c", {20, 20, 1, 0}},
        {0x6cd62, 412, 0xaba, "6e05db96d89e6fc0a64f860ec6326f4dca6ee0398e92f7a0b00bbcdc090d62fd",
            "13371500a33bbd3243e649b110f9e1afe45df625ec1075e917c9a0adff3f7723", {16, 16, 1, 0}},
        {0x6cefe, 140, 0xaba, "202b95898f8115371d68bd04678219b76a2a9001b25f4828108877b8a708906c",
            "2d5e238bdc51b3ce9b5beb03bede358bc0f48348d314918f5f27fe372928a4a1", {4, 2, 3, 0}},
        {0x6cf8a, 218, 0xaba, "11ea906a9f8b39d5f5d7395f86e3852b7f27eb956e137e50f076af2896997e57",
            "b392be844bf9a26d96a814f41d22f8d420ce50ebd598a9b27a440e3662d4112a", {10, 10, 1, 0}},
    }};
    const auto profile = std::ranges::find(profiles, request.source, &Profile::address);
    if (profile == profiles.end() || !request.generation || request.generation != graphics.generation
        || graphics.display_byte_count != 0x7d00 || request.stride != 0x28
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || request.wrap_address != graphics.display_base + 0x7d00U || request.wrap_subtract != 0x7cfe
        || request.destination < graphics.display_base
        || request.destination - graphics.display_base != profile->display_offset)
        return reject("Deuteros descriptor stream is outside the owned display");
    const auto code = memory.read_linear_range(0x41c72, 0x1d0);
    const auto source = memory.read_linear_range(profile->address, profile->bytes);
    if (!code || to_hex(sha256(*code)) !=
            "2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b"
        || !source || to_hex(sha256(*source)) != profile->input_hash)
        return reject("Deuteros descriptor stream or decoder code is not hash-bound");
    const auto width = static_cast<std::uint32_t>((*source)[0] << 8U) | (*source)[1];
    const auto height = static_cast<std::uint32_t>((*source)[2] << 8U) | (*source)[3];
    if (!width || width > 80 || height < 0xc8 || (height & 0xff00U) != 0x8000U
        || !(height & 0xffU) || (height & 0xffU) > 200)
        return reject("Deuteros descriptor geometry requires an unsupported decoder");
    const auto groups = (width - 1U) / 4U + 1U;
    const auto rows = height & 0xffU;
    const auto origin = request.destination - graphics.display_base;
    if (origin % 2U || origin % 0x28U + groups * 2U > 0x28U
        || origin / 0x28U + rows > 200U)
        return reject("Deuteros descriptor rectangle crosses the bounded display");
    const auto output_size = groups * rows * 4U * 2U;
    NativeRuntimeEffectBatch effects{"deuteros-descriptor-stream-"
        + std::to_string(request.generation) + "-" + std::to_string(request.source) + std::string(scope), true, {}};
    effects.effects.reserve(output_size + 4U);
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth size,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, size,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, MemoryTransferElementWidth::word, width);
    add(0x410ca, MemoryTransferElementWidth::word, height);
    add(0x410cc, MemoryTransferElementWidth::word, groups);
    add(0x410ce, MemoryTransferElementWidth::word, rows);
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::size_t cursor = 4;
    std::array<std::uint32_t, 4> families{};
    const auto emit = [&](std::uint8_t first, std::uint8_t second) {
        const auto word = output.size() / 2U;
        const auto plane = static_cast<std::uint32_t>(word / (groups * rows));
        const auto row = static_cast<std::uint32_t>((word / groups) % rows);
        const auto column = static_cast<std::uint32_t>(word % groups);
        const auto address = request.destination + plane * 0x1f40U + row * 0x28U + column * 2U;
        add(address, MemoryTransferElementWidth::byte, first);
        add(address + 1U, MemoryTransferElementWidth::byte, second);
        output.push_back(first);
        output.push_back(second);
    };
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros descriptor packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            for (std::uint32_t i = 0; i < count && output.size() < output_size; ++i) {
                if (cursor + 2U > source->size())
                    return reject("Deuteros descriptor literal is truncated");
                first = (*source)[cursor++];
                second = (*source)[cursor++];
                emit(first, second);
            }
            continue;
        }
        if (family == 1) {
            count = count ? count : 65536U;
            if (cursor >= source->size()) return reject("Deuteros descriptor fill is truncated");
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros descriptor count is truncated");
                count = (count << 8U) | (*source)[cursor++];
                if (!count) count = 65536U;
            } else if (!count) count = 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros descriptor pair is truncated");
            second = (*source)[cursor++];
            first = (*source)[cursor++];
        }
        for (std::uint32_t i = 0; i < count && output.size() < output_size; ++i) emit(first, second);
    }
    if (cursor != source->size() || families != profile->families
        || to_hex(sha256(output)) != profile->output_hash)
        return reject("Deuteros descriptor stream completion does not match its profile");
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = request.generation;
    result.checkpoint.source_end = request.source + static_cast<std::uint32_t>(cursor);
    result.checkpoint.output_bytes = output_size;
    for (const auto count : families) result.checkpoint.packet_count += count;
    result.checkpoint.packet_families = families;
    result.checkpoint.output_sha256 = profile->output_hash;
    result.checkpoint.eon_decoded = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon

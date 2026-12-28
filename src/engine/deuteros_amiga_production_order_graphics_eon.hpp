#pragma once

#include "engine/deuteros_amiga_production_native_hit_eon.hpp"

namespace eon {

// $2277a calls $41962 on each grid motion. Completed projects 3–6
// overlay their descriptors on the common $803c scratch rectangle.
[[nodiscard]] inline bool draw_deuteros_amiga_production_order_grid(
    const DeuterosAmigaProductionNativeHitEon& hit,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!hit.accepted || hit.original_execution_observed || hit.index != 35
        || hit.identity < 0x53 || hit.identity > 0x56
        || hit.generation != graphics.generation || !hit.host_event_count
        || graphics.display_byte_count != 0x7d00 || read(memory, 0x410d8, 4) != graphics.display_base
        || read(memory, 0x420f6, 4) != 0x2ac90
        || !matches(memory, 0x41962, 0x8c, "5e0ff78bd1d05a0e1afc2a845b1a13339848a3e65e1262f7a4dc41ad77784b41")
        || !matches(memory, 0x4190a, 8, "8a851ff82ee7048ad09ec3847f1ddf44944104d2cbd17ef4e3db22c6785a0d45")
        || !matches(memory, 0x415e2, 14, "2c6ddfaa3f74cca3c3fc2b13d81f26b3409c68f0ece53965b9163837922d5756")
        || !matches(memory, 0x415f2, 12, "957f026031f5216b5b71eb43dabe8471e5a043f62357e7ec3c791c735bce10ea")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c32, 0x40, "f76fe78f37f56f027a6e532b0122dbc50ad44002ac9fc8d1d6e26922add37e29")
        || !matches(memory, 0x41c72, 0x1d0, "2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b"))
        return false;
    const auto decode = [&memory](std::uint32_t address, std::size_t size, std::uint32_t rows,
        std::string_view input_hash, std::string_view output_hash)
        -> std::optional<std::vector<std::uint8_t>> {
        const auto source = memory.read_linear_range(address, size);
        if (!source || to_hex(sha256(*source)) != input_hash || (*source)[0] || (*source)[1] != 12
            || (*source)[2] != 0x80 || (*source)[3] != rows) return std::nullopt;
        const std::size_t limit = 6U * rows * 4U;
        std::vector<std::uint8_t> pixels;
        pixels.reserve(limit);
        std::size_t cursor = 4;
        while (pixels.size() < limit) {
            if (cursor >= size) return std::nullopt;
            const auto control = (*source)[cursor++];
            const auto family = control >> 6U;
            std::uint32_t count = control & 63U;
            std::uint8_t first = 0, second = 0;
            if (!family) {
                count = control ? control : 256U;
                while (count-- && pixels.size() < limit) {
                    if (cursor + 2U > size) return std::nullopt;
                    pixels.push_back((*source)[cursor++]); pixels.push_back((*source)[cursor++]);
                }
                continue;
            }
            if (family == 1) {
                if (cursor >= size) return std::nullopt;
                first = second = (*source)[cursor++];
            } else {
                if (family == 2) {
                    if (cursor >= size) return std::nullopt;
                    count = (count << 8U) | (*source)[cursor++];
                }
                if (cursor + 2U > size) return std::nullopt;
                second = (*source)[cursor++]; first = (*source)[cursor++];
            }
            if (!count) count = 65536U;
            while (count-- && pixels.size() < limit) {
                pixels.push_back(first); pixels.push_back(second);
            }
        }
        if (cursor != size || to_hex(sha256(pixels)) != output_hash) return std::nullopt;
        return pixels;
    };
    auto base = decode(0x6c762, 743, 46, "7196d081d404ecc75c09aaf1637325f62f4f8ecdfd9d7bb10f28870c6b8ba315",
        "2ca0365fd1410fcbec3543424786dd93e91eed56332bb47247f24ddd0094f7f6");
    const unsigned project = hit.identity - 0x50U;
    const unsigned rows = project == 3 ? 32U : project == 4 ? 37U : project == 5 ? 31U : 27U;
    const auto overlay = project == 3
        ? decode(0x6cc24, 318, rows, "8ec96b8cea91b1ce191e01f3c2c627514b92b6b5c8ba7b7d59f5adc53f560d5a",
            "0eaff2fedb5613c3609548d605ed1823aaa4802e6e821fe4d5ba3a522fe3e86c")
        : project == 4
        ? decode(0x6cd62, 412, rows, "6e05db96d89e6fc0a64f860ec6326f4dca6ee0398e92f7a0b00bbcdc090d62fd",
            "13371500a33bbd3243e649b110f9e1afe45df625ec1075e917c9a0adff3f7723")
        : project == 6
        ? decode(0x6cf8a, 218, rows, "11ea906a9f8b39d5f5d7395f86e3852b7f27eb956e137e50f076af2896997e57",
            "b392be844bf9a26d96a814f41d22f8d420ce50ebd598a9b27a440e3662d4112a")
        : decode(0x6cefe, 140, rows, "202b95898f8115371d68bd04678219b76a2a9001b25f4828108877b8a708906c",
            "2d5e238bdc51b3ce9b5beb03bede358bc0f48348d314918f5f27fe372928a4a1");
    if (!base || !overlay) return false;
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < rows; ++row)
            for (unsigned col = 0; col < 6; ++col)
                (*base)[plane * 46U * 6U + row * 6U + col] = (*overlay)[plane * rows * 6U + row * 6U + col];
    NativeRuntimeEffectBatch effects{"deuteros-production-grid-" + std::to_string(hit.generation)
        + "-" + std::to_string(hit.host_event_count), true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x415f0, W::word, 0x804dU + project);
    add(0x410c8, W::word, 12); add(0x410ca, W::word, 0x8000U + rows);
    add(0x410cc, W::word, 3); add(0x410ce, W::word, rows);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 46; ++row)
            for (unsigned col = 0; col < 6; ++col) {
                const auto scratch = 0x256c0U + plane * 0x1a40U + row * 0x38U + col;
                const auto display = graphics.display_base + 0x881U + plane * 0x1f40U + row * 0x28U + col;
                // $41bb4 initializes the scratch destination. Its old contents
                // need not have been written by an earlier screen operation.
                if (!memory.read_linear_range(display, 1)) return false;
                const auto pixel = (*base)[plane * 46U * 6U + row * 6U + col];
                add(scratch, W::byte, pixel); add(display, W::byte, pixel);
            }
    return memory.apply(effects).accepted;
}

} // namespace eon

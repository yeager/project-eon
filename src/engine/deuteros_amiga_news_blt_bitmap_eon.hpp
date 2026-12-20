#pragma once

#include "engine/deuteros_amiga_news_post_clear_setup_eon.hpp"

namespace eon {

// Eon's synchronous subset of BltBitMap. This is a semantic policy, not an
// observation of the original library or of the blitter. WaitBlit remains
// the next caller boundary. Only the exact aligned, non-overlapping copy
// requested by the admitted News caller is supported.
struct DeuterosAmigaNewsBltBitMapEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source_bitmap = 0, destination_bitmap = 0;
    std::uint32_t copied_bytes = 0, stop_before_address = 0;
    bool eon_synchronous_copy = false, original_execution_observed = false;
};

[[nodiscard]] inline DeuterosAmigaNewsBltBitMapEonResult
advance_deuteros_amiga_news_blt_bitmap(
    const DeuterosAmigaNewsPostClearSetupEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBltBitMapEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation
        || previous.generation != graphics.generation || !graphics.library_token
        || previous.a0 != 0x25620 || previous.a1 != 0x12e3a
        || previous.a6 != graphics.library_token || previous.a2 != 0
        || previous.data != std::array<std::uint32_t, 8>{0, 0, 0x40, 0x39, 0xf0, 0x60, 0xc0, 0x0f}
        || previous.vector_offset != -0x1e || previous.stop_before_address != 0x2e422
        || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x2e3f2, 0x34, "b67f392579fae32df5b2d3c8a58687d7df22e4652be17bbe4bf7c36f3bb29805"))
        return reject("Deuteros News blit lacks its owned caller or library token");

    // Classic BitMap header: UWORD BytesPerRow, UWORD Rows, UBYTE Flags,
    // UBYTE Depth, UWORD pad, followed by eight plane pointers. The source
    // and destination headers are live owned memory, not fixed display aliases.
    for (const auto bitmap : {previous.a0, previous.a1}) {
        if (read(memory, bitmap, 2) != 40 || read(memory, bitmap + 2, 2) != 200
            || read(memory, bitmap + 5, 1) != 4)
        {
            result.error = "Deuteros News blit bitmap geometry differs at " + std::to_string(bitmap)
                + " row=" + std::to_string(read(memory, bitmap, 2).value_or(0xffffffffU))
                + " rows=" + std::to_string(read(memory, bitmap + 2, 2).value_or(0xffffffffU))
                + " depth=" + std::to_string(read(memory, bitmap + 5, 1).value_or(0xffffffffU));
            return result;
        }
    }
    struct Range { std::uint32_t start; std::uint32_t end; };
    std::array<Range, 8> ranges{};
    std::array<std::uint32_t, 8> planes{};
    for (std::size_t i = 0; i < planes.size(); ++i) {
        const auto bitmap = i < 4 ? previous.a0 : previous.a1;
        const auto plane = read(memory, bitmap + 8U + static_cast<std::uint32_t>(i % 4U) * 4U, 4);
        if (!plane || !*plane || (*plane & 1U) || *plane > 0x1000000U - 8000U)
            return reject("Deuteros News blit plane pointer is unowned or outside 24-bit memory");
        planes[i] = *plane;
        ranges[i] = {*plane, *plane + 8000U};
        for (std::size_t j = 0; j < i; ++j)
            if (ranges[i].start < ranges[j].end && ranges[j].start < ranges[i].end)
                return reject("Deuteros News blit overlapping planes require another policy");
    }

    NativeRuntimeEffectBatch effects{"deuteros-news-blt-bitmap-eon-"
        + std::to_string(previous.generation) + "-" + std::to_string(previous.selection_sequence), true, {}};
    effects.effects.reserve(4U * 96U * 30U);
    for (std::uint32_t plane = 0; plane < 4; ++plane) {
        for (std::uint32_t row = 0; row < 96; ++row) {
            const auto source = planes[plane] + row * 40U;
            const auto destination = planes[plane + 4U] + (row + 57U) * 40U + 8U;
            const auto bytes = memory.read_linear_range(source, 30);
            // Minterm $c0 copies B without reading C. A previously unknown
            // destination becomes known only for the bytes actually written.
            if (!bytes)
                return reject("Deuteros News blit source bytes are unowned");
            for (std::uint32_t column = 0; column < 30; ++column)
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, destination + column},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*bytes)[column]});
        }
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.source_bitmap = previous.a0;
    result.destination_bitmap = previous.a1;
    result.copied_bytes = 4U * 96U * 30U;
    result.stop_before_address = 0x2e42c;
    result.eon_synchronous_copy = true;
    result.accepted = true;
    return result;
}

} // namespace eon

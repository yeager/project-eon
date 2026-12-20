#pragma once

#include "engine/deuteros_amiga_news_bulletins_report_render_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsPostReportEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
    bool original_execution_observed = false;
};

// The report return enters $3f7a8 and then the $2e/$15a0 planar copy.
// Commit both local operations together, stopping before the next caller.
[[nodiscard]] inline DeuterosAmigaNewsPostReportEonResult
advance_deuteros_amiga_news_post_report(
    const DeuterosAmigaNewsBulletinsReportRenderEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsPostReportEonResult result;
    const auto& text = previous.checkpoint;
    if (!previous.accepted || !text.eon_rendered || text.original_execution_observed
        || !graphics.generation || text.generation != graphics.generation || !text.selection_sequence
        || text.stop_before_address != 0x39676
        || (text.text_key != "deuteros.amiga.news.report-french"
            && text.text_key != "deuteros.amiga.news.report-german"
            && text.text_key != "deuteros.amiga.news.report-english")) {
        result.error = "Deuteros News post-report text checkpoint differs";
        return result;
    }
    if (graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x410d8, 4) != graphics.display_base
        || read(memory, 0x42086, 4) != 0x22748 || read(memory, 0x3939e, 1) != 1) {
        result.error = "Deuteros News post-report graphics state differs: display="
            + std::to_string(graphics.display_base) + " pointer="
            + std::to_string(read(memory, 0x1f168, 4).value_or(0xffffffffU)) + " second="
            + std::to_string(read(memory, 0x410d8, 4).value_or(0xffffffffU)) + " source="
            + std::to_string(read(memory, 0x42086, 4).value_or(0xffffffffU)) + " flag="
            + std::to_string(read(memory, 0x3939e, 1).value_or(0xffffffffU));
        return result;
    }
    const auto check_code = [&memory, &result](std::uint32_t address, std::size_t count,
                                               std::string_view hash) {
        if (matches(memory, address, count, hash)) return true;
        result.error = "Deuteros News post-report source differs at address "
            + std::to_string(address);
        return false;
    };
    if (!check_code(0x39676, 0x46, "ed661fbcb1f307bfdd1d38b37d479d63361c38874603dbc0a3faad289b7c1597")
        || !check_code(0x3f7a8, 20, "2ed49faf9d9a87986b075890b247f699e89a8e9e1b2970eca7d9830bd952a9ed")
        || !check_code(0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !check_code(0x3f7fa, 14, "3919d3c458799ed969fde892733ff1dc59c0007571d0202b5f5e69b5af91c54a")
        || !check_code(0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !check_code(0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
        || !check_code(0x41faa, 0xe0, "4f36f8b785452f02cfbc0be2da879439ee0c5e3eb3cbc6ad2f28149da2b3ecf9")) {
        return result;
    }
    const auto mask = read(memory, 0x3f7be, 2);
    const auto record = memory.read_linear_range(0x3f7fa, 14);
    if (!mask || *mask > 0x0f || !record || !memory.read_linear_range(0x3f7c2, 56)) {
        result.error = "Deuteros News post-report record state is unowned"; return result;
    }
    const auto source = 0x422faU + 0x22748U + 4U + (46U / 9U) * 0x700U + (46U % 9U) * 12U;
    const auto destination = graphics.display_base + 0x15U + 0xa0U * 0x28U;
    std::vector<std::uint8_t> pixels;
    for (std::uint32_t row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
        if (!bytes) { result.error = "Deuteros News post-report image is unowned"; return result; }
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    if (to_hex(sha256(pixels)) != "490b9fa5b5c7dba3f79fe72ace90f286036c6087fe857e2bbabcdebffccfdf18") {
        result.error = "Deuteros News post-report image differs"; return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-post-report-" + std::to_string(graphics.generation)
        + "-" + std::to_string(text.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // $3f7a8 clears this word before the record copy; $3967c sets it
    // to 3 before any subsequent consumer. Commit the final local value.
    add(0x3f760, MemoryTransferElementWidth::byte, 0);
    add(0x3f7be, MemoryTransferElementWidth::word, 0x0f);
    for (std::uint32_t i = 0; i < 56; ++i) add(0x3f7c2U + i, MemoryTransferElementWidth::byte, (*record)[i % 14U]);
    add(0x3f78c, MemoryTransferElementWidth::word, 3);
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = destination + row * 0x28U + column + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros News post-report display is unowned"; return result;
                }
                add(address, MemoryTransferElementWidth::byte, pixels[row * 12U + column * 4U + plane]);
            }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation; result.selection_sequence = text.selection_sequence;
    result.source = source; result.destination = destination; result.copied_bytes = 192;
    result.stop_before_address = 0x39692; result.accepted = true;
    return result;
}

} // namespace eon

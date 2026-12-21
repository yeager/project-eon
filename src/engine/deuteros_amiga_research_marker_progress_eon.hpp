#pragma once

#include "engine/deuteros_amiga_research_marker_text_eon.hpp"

namespace eon {
// The $9c stream is followed by a second terminator and a separate
// percentage suffix. Preserve that bounded source before workspace reuse.
[[nodiscard]] inline bool transfer_deuteros_research_marker_suffix(
    std::uint64_t generation, bool english, const NativeRuntimeMemory& source,
    NativeRuntimeMemory& destination) {
    using namespace deuteros_action_button_detail;
    if (!generation) return false;
    const std::uint32_t resident = english ? 0x1cfdfU : 0x1d0d5U;
    if (matches(destination, resident, english ? 12U : 18U, english
        ? "77023e75d37919f8aebdda59c550367b70ae2306396a937d81686ce35fb184b9"
        : "3e049e33b5058c711b3aa1717bd463ed724c83f5f6acea2d86f7d6fdd2996cdd")) return true;
    if ((english && read(source, 0x1c5da, 2) != 0x0c33)
        || (!english && read(source, 0x29698, 2) != 0x0d22)) return false;
    const std::uint32_t target = english ? 0x1cfdfU : 0x1d0d5U;
    const auto bytes = source.read_linear_range(english ? target : 0x29540U + target - 0x1c482U, english ? 12U : 18U);
    if (!bytes || to_hex(sha256(*bytes)) != (english
        ? "77023e75d37919f8aebdda59c550367b70ae2306396a937d81686ce35fb184b9"
        : "3e049e33b5058c711b3aa1717bd463ed724c83f5f6acea2d86f7d6fdd2996cdd")) return false;
    if (destination.read_linear_range(target, bytes->size()) == bytes) return true;
    NativeRuntimeEffectBatch batch{"deuteros-research-marker-suffix-source-" + std::to_string(generation), true, {}};
    for (std::size_t i = 0; i < bytes->size(); ++i)
        batch.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, target + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*bytes)[i]});
    return destination.apply(batch).accepted;
}

struct DeuterosResearchMarkerProgressEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t progress = 0, position = 0, cursor_after = 0, pending_suffix = 0;
    std::uint32_t glyph_count = 0, stop_before_address = 0;
};

// Finish the final position control, consume the adjacent terminator, and
// render the source's numeric progress. Stop before the localized suffix.
[[nodiscard]] inline DeuterosResearchMarkerProgressEon advance_deuteros_research_marker_progress(
    const DeuterosResearchMarkerTextEon& previous, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchMarkerProgressEon result;
    result.error = "Deuteros Research progress lacks its owned marker, number service or display";
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22;
    const std::uint32_t stream = german ? 0x1d0aeU : 0x1cfbaU;
    const std::uint32_t tail = stream + (german ? 39U : 37U);
    if (!previous.accepted || previous.segment != 1 || !previous.generation
        || previous.generation != graphics.generation || !previous.selection_sequence
        || (language != 0x0c33 && !german) || previous.next_control != stream + (german ? 35U : 33U)
        || read(memory, 0x1f974, 4) != previous.cursor_after || read(memory, 0x1f96c, 4) != previous.foreground
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x19d24, 4) != 0x19dfc
        || !matches(memory, 0x25384, 0x2a, "c2101a124d7c900ad6f660cfda24505b49b769d7e2160e96ddf53fd442d8b974")
        || !matches(memory, 0x1fe88, 0x56, "3bceeb85309fe419982f510c70079a27549af36c5b79545f1dd030bf14df5273")
        || !matches(memory, 0x1f9f6, 0xa, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948")
        || !matches(memory, 0x1fc22, 0x7a, "14bad66df34c5d4200afe7ba9cef8ac114afaf31d9be133d428c1af727c0fe89")
        || !matches(memory, 0x1fbe6, 0x3c, "cbddd93eb43c498079e7e2175f8f7d6178c357aa6b5241631e717f9037cff414")
        || !matches(memory, tail, german ? 18U : 12U, german
            ? "3e049e33b5058c711b3aa1717bd463ed724c83f5f6acea2d86f7d6fdd2996cdd"
            : "77023e75d37919f8aebdda59c550367b70ae2306396a937d81686ce35fb184b9"))
        return result;
    const auto controls = memory.read_linear_range(previous.next_control, 4);
    const auto flag = read(memory, 0x1fe54, 1), progress = read(memory, 0x19e00, 1);
    const auto bg = read(memory, 0x1f970, 4);
    const auto background = bg ? memory.read_linear_range(*bg, 8) : std::nullopt;
    const auto foreground = memory.read_linear_range(previous.foreground, 8);
    if (!controls || (*controls)[0] != 0x16 || (*controls)[3] != 0 || !flag || *flag > 2
        || !progress || !background || !foreground) return result;
    const auto offset = std::min<std::uint32_t>((*controls)[2], 0x30U) * 0xa0U + (*controls)[1];
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    std::array<std::uint8_t, 2> glyphs{};
    std::size_t count = 0;
    const auto tens = *progress / 10U;
    if (tens || *flag != 2) glyphs[count++] = static_cast<std::uint8_t>(tens ? 0x30U + tens : *flag ? 0x30U : 0x20U);
    glyphs[count++] = static_cast<std::uint8_t>(0x30U + *progress % 10U);
    if (cursor != graphics.display_base + offset || offset % 0x28U + count > 0x28U
        || offset / 0x28U + 8U > 200U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U) return result;
    NativeRuntimeEffectBatch batch{"deuteros-research-marker-progress-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    if (*progress >= 10) add(0x202b8, MemoryTransferElementWidth::byte, 2);
    add(0x1fe54, MemoryTransferElementWidth::byte, 0);
    for (std::size_t x = 0; x < count; ++x) {
        const auto glyph = memory.read_linear_range(0x1f46eU + (glyphs[x] - 0x20U) * 8U, 8);
        if (!glyph) return result;
        for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = cursor + x + row * 0x28U + plane * 0x1f40U;
            if (!memory.read_linear_range(address, 1)) return result;
            const auto bits = (*glyph)[row];
            add(static_cast<std::uint32_t>(address), MemoryTransferElementWidth::byte,
                static_cast<std::uint8_t>((static_cast<std::uint8_t>(~bits) & (*background)[plane * 2U + 1U])
                    | (bits & (*foreground)[plane * 2U + 1U])));
        }
    }
    const auto after = cursor + static_cast<std::uint32_t>(count);
    add(0x1f974, MemoryTransferElementWidth::longword, after);
    // $1f9f6 sets text mode before the suffix's first glyph.
    add(0x1f98c, MemoryTransferElementWidth::byte, 1);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.progress = *progress; result.position = cursor; result.cursor_after = after;
    result.pending_suffix = tail + 1U; result.glyph_count = static_cast<std::uint32_t>(count);
    result.stop_before_address = 0x1fa08; result.accepted = true; result.error.clear();
    return result;
}
} // namespace eon

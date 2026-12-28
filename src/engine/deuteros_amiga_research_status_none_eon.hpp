#pragma once

#include "engine/deuteros_amiga_research_status_zero_return_eon.hpp"

namespace eon {

struct DeuterosResearchStatusNoneEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t position = 0, cursor_after = 0, source_offset = 0, source_size = 0;
    std::string_view text_key;
};

// $2532c selects index $4a when the Research descriptor is zero.
// Render the selected language's bounded plain-text stream, stopping at
// the caller's next input read. No input result is manufactured.
[[nodiscard]] inline DeuterosResearchStatusNoneEon
advance_deuteros_research_status_none(const DeuterosAmigaResearchStatusZeroReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchStatusNoneEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22;
    const bool french = language == 0x0d0c;
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || previous.stop_before_address != 0x2532e || previous.descriptor
        || (language != 0x0c33 && !german && !french) || read(memory, 0x19dfc, 2) != 0
        || read(memory, 0x1f974, 4) != previous.cursor || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00)
        return reject("Deuteros Research None caller or display: language="
            + std::to_string(language.value_or(0xffffffffU))
            + " cursor=" + std::to_string(read(memory, 0x1f974, 4).value_or(0xffffffffU))
            + " expected=" + std::to_string(previous.cursor));
    if (!matches(memory, 0x252c6, 0x44, "d82006bda6f5890da0c3ae64c53ae3c40e3a51b596d22e43d9abd4367d6db16e"))
        return reject("Deuteros Research None code $252c6 is not owned");
    if (!matches(memory, 0x2532c, 0x32, "86ac7faa5a76eb07ccdaa49d0b18dff4b87475f75e80c4b082cb7820b8cdbd61"))
        return reject("Deuteros Research None code $2532c is not owned");
    if (!matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb"))
        return reject("Deuteros Research None code $1fb9a is not owned");
    if (!matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return reject("Deuteros Research None font $1f46e is not owned");
    const auto word = read(memory, 0x1c516, 2);
    if (!word) return reject("Deuteros Research None table $1c516 is unowned");
    const auto target = static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*word);
    const std::uint32_t source = french ? 0x1caf8U : german ? 0x1caf3U : 0x1cab0U;
    const std::uint32_t size = (german || french) ? 5U : 8U;
    if (target != source || !matches(memory, source, (german || french) ? 6U : 8U, french
        ? "1923d07a55c3b51386b28eb992b6ea36ac255ef92c6cadf21754ca0ab7c4f6a7" : german
        ? "b3e03e4d213aa524b60f8e06e58afbc8b8fde8f04e9e1b56eaac845824f8fa43"
        : "660b9f53eff81bb17051d3f9ca222391e178a0cb344bdc14ca2f22488c65ae10"))
        return reject("Deuteros Research None text differs: target=" + std::to_string(target)
            + " expected=" + std::to_string(source));
    const auto text = memory.read_linear_range(source, size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    if (!text || !font || !bg || !fg || previous.cursor < graphics.display_base) return result;
    const auto offset = previous.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + size > 0x28U || offset / 0x28U + 8U > 200U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U) return result;
    NativeRuntimeEffectBatch batch{"deuteros-research-none-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    for (std::uint32_t x = 0; x < size; ++x) {
        const auto glyph = (*text)[x];
        if (glyph < 0x20 || glyph > 0x7e) return result;
        for (std::uint32_t y = 0; y < 8; ++y) for (std::uint32_t p = 0; p < 4; ++p) {
            const auto at = previous.cursor + x + y * 0x28U + p * 0x1f40U;
            if (!memory.read_linear_range(at, 1)) return result;
            const auto bits = (*font)[(glyph - 0x20U) * 8U + y];
            const auto pixel = static_cast<std::uint8_t>(((*bg)[p * 2U + 1U] & ~bits) | ((*fg)[p * 2U + 1U] & bits));
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, pixel});
        }
    }
    batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, previous.cursor + size});
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.position = previous.cursor; result.cursor_after = previous.cursor + size;
    result.source_offset = french ? 0x13a76U : german ? 0x162f1U : 0x77ab0U; result.source_size = size;
    result.text_key = french ? "deuteros.amiga.production.status-none-french"
        : german ? "deuteros.amiga.production.status-none-german" : "deuteros.amiga.production.status-none";
    result.accepted = true; result.error.clear();
    return result;
}

} // namespace eon

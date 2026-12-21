#pragma once

#include "engine/deuteros_amiga_training_control_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingControlHighlightEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t position = 0, cursor_after = 0, source = 0, source_offset = 0, glyph_count = 0;
    std::string_view text_key;
    bool eon_rendered = false, original_execution_observed = false;
};

// $22484 clears the label row using stream 1, then tail-calls the
// selected string. The original font and palette determine the pixels.
[[nodiscard]] inline DeuterosAmigaTrainingControlHighlightEonResult
advance_deuteros_amiga_training_control_highlight(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingControlHighlightEonResult result;
    const auto hit = resolve_deuteros_amiga_training_control(memory, selection.mouse_x, selection.mouse_y);
    if (!selection.accepted || !selection.eon_applied || selection.original_execution_observed
        || !selection.changed || selection.stop_before_address != 0x22484 || !selection.host_event_count
        || !graphics.generation || selection.generation != graphics.generation || !hit
        || hit->identity != selection.hit.identity || hit->index != selection.hit.index
        || read(memory, 0x22292, 4) != hit->identity || read(memory, 0x2229e, 2) != hit->index
        || read(memory, 0x3f752, 1) != 0 || !read(memory, 0x3f7be, 2)
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x22484, 0x8e, "396d4be76a908b3fa49f665210877d4e3f0ac9a433086dbbee1de715eb84f75d")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3fb96, 14, "4db9ad64c4a64f6be4e169c230e18da896004a17910a7a2ae69c921607e9cf91")
        || !matches(memory, 0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x310, "6603a293fea120d4e5bb2de7f6fa826589e8708e1a27197c4c3c2290b1f397b9")
        || !matches(memory, 0x1c7c3, 14, "86e5524f861b09c722b4e7e84b942d3a6841674b636b730a75fefc2d66f2afa3")) {
        result.error = "Deuteros Training highlight lacks its owned selection or renderer"; return result;
    }
    struct Profile {
        std::uint32_t source, offset, length;
        std::string_view key, table_hash, text_hash;
    };
    static constexpr std::array<std::array<Profile, 2>, 3> profiles{{
        {{{0x1c98b, 489867, 14, "deuteros.amiga.training.return-to-pool",
            "a55d69c8253f3bee6326d2ea106e908dd86033dd65f2ba60ed28bba634ccd844",
            "839b2bb6851613e5fc431c3eef55dce5e698b57612d6edee6bf18188ce54d9fb"},
          {0x1c99a, 489882, 7, "deuteros.amiga.training.recruit",
            "39ba007e4f3123afdea23f203287e782ce779bb5b34fdc148f33010acc37cfab",
            "0c0815444ec6dcd8c8e76bf0a94e1f4ed433f9a04d4d93b5d713a196f266f5be"}}},
        {{{0x1c9cb, 80201, 14, "deuteros.amiga.training.return-to-pool-french",
            "ada02b8b82c7faf24597e90c7b6dc34d35c9ea972ae7a02a0f28fc813b590f7d",
            "a6fdb0539bda9df4586dd9323e44dbd82afb677c20de3899d2a58f90c06a1786"},
          {0x1c9da, 80216, 8, "deuteros.amiga.training.recruit-french",
            "8821a737d87ffd0a1b11f949f6304d48a5491a8cb6365cdb2b029bc8d71a0436",
            "9eb0cfdb95f648287090afd524bec2e6341ee76559625a2daac35da5e58fb73a"}}},
        {{{0x1c9c3, 90561, 15, "deuteros.amiga.training.return-to-pool-german",
            "ee9838201bf10477554b10b4146dc8086272ca07a123ed13db234568daf3e1cc",
            "e019295143d5d3b253a1184da1df3a7a6265ee4693d56a7fb069fe531d2e3c71"},
          {0x1c9d3, 90577, 6, "deuteros.amiga.training.recruit-german",
            "cb20296498f0dfb1c4d435462bf13ed539fdfe8a7adbca292a40f2a660b7f1b5",
            "09a585821aee09a73f2058b0a44339d9ca77dd9facdc723eb80f647727b4dbb2"}}}
    }};
    static_assert([] {
        for (const auto& bank : profiles)
            for (const auto& profile : bank)
                if (profile.table_hash.size() != 64 || profile.text_hash.size() != 64) return false;
        return true;
    }(), "Training source profiles require full SHA-256 values");
    const auto table = 0x1c482U + static_cast<std::uint32_t>(hit->identity) * 2U;
    const auto offset = read(memory, table, 2);
    const Profile* profile = nullptr;
    for (const auto& bank : profiles) {
        const auto& candidate = bank[hit->slot % 2U];
        if (offset && static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*offset) == candidate.source
            && matches(memory, table, 2, candidate.table_hash)
            && matches(memory, candidate.source, candidate.length + 1U, candidate.text_hash)) {
            profile = &candidate; break;
        }
    }
    if (!profile) {
        const auto digest = [&memory](std::uint32_t address, std::size_t count) {
            const auto bytes = memory.read_linear_range(address, count);
            return bytes ? to_hex(sha256(*bytes)) : std::string("unowned");
        };
        result.error = "Deuteros Training highlight string differs from its source (table="
            + digest(table, 2) + ", offset=" + (offset ? std::to_string(*offset) : "unowned");
        if (offset) {
            const auto resolved = static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*offset);
            if (resolved >= 0 && resolved <= 0xffffff - 16)
                result.error += ", stream=" + std::to_string(resolved) + ", sha="
                    + digest(static_cast<std::uint32_t>(resolved), hit->slot % 2U == 0 ? 16U : 9U);
        }
        result.error += ")";
        return result;
    }
    const auto source = profile->source, length = profile->length;
    const auto column = read(memory, 0x1c7c4, 1), line = read(memory, 0x1c7c5, 1);
    const auto flags = read(memory, 0x3f7be, 2);
    const auto row = memory.read_linear_range(0x3fb96, 14), bg = memory.read_linear_range(0x1f8ec, 8);
    const auto fg = memory.read_linear_range(0x1f964, 8), font = memory.read_linear_range(0x1f46e, 0x310);
    const auto text = memory.read_linear_range(source, length);
    if (!column || !line || *line >= 0x31 || *column + 30U > 0x28 || !flags
        || !row || ((*row)[0] & 0x80U) || !bg || !fg || !font || !text) {
        result.error = "Deuteros Training highlight inputs are unowned"; return result;
    }
    const auto displacement = *line * 0xa0U + *column;
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + displacement) & 0xffffU);
    if (cursor != graphics.display_base + displacement || displacement + 7U * 0x28U + 30U > 0x1f40U) {
        result.error = "Deuteros Training highlight exceeds the display"; return result;
    }
    NativeRuntimeEffectBatch batch{"deuteros-training-control-highlight-" + std::to_string(selection.generation)
        + "-" + std::to_string(selection.host_event_count), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f7be, MemoryTransferElementWidth::word, *flags | 4U);
    for (std::uint32_t i = 0; i < row->size(); ++i) add(0x3f7deU + i, MemoryTransferElementWidth::byte, (*row)[i]);
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor + length);
    for (std::uint32_t x = 0; x < 30; ++x) {
        if (x < length && ((*text)[x] < 0x20 || (*text)[x] > 0x81)) {
            result.error = "Deuteros Training highlight contains an unsupported glyph"; return result;
        }
        for (std::uint32_t y = 0; y < 8; ++y) {
            const auto glyph = x < length ? (*font)[(static_cast<std::uint32_t>((*text)[x]) - 0x20U) * 8U + y] : 0U;
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + x + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros Training highlight pixels are unowned"; return result;
                }
                const auto pixel = ((*bg)[plane * 2U + 1U] & (~glyph & 0xffU)) | ((*fg)[plane * 2U + 1U] & glyph);
                add(address, MemoryTransferElementWidth::byte, pixel);
            }
        }
    }
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = selection.generation; result.host_event_count = selection.host_event_count;
    result.position = cursor; result.cursor_after = cursor + length; result.source = source;
    result.source_offset = profile->offset; result.glyph_count = length;
    result.text_key = profile->key;
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon

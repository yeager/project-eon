#pragma once

#include "engine/millennium_dos_research_completion.hpp"

namespace eon {

struct MillenniumDosSecondarySelection {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t project = 0, next_instruction = 0;
};

// $9f17 resumes after cursor hide and screen restore. The selected list
// record's kind is translated through $9cb8 before the second base slot
// is written. Ordinary kinds return through $9fba; kind five's
// zero-progress branch continues at $9fc2.
[[nodiscard]] inline MillenniumDosSecondarySelection select_millennium_dos_secondary_event(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t returned_target,
    std::uint16_t instruction) {
    MillenniumDosSecondarySelection out;
    out.error = "Second event selection requires the owned $9f17 caller and completed source record";
    if (!generation || !cs || returned_target != 0x4bf7 || instruction != 0x9f1d
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    // The 23 canonical records use $9cb8..$9cce. $9ccf/$9cd0
    // are mutable list-layout bytes written by $9e1b/$9e22.
    for (const auto& [start, count] : {std::pair{0x9f17U, 0xb6U}, {0x9cb8U, 0x17U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) {
                out.error = "Secondary selection source differs at " + std::to_string(start + i); return out;
            }
    const auto base = word(0xda20), ordinal = word(0x9726), source = word(0x972c), count = word(0x972e);
    const auto list = word(0x972a);
    if (base != 0x12cc || !ordinal || !*ordinal || !count || *count > 23 || *ordinal > *count
        || list != 0x9a22 || !source || *source != 0x9a22U + (*ordinal - 1U) * 0x1cU) {
        out.error = "Secondary selection list differs: base=" + std::to_string(base.value_or(0xffff))
            + " ordinal=" + std::to_string(ordinal.value_or(0xffff)) + " count=" + std::to_string(count.value_or(0xffff))
            + " list=" + std::to_string(list.value_or(0xffff)) + " source=" + std::to_string(source.value_or(0xffff));
        return out;
    }
    const auto kind = byte(*source);
    if (!kind || *kind >= 0x17) return out;
    const auto translated = byte(0x9cb8U + *kind);
    if (!translated || *translated >= 23) return out;
    const unsigned record = 0x281cU + static_cast<unsigned>(*translated) * 0x1cU;
    const auto progress = byte(record + 6U), completed = byte(record + 7U);
    const auto capacity = word(record + 0x1aU);
    // $9f4d compares the progress byte to 100 and resets it in the
    // canonical record. Kinds zero, one and three fall through $9fba to $7fcd.
    const bool completed_plain = (byte(record) == 0 || byte(record) == 1 || byte(record) == 3)
        && byte(record) == *kind && completed == 100 && progress && *progress <= 100;
    // $9cdd admits records by +7. $9f52 clears +6 when it equals 100;
    // $9fbd takes the zero-progress branch after that normalization.
    const bool kind_five = byte(record) == 5 && progress && *progress <= 100 && completed == 100;
    if ((!completed_plain && !kind_five) || !capacity) {
        out.error = "Secondary selection record differs: kind=" + std::to_string(*kind)
            + " translated=" + std::to_string(*translated) + " type=" + std::to_string(byte(record).value_or(0xff))
            + " progress=" + std::to_string(progress.value_or(0xff)) + " completed=" + std::to_string(completed.value_or(0xff));
        return out;
    }
    const auto project = static_cast<std::uint16_t>(record - 0x281cU + 1U);
    if (project > 256) return out;
    out.effects = {"millennium-second-event-selection-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0x1300, W::word, 0); put(0x1302, W::word, project);
    if (*progress == 100) put(record + 6U, W::byte, 0);
    const std::uint16_t selected_progress = *progress == 100 ? 0 : *progress;
    put(0x1306, W::byte, selected_progress); put(0x1308, W::word, *capacity);
    out.project = project;
    out.next_instruction = completed_plain || selected_progress ? 0x7fcd : 0x9fc2;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

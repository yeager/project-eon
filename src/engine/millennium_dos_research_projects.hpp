#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <optional>
#include <span>

namespace eon {
namespace millennium_research_projects_detail {
inline std::optional<std::uint16_t> word(const NativeRuntimeMemory& memory,
                                       std::uint16_t segment, unsigned offset) {
    if (offset >= 0xffffU) return std::nullopt;
    const auto lo = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(offset));
    const auto hi = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(offset + 1U));
    if (!lo || !hi) return std::nullopt;
    return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
}

inline bool source(std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
                   std::uint16_t segment) {
    if (!segment || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return false;
    for (unsigned i = 0; i < 0x38U; ++i)
        if (memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(0x9eceU + i))
            != game[0x9dceU + i]) return false;
    return true;
}
} // namespace millennium_research_projects_detail

struct MillenniumDosResearchProjectSelection {
    bool accepted = false;
    std::uint16_t project = 0;
    std::uint8_t progress = 0;
    std::uint16_t next_instruction = 0;
    NativeRuntimeEffectBatch effects;
};

// $9ed8 hides the map cursor through $9ebc. On its return $9edb..$9f00
// transfers the selected source record into the base's research field.
// Mode 1 uses the five $281c records from $27fc+4. The list's selected
// ordinal is one-based. A zero ordinal clears it.
// This does not manufacture a selection or perform the cursor hide.
[[nodiscard]] inline MillenniumDosResearchProjectSelection select_millennium_dos_research_project(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t returned_target, std::uint16_t instruction) {
    using namespace millennium_research_projects_detail;
    MillenniumDosResearchProjectSelection out;
    if (returned_target != 0x9ebc || instruction != 0x9edb
        || !source(game, memory, segment)) return out;
    const auto mode = memory.read_dos_owned_byte(segment, 0xda13);
    const auto selected = word(memory, segment, 0x9726);
    const auto list = word(memory, segment, 0x972a);
    const auto count = word(memory, segment, 0x972e);
    const auto base = word(memory, segment, 0xda20);
    if (mode != 1 || !selected || !list || !count || !base || !*base
        || *list != 0x281c || *count != 5 || *selected > *count
        || static_cast<unsigned>(*base) + 0x34U > 0x10000U) return out;
    if (*selected) {
        const auto record = word(memory, segment, 0x972c);
        const auto expected = static_cast<std::uint16_t>(*list + (*selected - 1U) * 0x1cU);
        if (!record || *record != expected || *record < 0x281cU) return out;
        const auto progress = memory.read_dos_owned_byte(segment,
            static_cast<std::uint16_t>(*record + 7U));
        if (!progress) return out;
        out.project = static_cast<std::uint16_t>(*record - 0x281cU + 1U);
        out.progress = *progress;
    }
    out.effects = {"millennium-dos-research-selection-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(static_cast<std::uint16_t>(*base + 0x2eU), MemoryTransferElementWidth::word, out.project);
    put(static_cast<std::uint16_t>(*base + 0x33U), MemoryTransferElementWidth::byte, out.progress);
    out.next_instruction = 0x7e4d;
    out.accepted = true;
    return out;
}
} // namespace eon

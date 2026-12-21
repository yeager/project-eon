#pragma once

#include "engine/millennium_dos_research_completion.hpp"

namespace eon {

// $887a carries the second event from 99 to 100. Kind zero dispatches
// through $8970 to the type-one template at $8be6.
[[nodiscard]] inline MillenniumDosResearchCompletion plan_millennium_dos_kind_zero_production(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs) {
    MillenniumDosResearchCompletion out;
    out.error = "Kind-zero production requires an owned second-event carry";
    if (!generation || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x8846U, 0x7fU}, {0x86b6U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0x1302), hi = byte(0x1303), active = byte(0x1300), mode = byte(0x1301);
    const auto workers_lo = byte(0x12dc), workers_hi = byte(0x12dd);
    if (!lo || !hi || !active || !mode || (*active && *mode < 3) || !workers_lo || !workers_hi
        || (static_cast<unsigned>(*workers_lo) | (static_cast<unsigned>(*workers_hi) << 8U)) < 7
        || byte(0x86b4) != 1 || byte(0x86b5) != 0 || byte(0xda22) != 0xcc || byte(0xda23) != 0x12)
        return out;
    const auto project = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    if (!project || (project - 1U) % 0x1cU || (project - 1U) / 0x1cU >= 23) return out;
    const unsigned record = 0x281bU + project;
    const auto rate = byte(record + 0x18U), fraction = byte(record + 0x19U);
    if (byte(record) != 0 || byte(record + 6U) != 99 || !rate || !fraction) return out;
    const unsigned sum = static_cast<unsigned>(*rate) + *fraction;
    if (sum <= 255) return out;
    out.effects = {"millennium-kind-zero-carry-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, record + 0x19U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, static_cast<std::uint8_t>(sum)},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, record + 6U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 100},
        {3, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1306},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 100}}};
    out.generation = generation; out.segment = cs; out.project = project;
    out.next_instruction = 0x88a5; out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosKindZeroProbe {
    bool accepted = false;
    std::uint16_t next_instruction = 0, target = 0, slot = 0, source = 0;
};

// $8970 selects $8be6. $8999 searches the eight base slots via $894a.
// The separate $8b09 allocation and subsequent copy remain pending.
[[nodiscard]] inline MillenniumDosKindZeroProbe probe_millennium_dos_kind_zero_production(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchCompletion& request) {
    MillenniumDosKindZeroProbe out;
    if (!request.accepted || !request.generation || !request.segment || !request.project
        || (request.project - 1U) % 0x1cU || (request.project - 1U) / 0x1cU >= 23
        || request.next_instruction != 0x88a5 || request.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = request.segment;
    for (const auto& [start, count] : {std::pair{0x88a5U, 0x20U}, {0x891cU, 4U}, {0x8970U, 6U},
             {0x8999U, 0x0dU}, {0x894aU, 0x26U}, {0x4241U, 0x14U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (word(cs, 0x1302) != request.project || byte(cs, 0x1306) != 100
        || byte(cs, 0x281bU + request.project) != 0 || byte(cs, 0x2821U + request.project) != 100
        || word(cs, 0xda22) != 0x12cc || word(cs, 0x891c) != 0x8970) return out;
    const auto counter = word(cs, 0x40ed), table = word(cs, 0x1046), table_seg = word(cs, 0x1048);
    if (!counter || !table || !table_seg || !*table_seg) return out;
    const auto lookup = word(*table_seg, static_cast<std::uint16_t>(*table + (*counter & 0x3ffU)));
    if (!lookup) return out;
    out.source = 0x8be6;
    for (unsigned i = 0; i < 8; ++i) {
        const auto slot = static_cast<std::uint16_t>(0x12ccU + 0x88U + ((*lookup + 4U * i) & 0x1cU));
        const auto occupied = word(cs, slot);
        if (!occupied) return {};
        if (!*occupied) {
            out.slot = slot; out.next_instruction = 0x89a4; out.target = 0x8b09;
            out.accepted = true; return out;
        }
    }
    out.next_instruction = 0x89a0; out.accepted = true; return out;
}

} // namespace eon

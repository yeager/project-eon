#pragma once

#include "engine/millennium_dos_research_completion.hpp"

namespace eon {

// The second event reaches $88a5 after the independent progress byte
// carries from 99 to 100. Kind one dispatches through $8976 to $8999.
[[nodiscard]] inline MillenniumDosResearchCompletion plan_millennium_dos_kind_one_production(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs) {
    MillenniumDosResearchCompletion out;
    out.error = "Kind-one production requires an owned second-event carry";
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
    if (byte(record) != 1 || byte(record + 6U) != 99 || !rate || !fraction) return out;
    const unsigned sum = static_cast<unsigned>(*rate) + *fraction;
    if (sum <= 255) return out;
    out.effects = {"millennium-kind-one-carry-" + std::to_string(generation) + "-"
        + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, record + 0x19U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, static_cast<std::uint8_t>(sum)},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, record + 6U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 100},
        {3, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1306},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 100}}};
    out.generation = generation; out.segment = cs; out.project = project;
    out.next_instruction = 0x88a5; out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosKindOneAllocation {
    bool accepted = false;
    std::string error;
    std::uint16_t next_instruction = 0, target = 0, slot = 0, source = 0;
    std::uint16_t segment = 0, project = 0;
    std::uint64_t generation = 0;
    std::uint64_t memory_revision = 0;
};

// $8976 selects the kind-one template. $894a searches eight slots using
// the owned $4241 lookup. Stop before $8b09 changes the object pool.
[[nodiscard]] inline MillenniumDosKindOneAllocation probe_millennium_dos_kind_one_allocation(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchCompletion& request) {
    MillenniumDosKindOneAllocation out;
    out.error = "Kind-one allocation requires the owned dispatch and slot table";
    if (!request.accepted || !request.generation || !request.segment || !request.project
        || (request.project - 1U) % 0x1cU || (request.project - 1U) / 0x1cU >= 23
        || request.next_instruction != 0x88a5 || request.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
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
    for (const auto& [start, count] : {std::pair{0x88a5U, 0x20U}, {0x891cU, 4U}, {0x8976U, 5U},
             {0x8999U, 0x0dU}, {0x894aU, 0x26U}, {0x4241U, 0x14U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (word(cs, 0x1302) != request.project || byte(cs, 0x1306) != 100
        || byte(cs, 0x281bU + request.project) != 1 || byte(cs, 0x281bU + request.project + 6U) != 100
        || word(cs, 0xda22) != 0x12cc || word(cs, 0x891e) != 0x8976) return out;
    const auto counter = word(cs, 0x40ed), table = word(cs, 0x1046), table_seg = word(cs, 0x1048);
    if (!counter || !table || !table_seg || !*table_seg) return out;
    const auto lookup = word(*table_seg, static_cast<std::uint16_t>(*table + (*counter & 0x3ffU)));
    if (!lookup) return out;
    out.source = 0x8c02;
    out.segment = request.segment; out.project = request.project; out.generation = request.generation;
    out.memory_revision = memory.revision();
    for (unsigned i = 0; i < 8; ++i) {
        const auto slot = static_cast<std::uint16_t>(0x12ccU + 0x88U + ((*lookup + 4U * i) & 0x1cU));
        const auto occupied = word(cs, slot);
        if (!occupied) return out;
        if (!*occupied) {
            out.slot = slot; out.next_instruction = 0x89a4; out.target = 0x8b09;
            out.accepted = true; out.error.clear(); return out;
        }
    }
    out.next_instruction = 0x89a0; out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosKindOneAllocated {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t slot = 0, pool_segment = 0, destination = 0, source = 0;
    std::uint16_t next_instruction = 0;
    std::uint16_t segment = 0, project = 0;
    std::uint64_t generation = 0, memory_revision = 0;
};

// $8b09 finds a free bitmap bit and returns ES:DI. Admit the first four
// bitmap bytes only. The copy and initialization at $89a9 remain separate.
[[nodiscard]] inline MillenniumDosKindOneAllocated allocate_millennium_dos_kind_one_object(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchCompletion& request, const MillenniumDosKindOneAllocation& call) {
    MillenniumDosKindOneAllocated out;
    out.error = "Kind-one allocation requires the owned $8b09 call and bitmap";
    const auto probe = probe_millennium_dos_kind_one_allocation(game, memory, request);
    if (!call.accepted || !probe.accepted || call.next_instruction != 0x89a4 || call.target != 0x8b09
        || call.slot != probe.slot || call.source != 0x8c02 || probe.target != call.target
        || call.segment != request.segment || call.project != request.project || call.generation != request.generation
        || call.memory_revision != memory.revision()) return out;
    const auto cs = request.segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x51U; ++i)
        if (byte(0x8b09U + i) != game[0x8a09U + i]) return out;
    const auto count = word(0xda27), pool = word(0x0112), segment = word(0x0114);
    if (!count || *count >= 32 || !pool || !segment || !*segment) return out;
    std::array<std::uint8_t, 4> bits{};
    unsigned used = 0, free = 32;
    for (unsigned i = 0; i < bits.size(); ++i) {
        const auto value = byte(0x93bbU + i);
        if (!value) return out;
        bits[i] = *value; used += static_cast<unsigned>(std::popcount(static_cast<unsigned>(*value)));
        for (unsigned b = 0; b < 8 && free == 32; ++b)
            if (!(*value & (0x80U >> b))) free = i * 8U + b;
    }
    if (used != *count || free >= 32 || static_cast<unsigned>(*pool) + free * 0x50U + 0x4fU > 0xffffU)
        return out;
    out.effects = {"millennium-kind-one-allocation-" + std::to_string(request.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x93bbU + free / 8U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint8_t>(bits[free / 8U] | (0x80U >> (free % 8U)))},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda27},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(*count + 1U)}}};
    out.slot = call.slot; out.source = call.source; out.pool_segment = *segment;
    out.destination = static_cast<std::uint16_t>(*pool + free * 0x50U);
    out.segment = cs; out.project = request.project; out.generation = request.generation;
    out.memory_revision = memory.revision() + 1U;
    out.next_instruction = 0x89a4; out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosKindOneInitialized {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0;
    std::uint16_t segment = 0, project = 0, slot = 0, destination = 0, pool_segment = 0;
    std::uint64_t generation = 0, memory_revision = 0;
};

// $89a9 stores the new pointer and calls $8cb8 to number the template.
// The template is then copied and the remainder of the 80-byte object cleared.
[[nodiscard]] inline MillenniumDosKindOneInitialized initialize_millennium_dos_kind_one_object(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchCompletion& request, const MillenniumDosKindOneAllocated& allocated) {
    MillenniumDosKindOneInitialized out;
    out.error = "Kind-one initialization requires the owned allocation and template";
    if (!request.accepted || !allocated.accepted || !request.generation || !request.segment
        || allocated.generation != request.generation || allocated.segment != request.segment
        || allocated.project != request.project || allocated.memory_revision != memory.revision()
        || allocated.next_instruction != 0x89a4 || allocated.source != 0x8c02 || !allocated.pool_segment
        || request.next_instruction != 0x88a5 || request.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = request.segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x89a1U, 0x50U}, {0x8caaU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (word(cs, allocated.slot) != 0 || !word(cs, allocated.slot + 2U)
        || word(cs, 0xda20) != 0x12cc || word(cs, 0x0114) != allocated.pool_segment
        || byte(cs, 0x281bU + request.project) != 1 || word(cs, 0x1302) != request.project) return out;
    const auto pool = word(cs, 0x0112);
    if (!pool || allocated.destination < *pool || (allocated.destination - *pool) % 0x50U
        || (allocated.destination - *pool) / 0x50U >= 32) return out;
    const unsigned index = (allocated.destination - *pool) / 0x50U;
    const auto bitmap = byte(cs, 0x93bbU + index / 8U), counter = byte(cs, 0xda0c);
    const auto category = byte(cs, 0x12ce), attribute = byte(cs, 0x12d5);
    if (!bitmap || !(*bitmap & (0x80U >> (index % 8U))) || !counter || *counter >= 100
        || !category || !attribute) return out;
    // Reject overlapping physical ranges, including conventional-memory wrap.
    const auto range = [](std::uint16_t seg, unsigned off, unsigned size) {
        return std::pair{static_cast<unsigned>(seg) * 16U + off, size};
    };
    const std::array ranges{range(cs, allocated.slot, 4), range(cs, 0x8c02, 0x1a),
        range(cs, 0xda0c, 1), range(cs, 0x89a1, 0x50), range(cs, 0x8caa, 0x3f),
        range(cs, 0x88c5, 0x46), range(cs, 0x12cc, 0x0a), range(cs, 0x1302, 5),
        range(cs, 0x281bU + request.project, 0x1c), range(cs, 0xda22, 2),
        range(cs, 0xdb19, 3), range(cs, 0xda29, 1),
        range(allocated.pool_segment, allocated.destination, 0x50)};
    for (unsigned i = 0; i < ranges.size(); ++i) {
        if (ranges[i].first + ranges[i].second > 0x100000U) return out;
        for (unsigned j = 0; j < i; ++j)
            if (ranges[i].first < ranges[j].first + ranges[j].second
                && ranges[j].first < ranges[i].first + ranges[i].second) return out;
    }
    std::array<std::uint8_t, 0x50> object{};
    for (unsigned i = 0; i < object.size(); ++i) {
        if (!byte(allocated.pool_segment, static_cast<unsigned>(allocated.destination) + i)) return out;
        if (i >= 0x1aU) continue;
        const auto v = byte(cs, 0x8c02U + i);
        if (!v || (i != 5 && i != 6 && *v != game[0x8b02U + i])) return out;
        object[i] = *v;
    }
    if (object[0] != 2) return out;
    const auto number = static_cast<std::uint8_t>((*counter + 1U) % 100U);
    object[5] = static_cast<std::uint8_t>('0' + number / 10U);
    object[6] = static_cast<std::uint8_t>('0' + number % 10U);
    object[0x0e] = *category; object[0x18] = *attribute; object[0x1a] = 2;
    out.effects = {"millennium-kind-one-initialize-" + std::to_string(request.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width, NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(cs, allocated.slot, W::word, allocated.destination); put(cs, allocated.slot + 2U, W::word, 2);
    put(cs, 0xda0c, W::byte, number); put(cs, 0x8c07, W::byte, object[5]); put(cs, 0x8c08, W::byte, object[6]);
    for (unsigned i = 0; i < object.size(); ++i) put(allocated.pool_segment, allocated.destination + i, W::byte, object[i]);
    out.next_instruction = 0x89f0; out.segment = cs; out.project = request.project;
    out.slot = allocated.slot; out.destination = allocated.destination; out.pool_segment = allocated.pool_segment;
    out.generation = request.generation; out.memory_revision = memory.revision() + 1U;
    out.accepted = true; out.error.clear(); return out;
}

// $89f0 returns with AL zero to $88c5. The caller marks kind one in
// the completion bitmap, counts its bits and requests $bcf4.
[[nodiscard]] inline MillenniumDosResearchCompletion finish_millennium_dos_kind_one_initialization(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchCompletion& request, const MillenniumDosKindOneInitialized& initialized) {
    MillenniumDosResearchCompletion out;
    out.error = "Kind-one completion requires the owned initialized object";
    if (!request.accepted || !initialized.accepted || !request.generation || !request.segment
        || initialized.generation != request.generation || initialized.segment != request.segment
        || initialized.project != request.project || initialized.memory_revision != memory.revision()
        || initialized.next_instruction != 0x89f0 || request.next_instruction != 0x88a5 || request.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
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
    for (unsigned i = 0; i < 0x46U; ++i)
        if (byte(cs, 0x88c5U + i) != game[0x87c5U + i]) return out;
    if (word(cs, 0x1302) != request.project || byte(cs, 0x1306) != 100
        || byte(cs, 0x281bU + request.project) != 1 || word(cs, initialized.slot) != initialized.destination
        || word(cs, initialized.slot + 2U) != 2 || byte(initialized.pool_segment, initialized.destination) != 2
        || !byte(cs, 0xda29)) return out;
    const auto a = byte(cs, 0xdb19), b = byte(cs, 0xdb1a), c = byte(cs, 0xdb1b);
    if (!a || !b || !c) return out;
    const auto flags = static_cast<std::uint8_t>(*a | 0x02U);
    const auto count = static_cast<std::uint8_t>(std::popcount(static_cast<unsigned>(flags))
        + std::popcount(static_cast<unsigned>(*b)) + std::popcount(static_cast<unsigned>(*c)));
    out.effects = {"millennium-kind-one-completion-" + std::to_string(request.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xdb19},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, flags},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda29},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, count}}};
    out.generation = request.generation; out.segment = cs; out.project = request.project;
    out.next_instruction = 0x890b; out.next_target = 0xbcf4;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

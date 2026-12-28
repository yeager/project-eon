#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <array>
#include <bit>
#include <optional>
#include <span>

namespace eon {

struct MillenniumDosResearchCompletion {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint64_t generation = 0;
    std::uint16_t segment = 0, project = 0, next_instruction = 0, next_target = 0;
};

// Issued by the caller only after servicing the actual $bcf4 request.
struct MillenniumDosResearchSoundReturn {
    std::uint64_t generation = 0;
    std::uint16_t segment = 0, project = 0, return_instruction = 0;
    bool eon_owned = false, original_execution_observed = false;
};

struct MillenniumDosResearchSoundDispatch {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    MillenniumDosResearchSoundReturn returned;
};

// $bcf4 queues an event's sound. It does not start a SIBM sample
// here. $bd45 resolves the item through the owned table; $bcc5 shifts the
// seven existing queue entries before $bd38 writes the new entry.
[[nodiscard]] inline MillenniumDosResearchSoundDispatch return_millennium_dos_research_completion_sound(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchCompletion& request) {
    MillenniumDosResearchSoundDispatch out;
    out.error = "Research sound requires the owned event queue and item table";
    const bool second = request.next_instruction == 0x890b;
    if (!request.accepted || !request.generation || !request.segment || !request.project
        || request.project > 256 || (!second && request.next_instruction != 0x8823) || request.next_target != 0xbcf4
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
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
    for (const auto& [start, count] : {std::pair{0xbcadU, second ? 4U : 2U}, {0xbcc5U, 0x2fU},
             {0xbcf4U, 0x38U}, {0xbd2cU, 0x31U}, {0xbd5dU, second ? 0x18U : 0U},
             {0xbce0U, 0x14U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (word(cs, second ? 0x1302 : 0x12fa) != request.project
        || word(cs, second ? 0xbcaf : 0xbcad) != (second ? 0xbd5d : 0xbd45)
        || word(cs, 0xbd26 + 1U) != 0xbd2c) return out;
    const auto item = word(cs, 0x281bU + request.project + 2U), table = word(cs, 0x0116);
    const auto cursor = byte(cs, 0xdad7);
    if (!item || *item > 0x7fffU || !table || !*table || !cursor || *cursor > 7 || !byte(cs, 0xda41))
        return out;
    const auto pointer = word(*table, static_cast<unsigned>(*item) * 2U);
    if (!pointer) return out;
    std::array<std::uint8_t, 0x2a> queue{};
    for (unsigned i = 0; i < queue.size(); ++i) {
        const auto v = byte(cs, 0xda6fU + i);
        if (!v) return out;
        queue[i] = *v;
    }
    out.effects = {"millennium-research-sound-queue-" + std::to_string(request.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0xda41, W::byte, 1);
    if (*cursor < 7) put(0xdad7, W::byte, static_cast<std::uint8_t>(*cursor + 1U));
    for (unsigned i = 0; i < queue.size(); ++i) put(0xda75U + i, W::byte, queue[i]);
    // $bce9 loads the bank word, $bcec copies it to BX, and $bcee
    // restores AX=2. $bd38/$bd3a/$bd3d store AX/BX/CX in the queue.
    put(0xda46, W::word, 2); put(0xda48, W::word, *pointer); put(0xda4a, W::word, second ? 0x151 : 0x150);
    out.returned = {request.generation, cs, request.project, request.next_instruction, true, false};
    out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosResearchTimerEntry {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t saved_da20 = 0, next_instruction = 0;
};

// At selector-one's $7b75 return boundary, $6bc2 is a no-op when
// $da09 is clear, or has completed the owned sprite restore (phase 4).
// $86d0 sets the unit step, clears the total,
// saves $da20 and calls $87d4. Other display branches remain separate.
[[nodiscard]] inline MillenniumDosResearchTimerEntry begin_millennium_dos_research_timer(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosResearchTimerEntry out;
    out.error = "Research timer requires the owned inactive selector-one dispatch";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.status_update_dispatch
        || !sequence.status_update_selector_one || sequence.next_instruction != 0x7b75
        || sequence.next_target != 0x6bc2 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = sequence.game_segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0x7b75U, 10U}, {0x6bc2U, 8U}, {0x86d0U, 0x15U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0xda20), hi = byte(0xda21);
    if ((sequence.status_sprite_restore_phase != 0 && sequence.status_sprite_restore_phase != 4)
        || byte(0xda09) != (sequence.status_sprite_restore_phase == 4 ? 1 : 0) || !lo || !hi) return out;
    out.saved_da20 = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    out.effects = {"millennium-research-timer-entry-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x86b4},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 1},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda35},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0}}};
    out.next_instruction = 0x87d4; out.accepted = true; out.error.clear(); return out;
}

// Ordinary $87d4 step, ending before the distinct $8846 event. The
// completion sound branch is left to plan_millennium_dos_research_completion.
[[nodiscard]] inline MillenniumDosResearchCompletion advance_millennium_dos_research_clock_first(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs) {
    MillenniumDosResearchCompletion out;
    out.error = "Research clock requires the owned first event and unit time step";
    if (!generation || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x87d4U, 0x4fU}, {0x86b6U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0x12fa), hi = byte(0x12fb);
    if (!lo || !hi || byte(0x86b4) != 1 || byte(0x86b5) != 0)
        return out;
    const auto project = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    // $87d4 uses the word offset into the 23 records at $281c.
    // Zero denotes no project. Reject offsets outside this source table.
    if (project && ((project - 1U) % 0x1cU || (project - 1U) / 0x1cU >= 23)) return out;
    out.effects = {"millennium-research-clock-first-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0xda22, W::word, 0x12cc); put(0xda20, W::word, 0x12cc);
    if (project) {
        const unsigned record = 0x281bU + project;
        const auto progress = byte(record + 7U);
        if (!progress) return out;
        if (*progress) {
            const auto flags = byte(record + 1U), fraction = byte(record + 0x19U);
            if (!flags || !fraction) return out;
            const auto rate = (*flags & 0x40U) ? std::optional<std::uint8_t>{0} : byte(record + 0x18U);
            if (!rate) return out;
            const unsigned sum = static_cast<unsigned>(*rate) + *fraction;
            put(record + 0x19U, W::byte, static_cast<std::uint8_t>(sum));
            if (sum > 255U && *progress < 100) {
                if (*progress == 99) return out; // $8820 must service sound first.
                const auto next = static_cast<std::uint8_t>(*progress + 1U);
                put(record + 7U, W::byte, next); put(0x12ff, W::byte, next);
            }
        }
    }
    out.generation = generation; out.segment = cs; out.project = project;
    out.next_instruction = 0x8846; out.accepted = true; out.error.clear(); return out;
}

// $8846 returns immediately for an absent or suspended second event.
// At $8875 insufficient workers instead suspend the event with word $0701.
[[nodiscard]] inline MillenniumDosResearchCompletion finish_millennium_dos_research_empty_second(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs) {
    MillenniumDosResearchCompletion out;
    out.error = "Research return requires an absent second event";
    if (!generation || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (unsigned i = 0; i < 0x7fU; ++i)
        if (byte(static_cast<std::uint16_t>(0x8846U + i)) != game[0x8746U + i]) return out;
    if (byte(0x86b4) != 1 || byte(0x86b5) != 0
        || byte(0xda22) != 0xcc || byte(0xda23) != 0x12) return out;
    const auto lo = byte(0x1302), hi = byte(0x1303);
    if (!lo || !hi) return out;
    const unsigned project = *lo | (static_cast<unsigned>(*hi) << 8U);
    if (project) {
        if ((project - 1U) % 0x1cU || (project - 1U) / 0x1cU >= 23) return out;
        const auto active = byte(0x1300), mode = byte(0x1301);
        if (!active || !mode) return out;
        if (!*active || *mode >= 3) {
            const auto workers_lo = byte(0x12dc), workers_hi = byte(0x12dd);
            if (!workers_lo || !workers_hi
                || (*workers_lo | (static_cast<unsigned>(*workers_hi) << 8U)) >= 7U) return out;
            out.effects = {"millennium-research-second-suspended-" + std::to_string(generation)
                + "-" + std::to_string(memory.revision()), true, {{
                    1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1300},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x0701}}};
        }
    }
    out.generation = generation; out.segment = cs; out.next_instruction = 0x86e2;
    out.accepted = true; out.error.clear(); return out;
}

// $87d4 processes the first base's Research selection at $12fa. Stop before the
// completion sound at $8820. The caller must service that sound separately.
[[nodiscard]] inline MillenniumDosResearchCompletion plan_millennium_dos_research_completion(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t segment) {
    MillenniumDosResearchCompletion out;
    out.error = "Research completion requires the owned first-base project and clock step";
    if (!generation || !segment || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x87d4U, 0x4fU}, {0x86b6U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto project = word(0x12fa);
    if (!project || !*project || *project > 256 || word(0x86b4) != 1) return out;
    const unsigned record = 0x281bU + *project;
    const auto kind = byte(record), flags = byte(record + 1U), progress = byte(record + 7U);
    const auto rate = byte(record + 0x18U), fraction = byte(record + 0x19U);
    if (!kind || !flags || !progress || *progress != 99 || !rate || !fraction) return out;
    const unsigned sum = ((*flags & 0x40U) ? 0U : *rate) + *fraction;
    if (sum <= 255U) return out;
    out.effects = {"millennium-research-completion-prefix-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, segment, 0xda22},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x12cc},
        {2, {NativeRuntimeAddressSpace::dos_segmented, segment, 0xda20},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x12cc},
        {3, {NativeRuntimeAddressSpace::dos_segmented, segment, record + 0x19U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint8_t>(sum)}}};
    out.generation = generation; out.segment = segment; out.project = *project;
    out.next_instruction = 0x8823; out.next_target = 0xbcf4;
    out.accepted = true; out.error.clear(); return out;
}

// Resume after the caller has serviced $bcf4 and returned to $8823.
[[nodiscard]] inline MillenniumDosResearchCompletion finish_millennium_dos_research_completion(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchCompletion& request, const MillenniumDosResearchSoundReturn& sound_return,
    const bool scaled_clock_completion = false) {
    MillenniumDosResearchCompletion out;
    out.error = "Research completion requires the completed sound and owned project state";
    if (!request.accepted || !request.generation || !request.segment
        || request.next_instruction != 0x8823 || request.next_target != 0xbcf4
        || !request.project || request.project > 256 || !sound_return.eon_owned
        || sound_return.original_execution_observed || sound_return.generation != request.generation
        || sound_return.segment != request.segment || sound_return.project != request.project
        || sound_return.return_instruction != 0x8823 || game.size() != 54391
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
    for (const auto& [start, count] : {std::pair{0x8823U, 0x43U}, {0x88a5U, 0x69U},
             {0x891cU, 12U}, {0x89f1U, 0x35U}, {0x8a49U, 0x43U}, {0x8b09U, 0x4bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const unsigned record = 0x281bU + request.project;
    const auto item = word(cs, record + 2U);
    const bool increment_item_count = item && static_cast<std::uint8_t>(static_cast<std::uint8_t>(*item) - 8U) < 0x26U;
    const auto kind = byte(cs, record), flags = byte(cs, record + 1U);
    const bool increment_group_count = kind && static_cast<std::uint8_t>(*kind - 7U) < 9U;
    const auto progress = byte(cs, record + 7U);
    const auto rate = byte(cs, record + 0x18U);
    // The 24-unit clock can cross 100 from below 99. Its caller has
    // already proved the carry and updated the fractional byte.
    const bool reaches_completion = progress && (scaled_clock_completion
        ? rate && flags && !(*flags & 0x40U) && *progress < 100
            && static_cast<unsigned>(*progress) + (static_cast<unsigned>(*rate) * 24U + 255U) / 256U >= 100U
        : *progress == 99);
    if (word(cs, 0x12fa) != request.project || word(cs, 0xda22) != 0x12cc
        || !kind || !flags || (*flags & 0x40U) || !item
        || !reaches_completion || (increment_item_count && !word(cs, 0xdb08))
        || (!increment_item_count && increment_group_count && !word(cs, 0x280a))) return out;
    out.effects = {"millennium-research-completed-" + std::to_string(request.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    if (increment_item_count) put(0xdb08, W::word, static_cast<std::uint16_t>(*word(cs, 0xdb08) + 1U));
    else if (increment_group_count) put(0x280a, W::word, static_cast<std::uint16_t>(*word(cs, 0x280a) + 1U));
    put(record + 7U, W::byte, 100); put(0x12ff, W::byte, 100);
    out.generation = request.generation; out.segment = cs; out.project = request.project;
    out.next_instruction = 0x8846; out.accepted = true; out.error.clear(); return out;
}

// $8846 advances the distinct second event. Its type-five completion
// dispatch is the path to $89f1; the first event does not allocate an object.
[[nodiscard]] inline MillenniumDosResearchCompletion plan_millennium_dos_research_secondary_output(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs) {
    MillenniumDosResearchCompletion out;
    out.error = "Research output requires the owned second event at completion";
    if (!generation || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (unsigned i = 0; i < 0x7fU; ++i)
        if (byte(0x8846U + i) != game[0x8746U + i]) return out;
    for (unsigned i = 0; i < 0x11U; ++i)
        if (byte(0x86b6U + i) != game[0x85b6U + i]) return out;
    const auto lo = byte(0x1302), hi = byte(0x1303), active = byte(0x1300), mode = byte(0x1301);
    const auto base_lo = byte(0x12dc), base_hi = byte(0x12dd);
    if (!lo || !hi || !active || !mode || (*active && *mode < 3) || !base_lo || !base_hi
        || (static_cast<unsigned>(*base_lo) | (static_cast<unsigned>(*base_hi) << 8U)) < 7U
        || (!*lo && !*hi) || *hi > 1
        || (*hi == 1 && *lo != 0) || byte(0x86b4) != 1 || byte(0x86b5) != 0
        || byte(0xda22) != 0xcc || byte(0xda23) != 0x12) return out;
    const auto project = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const unsigned record = 0x281bU + project;
    const auto progress = byte(record + 6U), rate = byte(record + 0x18U), fraction = byte(record + 0x19U);
    if (!progress || *progress != 99 || !rate || !fraction || byte(record) != 5) return out;
    const unsigned sum = static_cast<unsigned>(*rate) + *fraction;
    if (sum <= 255U) return out;
    out.effects = {"millennium-research-secondary-prefix-" + std::to_string(generation)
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

[[nodiscard]] inline MillenniumDosResearchCompletion finish_millennium_dos_research_secondary_output(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchCompletion& request) {
    MillenniumDosResearchCompletion out;
    out.error = "Research output requires the completed second event and owned allocation state";
    if (!request.accepted || !request.generation || !request.segment || !request.project
        || request.project > 256 || request.next_instruction != 0x88a5 || request.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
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
    for (const auto& [start, count] : {std::pair{0x88a5U, 0x69U}, {0x891cU, 12U},
             {0x89f1U, 0x35U}, {0x8a49U, 0x43U}, {0x8b09U, 0x4bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const unsigned record = 0x281bU + request.project;
    const auto category = word(cs, 0x12ce), output_id = word(cs, 0xdb00), output_state = word(cs, 0xdb02);
    const auto pool = word(cs, 0x0112), pool_segment = word(cs, 0x0114), allocated = word(cs, 0xda27);
    const auto fraction = byte(cs, record + 0x19U);
    const auto output_flags = byte(cs, 0xdb19), output_flags_1 = byte(cs, 0xdb1a), output_flags_2 = byte(cs, 0xdb1b);
    if (word(cs, 0x1302) != request.project || word(cs, 0xda22) != 0x12cc || byte(cs, record) != 5
        || byte(cs, record + 6U) != 100 || byte(cs, 0x1306) != 100 || !fraction
        || word(cs, 0x8926) != 0x89f1 || !output_flags || !output_flags_1 || !output_flags_2
        || !category || *category < 8 || *category >= 0x40 || !output_id
        || (*output_id != 0 && (*output_id < 8 || *output_id >= 0x40))
        || !output_state || (*output_id == 0 && (*output_state != 0 || *category != 0x11 || !byte(cs, 0xdad0)))
        || !pool || !pool_segment || !*pool_segment
        || !allocated || *allocated >= 32) return out;
    const unsigned counter = 0xdb1cU + *category - 8U;
    const auto count = byte(cs, counter);
    if (!count || *count >= 8) return out;
    std::array<std::uint8_t, 4> bitmap{};
    unsigned used = 0, slot = 32;
    for (unsigned i = 0; i < bitmap.size(); ++i) {
        const auto value = byte(cs, 0x93bbU + i);
        if (!value) return out;
        bitmap[i] = *value; used += static_cast<unsigned>(std::popcount(static_cast<unsigned>(*value)));
        for (unsigned bit = 0; bit < 8 && slot == 32; ++bit)
            if (!(*value & (0x80U >> bit))) slot = i * 8U + bit;
    }
    if (used != *allocated || slot >= 32 || static_cast<unsigned>(*pool) + 32U * 0x50U > 0x10000U) return out;
    const auto address = static_cast<std::uint16_t>(*pool + slot * 0x50U);
    std::array<std::uint8_t, 0x50> object{};
    for (unsigned i = 0; i < object.size(); ++i) {
        if (!byte(*pool_segment, static_cast<unsigned>(address) + i)) return out;
        if (i < 0x1aU) {
            const auto v = byte(cs, 0x8c56U + i);
            if (!v || *v != game[0x8b56U + i]) return out;
            object[i] = *v;
        }
    }
    object[2] = static_cast<std::uint8_t>(*output_id >> 8U);
    object[3] = static_cast<std::uint8_t>(*output_id);
    object[0x0e] = static_cast<std::uint8_t>(*category);
    object[0x1a] = 6;
    object[0x18] = static_cast<std::uint8_t>(*output_state);
    object[0x4b] = static_cast<std::uint8_t>(*output_state >> 8U);
    out.effects = {"millennium-research-object-output-" + std::to_string(request.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(cs, counter, W::byte, static_cast<std::uint8_t>(*count + 1U));
    put(cs, 0x93bbU + slot / 8U, W::byte, static_cast<std::uint8_t>(bitmap[slot / 8U] | (0x80U >> (slot % 8U))));
    put(cs, 0xda27, W::word, static_cast<std::uint16_t>(*allocated + 1U));
    // $8a18 subtracts eight in AX before adding $dad8. An unassigned
    // new-game destination is zero, so the 16-bit address wraps to $dad0.
    const auto busy_address = static_cast<std::uint16_t>(0xdad8U + *output_id - 8U);
    put(cs, busy_address, W::byte, 1);
    // $8a6e copies 26 bytes and clears 38. The remaining bytes in the
    // 80-byte slot are preserved, except the explicit $8a13 store at $4b.
    for (unsigned i = 0; i < 0x40U; ++i) put(*pool_segment, address + i, W::byte, object[i]);
    put(*pool_segment, address + 0x4bU, W::byte, object[0x4b]);
    // $88cd–$88e3 rotates $80 left by kind+1. Kind five sets $20.
    const auto flags0 = static_cast<std::uint8_t>(*output_flags | 0x20U);
    put(cs, 0xdb19, W::byte, flags0);
    put(cs, 0xda29, W::byte, static_cast<std::uint8_t>(
        std::popcount(static_cast<unsigned>(flags0)) + std::popcount(static_cast<unsigned>(*output_flags_1))
        + std::popcount(static_cast<unsigned>(*output_flags_2))));
    out.generation = request.generation; out.segment = cs; out.project = request.project;
    out.next_instruction = 0x890b; out.next_target = 0xbcf4;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

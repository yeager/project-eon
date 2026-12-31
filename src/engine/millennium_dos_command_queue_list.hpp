#pragma once

#include "engine/millennium_dos_command_queue_entry.hpp"
#include "engine/millennium_dos_research_presentation.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_f4_ega_screen_restore.hpp"
#include "engine/millennium_dos_research_secondary_services.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"
#include "engine/millennium_dos_mcga_map_screen.hpp"

namespace eon {

// $7178 prints each pool record's name. Only a name consisting of a
// $7bd bank reference and terminator is admitted for localized presentation.
struct MillenniumDosCommandQueueRow {
    std::uint16_t record = 0, name = 0, bank_index = 0, bank_offset = 0, bank_size = 0;
    std::uint16_t position = 0;
    std::uint8_t colour = 0;
    std::uint8_t literal_name_size = 0;
};

struct MillenniumDosCommandQueueList {
    std::uint64_t generation = 0;
    std::uint16_t cs = 0, pool = 0, bank = 0;
    std::vector<MillenniumDosCommandQueueRow> rows;
};

namespace detail {
[[nodiscard]] inline bool command_queue_code(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t cs) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    for (const auto& [start, count] : {std::pair{0x6fddU, 0x43U}, {0x7178U, 0x52U},
             {0x7041U, 0xe9U}, {0x712aU, 0x4eU}, {0x05e9U, 0x29U}, {0x07bdU, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return false;
    return true;
}

[[nodiscard]] inline std::optional<std::uint16_t> command_word(const NativeRuntimeMemory& memory,
    std::uint16_t seg, unsigned at) {
    if (at >= 0xffffU) return std::nullopt;
    const auto lo = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    const auto hi = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at + 1U));
    if (!lo || !hi) return std::nullopt;
    return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
}
} // namespace detail

[[nodiscard]] inline std::optional<MillenniumDosCommandQueueList>
plan_millennium_dos_command_queue_list(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, bool resumed = false) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x6faa
        || (resumed ? (prior.next_instruction != 0x7041 || prior.next_target != 0x09fa)
            : (prior.next_instruction != 0x7020 || prior.next_target != 0x7178))
        || prior.remaining || prior.stream_call_depth
        || !detail::command_queue_code(game, memory, prior.game_segment)
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return std::nullopt;
    const auto cs = prior.game_segment;
    const auto count = detail::command_word(memory, cs, 0xda27);
    const auto base = detail::command_word(memory, cs, 0x112);
    const auto pool = detail::command_word(memory, cs, 0x114);
    const auto data = detail::command_word(memory, cs, 0x116);
    const auto selected = memory.read_dos_owned_byte(cs, 0x6e93);
    if (!count || !*count || *count > 32 || base != 4 || !pool || !*pool || !data || !*data
        || memory.read_dos_owned_byte(cs, 0x6e95) != *count
        || !selected || (resumed ? (*selected != 0xff && *selected != 1 && *selected >= *count) : *selected != 1)
        || (resumed && memory.read_dos_owned_byte(cs, 0xda1e) != 8)
        || memory.read_dos_owned_byte(cs, 0x6e94) != 1) return std::nullopt;
    MillenniumDosCommandQueueList out{prior.generation, cs, *pool, *data, {}};
    for (unsigned i = 0; i < *count; ++i) {
        const auto record = detail::command_word(memory, cs, 0x6e99U + 2U * i);
        if (!record || *record < 4 || (*record - 4U) % 0x50U || (*record - 4U) / 0x50U >= 32)
            return std::nullopt;
        const auto byte = [&](unsigned at) {
            return at <= 0xffffU ? memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(at))
                : std::optional<std::uint8_t>{};
        };
        const auto type = byte(*record), op = byte(*record + 1U);
        const auto hi = byte(*record + 2U), lo = byte(*record + 3U), end = byte(*record + 4U);
        const auto mode = byte(*record + 0x1aU);
        if (!type || !*type || !op || !hi || !lo || !end || !mode) return std::nullopt;
        // Type-one objects can carry a player-generated identifier directly
        // in the record. It is data, and is drawn from the owned record.
        if (*op>=0x20 && *op<0x80 && *type==1) {
            unsigned size=0;
            while (size<24) {
                const auto ch=byte(*record+1U+size);
                if (!ch) return std::nullopt;
                if (!*ch) break;
                if (*ch<0x20 || *ch>=0x80) return std::nullopt;
                ++size;
            }
            if (!size || size==24) return std::nullopt;
            const unsigned n=i<12 ? i : i-12;
            const unsigned row=i<12 ? 9U+n : 8U+n%13U;
            const unsigned col=i<12 ? 2U : 14U+12U*(n/13U);
            out.rows.push_back({*record,static_cast<std::uint16_t>(*record+1U),0,0,0,
                static_cast<std::uint16_t>((row<<8U)|col),
                static_cast<std::uint8_t>(*mode==2 ? 0x0a : *mode==6 ? 0x0e : 0x0c),
                static_cast<std::uint8_t>(size)});
            continue;
        }
        if (op != 0x1a || end != 0) return std::nullopt;
        const auto index = static_cast<std::uint16_t>((static_cast<unsigned>(*hi) << 8U) | *lo);
        const unsigned table = 2U * index;
        if (table + 1U >= bank.size()) return std::nullopt;
        const auto offset = static_cast<std::uint16_t>(bank[table] | (static_cast<unsigned>(bank[table + 1U]) << 8U));
        if (detail::command_word(memory, *data, table) != offset || offset >= bank.size()) return std::nullopt;
        unsigned size = 0;
        while (size < 64 && offset + size < bank.size() && bank[offset + size] >= 0x20
            && bank[offset + size] < 0x80) ++size;
        if (!size || size == 64 || offset + size >= bank.size() || bank[offset + size]) return std::nullopt;
        for (unsigned n = 0; n <= size; ++n)
            if (memory.read_dos_owned_byte(*data, static_cast<std::uint16_t>(offset + n)) != bank[offset + n])
                return std::nullopt;
        // $7184 starts DX=$0802. $718a increments DH before each row.
        const unsigned n = i < 12 ? i : i - 12;
        const unsigned row = i < 12 ? 9U + n : 8U + n % 13U;
        const unsigned col = i < 12 ? 2U : 14U + 12U * (n / 13U);
        out.rows.push_back({*record, static_cast<std::uint16_t>(*record + 1U), index, offset,
            static_cast<std::uint16_t>(size), static_cast<std::uint16_t>((row << 8U) | col),
            static_cast<std::uint8_t>(*mode == 2 ? 0x0a : *mode == 6 ? 0x0e : 0x0c)});
    }
    return out;
}

struct MillenniumDosCommandQueueRendered {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
};

// Service $7178 using the same EGA text driver and stream executor as the
// other panels. Publish only after every row and localized source is owned.
[[nodiscard]] inline MillenniumDosCommandQueueRendered render_millennium_dos_command_queue_list(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted) {
    MillenniumDosCommandQueueRendered out;
    out.error = "Command queue list requires owned text and localized names";
    const auto list = plan_millennium_dos_command_queue_list(game, bank, initial, prior);
    const bool mcga=vga.current_mode==0x13;
    if (!list) { out.error="Command queue list records rejected"; return out; }
    if (!driver_segment || (!mcga && vga.current_mode!=0x0e)
        || driver.size() != (mcga ? 1024U : 2040U) || to_hex(sha256(driver))
        != (mcga ? "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"
        : "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20")) {
        out.error="Command queue text driver rejected"; return out;
    }
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    if (byte(0, 0x24c) != 0 || byte(0, 0x24d) != 0
        || byte(0, 0x24e) != (driver_segment & 255U) || byte(0, 0x24f) != (driver_segment >> 8U)
        || byte(prior.game_segment, 0xda05) != (mcga ? 1 : 4)) { out.error="Command queue text vector rejected"; return out; }
    for (unsigned i = 0; i < 31; ++i) if (byte(driver_segment, i) != driver[i]) return out;
    try {
        MillenniumDosInt93TextSession session(driver, mcga ? MillenniumDosTextDriverKind::vga : MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        for (const auto handler : session.profile().handler_offsets)
            for (unsigned i = 0; i < 17 && handler + i < driver.size(); ++i)
                if (byte(driver_segment, handler + i) != driver[handler + i]) return out;
        auto memory = initial;
        std::uint64_t call_sequence = 0;
        const auto setup = [&](unsigned function, std::uint16_t ax) -> bool {
            if (mcga) {
                const auto step=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga,
                    prior.game_segment,driver_segment,static_cast<std::uint8_t>(function),ax);
                return step.accepted && memory.apply(step.effects).accepted;
            }
            const auto handler = session.profile().handler_offsets[function];
            const auto pos = static_cast<std::uint16_t>((ax >> 8U) * 640U + (ax & 255U) * 2U);
            const auto call = session.observe_call({++call_sequence, driver_segment, handler,
                static_cast<std::uint8_t>(function), static_cast<std::uint8_t>(ax),
                static_cast<std::uint16_t>(function == 3 ? pos : 0)});
            NativeRuntimeEffectBatch effects{"command-queue-text-setup-" + std::to_string(memory.revision()), true, {}};
            const auto put = [&](std::uint16_t seg, std::uint16_t at, MemoryTransferElementWidth width,
                                 std::uint16_t value) {
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
                    NativeRuntimeByteOrder::little_endian, value});
            };
            if (function == 5) put(prior.game_segment, 0x011f, MemoryTransferElementWidth::byte, ax);
            if (function == 4) put(prior.game_segment, 0x011e, MemoryTransferElementWidth::byte, ax);
            for (const auto& w : call.writes)
                put(w.segment, w.offset, w.width_bytes == 1 ? MemoryTransferElementWidth::byte
                    : MemoryTransferElementWidth::word, w.value);
            return memory.apply(effects).accepted;
        };
        if (!setup(5, 0)) return out;
        for (const auto& row : list->rows) {
            const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
                return !row.literal_name_size && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                    && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                    && t.source_offset == row.bank_offset && t.source_size == row.bank_size;
            });
            if ((!row.literal_name_size && token == admitted.end()) || !setup(3, row.position) || !setup(4, row.colour)) return out;
            NativeRuntimeEffectBatch mode{"command-queue-name-mode-" + std::to_string(memory.revision()), true, {{
                1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05c8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
            if (!memory.apply(mode).accepted) return out;
            const auto pos = detail::command_word(memory, driver_segment, 0x20);
            const auto fg = mcga ? std::optional<std::uint16_t>{memory.read_dos_owned_byte(driver_segment,0x24).value_or(255)}
                : detail::command_word(memory, driver_segment, 0x688);
            const auto bg = mcga ? std::optional<std::uint16_t>{memory.read_dos_owned_byte(driver_segment,0x25).value_or(255)}
                : detail::command_word(memory, driver_segment, 0x68a);
            if (!pos || !fg || !bg) return out;
            if (!row.literal_name_size) {
                const auto placement = mcga ? capture_millennium_dos_mcga_research_text_placement(
                    memory,*token,*pos,static_cast<std::uint8_t>(*fg),static_cast<std::uint8_t>(*bg))
                    : capture_millennium_dos_research_text_placement(memory, driver_segment, *token, *pos, *fg, *bg);
                if (!placement) return out;
                out.placements.push_back(*placement);
            }
            auto stream = prior;
            stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
            stream.helper_segment = list->pool; stream.helper_offset = row.name;
            stream.remaining = 1;
            bool done = false;
            for (unsigned step = 0; step < 72; ++step) {
                if (!stream.stream_call_depth && stream.helper_segment == list->pool
                    && stream.helper_offset == row.name + (row.literal_name_size ? row.literal_name_size : 3U)) {
                    if (memory.read_dos_owned_byte(list->pool, stream.helper_offset) != 0) return out;
                    NativeRuntimeEffectBatch finish{"command-queue-name-return-" + std::to_string(memory.revision()), true, {
                        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05ca},
                            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                            static_cast<std::uint16_t>(stream.helper_offset + 1U)},
                        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05cc},
                            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, list->pool}}};
                    if (!memory.apply(finish).accepted) return out;
                    done = true; break;
                }
                const auto next = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
                if (!next.accepted || next.checkpoint.next_instruction != 0x067b
                    || next.checkpoint.next_target != 0x05f7) return out;
                if (!next.effects.effects.empty() && !memory.apply(next.effects).accepted) return out;
                stream = next.checkpoint;
            }
            if (!done) return out;
        }
        out.memory = std::move(memory);
        out.checkpoint = prior; out.checkpoint.next_target = 0;
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception&) { return out; }
}

// $7020 calls $75f3, which resets the hit action and tail-calls $0666
// with bank index $2f. This stream contains positioning and space fills.
[[nodiscard]] inline MillenniumDosCommandQueueRendered finish_millennium_dos_command_queue_panel(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosCommandQueueRendered out;
    out.error = "Command queue panel return requires the owned cancel stream";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.cx != 0x6faa || prior.next_instruction != 0x7020 || prior.next_target
        || prior.remaining || prior.stream_call_depth || !detail::command_queue_code(game, initial, prior.game_segment)
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto data = detail::command_word(initial, prior.game_segment, 0x116);
    if (!data || !*data || detail::command_word(initial, *data, 0x5e)
        != static_cast<std::uint16_t>(bank[0x5e] | (static_cast<unsigned>(bank[0x5f]) << 8U))) return out;
    const auto start = static_cast<std::uint16_t>(bank[0x5e] | (static_cast<unsigned>(bank[0x5f]) << 8U));
    if (static_cast<unsigned>(start) + 16U > bank.size() || bank[start + 15U] != 0) return out;
    for (unsigned i = 0; i <= 15; ++i)
        if (initial.read_dos_owned_byte(*data, static_cast<std::uint16_t>(start + i)) != bank[start + i]) return out;
    for (const auto& [at, size] : {std::pair{0x75f3U, 0x0bU}, {0x0666U, 0x1cU}})
        for (unsigned i = 0; i < size; ++i)
            if (initial.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at + i))
                != game[at - 0x100U + i]) return out;
    auto memory = initial;
    using W = MemoryTransferElementWidth;
    NativeRuntimeEffectBatch setup{"command-queue-panel-return-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xda1e}, W::byte,
            NativeRuntimeByteOrder::little_endian, 8},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a9}, W::byte,
            NativeRuntimeByteOrder::little_endian, 0},
        {3, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75aa}, W::word,
            NativeRuntimeByteOrder::little_endian, 0},
        {4, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05c8}, W::byte,
            NativeRuntimeByteOrder::little_endian, 0}}};
    if (!memory.apply(setup).accepted) return out;
    auto stream = prior;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7; stream.ax = 0x2f;
    stream.helper_segment = *data; stream.helper_offset = start; stream.remaining = 1;
    for (unsigned i = 0; i < 32; ++i) {
        if (stream.helper_segment == *data && stream.helper_offset == start + 15U && !stream.stream_call_depth) {
            NativeRuntimeEffectBatch finish{"command-queue-cancel-return-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05ca}, W::word,
                    NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(start + 16U)},
                {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05cc}, W::word,
                    NativeRuntimeByteOrder::little_endian, *data}}};
            if (!memory.apply(finish).accepted) return out;
            out.memory = std::move(memory); out.checkpoint = prior;
            out.checkpoint.next_instruction = 0x7028; out.checkpoint.next_target = 0x0b76;
            out.accepted = true; out.error.clear(); return out;
        }
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
        if (!step.accepted || step.checkpoint.next_instruction != 0x067b
            || step.checkpoint.next_target != 0x05f7) return out;
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
        stream = step.checkpoint;
    }
    return out;
}

// $7041 reads buttons before hover. A change requests the actual preview
// stream; the callback is only installed after that stream returns.
struct MillenniumDosCommandQueueInput {
    enum class Action { unchanged, preview, clear_preview, select, close } action = Action::unchanged;
    std::uint8_t index = 0;
    std::uint16_t instruction = 0, target = 0;
};

[[nodiscard]] inline std::optional<MillenniumDosCommandQueueInput>
poll_millennium_dos_command_queue(const MillenniumDosCommandQueueList& list,
    const NativeRuntimeMemory& memory, MillenniumDosMouseState mouse) {
    if (!list.generation || !list.cs || list.rows.empty() || list.rows.size() > 32 || mouse.buttons > 3
        || memory.read_dos_owned_byte(list.cs, 0x6e98) != 0
        || detail::command_word(memory, list.cs, 0xda27) != list.rows.size()) return std::nullopt;
    const auto selected = memory.read_dos_owned_byte(list.cs, 0x6e93);
    // $6fdd seeds index 1 before the first hover, even for a one-row list.
    if (!selected || (*selected != 0xff && *selected != 1 && *selected >= list.rows.size())) return std::nullopt;
    using A = MillenniumDosCommandQueueInput::Action;
    if (mouse.buttons & 1U) {
        if (*selected>=list.rows.size()) return std::nullopt;
        return MillenniumDosCommandQueueInput{A::select, *selected, 0x7122, 0xd0c9};
    }
    if (mouse.buttons & 2U) return MillenniumDosCommandQueueInput{A::close, *selected, 0x702c, 0};
    unsigned index = 0xff;
    if (mouse.y >= 64 && mouse.x >= 32) {
        index = ((mouse.x / 16U - 2U) / 12U) * 13U + (mouse.y - 64U) / 8U;
        if (index >= list.rows.size()) index = 0xff;
    }
    if (index == *selected) return MillenniumDosCommandQueueInput{A::unchanged, *selected, 0x7041, 0x09fa};
    return MillenniumDosCommandQueueInput{index == 0xff ? A::clear_preview : A::preview,
        static_cast<std::uint8_t>(index), static_cast<std::uint16_t>(index == 0xff ? 0x7116 : 0x70a3), 0x05f7};
}

// $709c/$710a change the index before drawing the preview. The clear
// branch installs its callback before the stream, the other after it.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
begin_millennium_dos_command_queue_preview(const MillenniumDosCommandQueueList& list,
    const NativeRuntimeMemory& memory, const MillenniumDosCommandQueueInput& input,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue preview requires an owned selection";
    using A = MillenniumDosCommandQueueInput::Action;
    const bool clear = input.action == A::clear_preview;
    if (!list.generation || !list.cs || prior.generation != list.generation || prior.game_segment != list.cs
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x6faa
        || prior.next_instruction != 0x7041 || prior.next_target != 0x09fa || (!clear && input.action != A::preview)
        || (clear ? input.index != 0xff : input.index >= list.rows.size())
        || input.instruction != (clear ? 0x7116 : 0x70a3) || input.target != 0x05f7) return out;
    using W = MemoryTransferElementWidth;
    out.effects = {"millennium-command-preview-entry-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, list.cs, 0x6e93}, W::byte,
            NativeRuntimeByteOrder::little_endian, input.index}}};
    if (clear) out.effects.effects.push_back({2, {NativeRuntimeAddressSpace::dos_segmented, list.cs, 0x6f98},
        W::word, NativeRuntimeByteOrder::little_endian, 0x702c});
    out.checkpoint = prior; out.checkpoint.next_instruction = input.instruction;
    out.checkpoint.next_target = input.target;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_command_queue_preview(const MillenniumDosCommandQueueList& list,
    const NativeRuntimeMemory& memory, const MillenniumDosCommandQueueInput& input,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue preview return is detached";
    using A = MillenniumDosCommandQueueInput::Action;
    if (!list.generation || prior.generation != list.generation || prior.game_segment != list.cs
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.cx != 0x6faa || prior.next_instruction != input.instruction || prior.next_target != 0x05f7
        || (input.action != A::preview && input.action != A::clear_preview)
        || memory.read_dos_owned_byte(list.cs, 0x6e93) != input.index) return out;
    const bool clear = input.action == A::clear_preview;
    if (input.instruction != (clear ? 0x7116 : 0x70a3)
        || (clear ? input.index != 0xff : input.index >= list.rows.size())
        || detail::command_word(memory, list.cs, 0x6f98) != (clear ? 0x702c : 0x712a)) return out;
    if (!clear) out.effects = {"millennium-command-preview-return-" + std::to_string(memory.revision()), true, {{
        1, {NativeRuntimeAddressSpace::dos_segmented, list.cs, 0x6f98}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 0x712a}}};
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x7041; out.checkpoint.next_target = 0x09fa;
    out.accepted = true; out.error.clear(); return out;
}

// $7120 calls $d0c9 before tail-dispatching through $6f98. The selected
// record then follows the $712a branch for its actual mode.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
dispatch_millennium_dos_command_queue_selection(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosCommandQueueList& list,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue selection requires its owned callback";
    if (!list.generation || prior.generation != list.generation || prior.game_segment != list.cs
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x6faa
        || prior.next_instruction != 0x7125 || prior.next_target
        || !detail::command_queue_code(game, memory, list.cs)) return out;
    const auto selected = memory.read_dos_owned_byte(list.cs, 0x6e93);
    if (!selected || *selected >= list.rows.size()
        || detail::command_word(memory, list.cs, 0x6f98) != 0x712a) return out;
    const auto record = detail::command_word(memory, list.cs, 0x6e99U + 2U * *selected);
    if (!record || *record != list.rows[*selected].record) return out;
    const auto mode = memory.read_dos_owned_byte(list.pool, static_cast<std::uint16_t>(*record + 0x1aU));
    const auto category = memory.read_dos_owned_byte(list.pool, static_cast<std::uint16_t>(*record + 0x0eU));
    if (!mode || !category) return out;
    out.checkpoint = prior;
    if (*mode == 2) {
        bool found = false;
        for (unsigned i = 0; i < 26; ++i) {
            const auto item = detail::command_word(memory, list.cs, 0x27c4U + 2U * i);
            if (!item || *item > 0xfffdU) return out;
            const auto kind = memory.read_dos_owned_byte(list.cs, static_cast<std::uint16_t>(*item + 2U));
            if (!kind) return out;
            if (*kind == *category) {
                out.checkpoint.ax = static_cast<std::uint16_t>(i);
                out.checkpoint.next_instruction = 0x7167; out.checkpoint.next_target = 0x722b;
                found = true; break;
            }
        }
        if (!found) { out.checkpoint.next_instruction = 0x7161; out.checkpoint.next_target = 0; }
    } else if (*mode == 4) {
        out.checkpoint.next_instruction = 0x716e; out.checkpoint.next_target = 0;
    } else {
        out.checkpoint.next_instruction = 0x7172; out.checkpoint.next_target = 0x4bf7;
    }
    out.effects = {"millennium-command-queue-selection-" + std::to_string(memory.revision()), true, {{
        1, {NativeRuntimeAddressSpace::dos_segmented, list.cs, 0xda2a}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, *record}}};
    out.accepted = true; out.error.clear(); return out;
}

// $760f dispatches the F3 panel's $7041 callback through table entry 8.
// Retain the outer F3 owner while polling the panel's own $09fa input.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult enter_millennium_dos_command_queue_input(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue input lacks the owned F3 dispatch";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.cx != 0x6faa || prior.next_instruction != 0x760f || prior.next_target != 0x7041
        || prior.remaining || prior.stream_call_depth
        || detail::command_word(memory, prior.game_segment, 0x75bf) != 0x7041
        || detail::command_word(memory, prior.game_segment, 0x75aa) != 0
        || detail::command_word(memory, prior.game_segment, 0x6f98) != 0x712a
        || memory.read_dos_owned_byte(prior.game_segment, 0x6e98) != 0) return out;
    auto next = prior;
    next.map_navigation = true;
    next.next_instruction = 0x7041;
    next.next_target = 0x09fa;
    if (!plan_millennium_dos_command_queue_list(game, bank, memory, next, true)) return out;
    out.checkpoint = next; out.accepted = true; out.error.clear(); return out;
}

// $0b76 waits for both fire inputs to be released. The queue's $7028
// and $7035 calls use the same service as the map's $76e6 call.
[[nodiscard]] inline std::optional<bool> millennium_dos_command_queue_fire_held(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::optional<MillenniumDosMouseState> mouse) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || (prior.cx != 0x6faa && prior.cx != 0x71ca)
        || (prior.next_instruction != 0x7028 && prior.next_instruction != 0x7035)
        || prior.next_target != 0x0b76 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x7020U, 0x18U}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return std::nullopt;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return std::nullopt;
    if (*keyboard) {
        const auto first = byte(0x2f23), last = byte(0x2f36);
        if (!first || !last) return std::nullopt;
        return *first != 0 || *last != 0;
    }
    if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return std::nullopt;
    return mouse->buttons != 0;
}

// $7041 polls the panel's keyboard or physical mouse input.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_command_queue_input(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue input requires owned pointer state";
    if (!prior.game_segment || memory.read_dos_owned_byte(prior.game_segment, 0x07d9) != 1) return out;
    const auto keyboard = memory.read_dos_owned_byte(prior.game_segment, 0x07f9);
    if (!keyboard || *keyboard > 1 || (!*keyboard && (!mouse || mouse->buttons > 3))) return out;
    const auto list = plan_millennium_dos_command_queue_list(game, bank, memory, prior, true);
    if (!list) return out;
    out.error = "Command queue selection is outside the owned list";
    auto pointer = mouse.value_or(MillenniumDosMouseState{});
    out.effects = {"millennium-command-queue-input-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    if (*keyboard) {
        const auto word = [&](unsigned at) { return detail::command_word(memory, prior.game_segment, at); };
        const auto byte = [&](unsigned at) {
            return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
        };
        const auto repeat = word(0x09f0), x = word(0x07de), y = word(0x07e0);
        const auto first = byte(0x2f23), last = byte(0x2f36);
        if (!repeat || !x || !y || !first || !last) return out;
        pointer = {*x, *y, 0};
        if (*repeat) {
            pointer.buttons = (*first || *last) ? 1 : 0;
            put(0x09f0, static_cast<std::uint16_t>(*repeat - 1U));
        } else {
            const auto flags = byte(0x41aa);
            const auto xmin = word(0x07e2), xmax = word(0x07e4), ymin = word(0x07e6), ymax = word(0x07e8);
            if (!flags || !xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax) return out;
            unsigned directions = 0;
            for (unsigned i = 0; i < 13; ++i) {
                const auto key = byte(0x2f31U + i), mask = byte(0x07ecU + i);
                if (!key || !mask) return out;
                if (*key) directions |= *mask;
            }
            auto nx = *x, ny = *y;
            if (directions & 1U) --ny;
            if (directions & 2U) ++ny;
            if (directions & 4U) --nx;
            if (directions & 8U) ++nx;
            pointer.x = std::clamp(nx, *xmin, *xmax);
            pointer.y = std::clamp(ny, *ymin, *ymax);
            pointer.buttons = *first ? 1 : 0;
            put(0x09f0, (*flags & 3U) ? 0 : 4);
            put(0x07de, pointer.x); put(0x07e0, pointer.y);
        }
    } else {
        put(0x07de, pointer.x); put(0x07e0, pointer.y);
    }
    const auto input = poll_millennium_dos_command_queue(*list, memory, pointer);
    if (!input) return out;
    using A = MillenniumDosCommandQueueInput::Action;
    out.checkpoint = prior;
    if (input->action == A::preview || input->action == A::clear_preview) {
        const auto begin = begin_millennium_dos_command_queue_preview(*list, memory, *input, prior);
        if (!begin.accepted) { out.error = begin.error; return out; }
        out.effects.effects.push_back({out.effects.effects.size() + 1U, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x6e93},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, input->index});
        if (input->action == A::clear_preview)
            out.effects.effects.push_back({out.effects.effects.size() + 1U, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x6f98},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x702c});
        out.checkpoint = begin.checkpoint;
    } else if (input->action == A::select) {
        // $7122 invokes $d0c9 before the callback is dispatched.
        out.checkpoint.ax = 0;
        out.checkpoint.next_instruction = 0x7125;
        out.checkpoint.next_target = 0xd0c9;
    } else if (input->action == A::close) {
        out.checkpoint.next_instruction = 0x702f;
        out.checkpoint.next_target = 0x0bd7;
    }
    out.accepted = true; out.error.clear(); return out;
}

// $702f restores the screen saved by the earlier $6fd4 call. The caller
// must hide the cursor before restoring and commit the EGA port sequence.
[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch>
restore_millennium_dos_command_queue_screen(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::uint64_t saved_generation,
    std::uint16_t saved_segment, std::uint16_t saved_offset, const std::string& saved_hash) {
    const bool selected=prior.next_instruction==0x7172 && prior.next_target==0x4bf7;
    const bool cancel=prior.next_instruction==0x702f && prior.next_target==0x0bd7;
    if (!prior.generation || saved_generation != prior.generation || !saved_segment
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.cx != 0x6faa || (!selected && !cancel)
        || !vga.function_zero_complete || (vga.current_mode != 0x0e && vga.current_mode != 0x13) || vga.original_bios_observed
        || vga.generation != prior.generation || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if (vga.current_mode == 0x0e && ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff)) return std::nullopt;
    if (selected) {
        const auto index=memory.read_dos_owned_byte(prior.game_segment,0x6e93);
        const auto count=detail::command_word(memory,prior.game_segment,0xda27);
        if (!index || !count || *index>=*count || *count>32
            || detail::command_word(memory,prior.game_segment,0x6f98)!=0x712a
            || detail::command_word(memory,prior.game_segment,0xda2a)
                != detail::command_word(memory,prior.game_segment,0x6e99U+2U*(*index))) return std::nullopt;
    }
    for (const auto& [start, count] : {std::pair{0x702cU, 0x15U}, {0x716fU, 9U}, {0xaf68U, 6U}, {0x4bf7U, 0x70U},
             {0x0bd7U, 8U}, {0x0b76U, 0x27U}, {0x0bdfU, 0x72U}, {0x0b0cU, 0x0fU}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return std::nullopt;
    if (detail::command_word(memory, prior.game_segment, 0x0107) != 0xa000
        || detail::command_word(memory, prior.game_segment, 0x010a) != saved_offset
        || detail::command_word(memory, prior.game_segment, 0x010c) != saved_segment
        || memory.read_dos_owned_byte(prior.game_segment, 0xda05) != (vga.current_mode==0x13 ? 1 : 4)
        || memory.read_dos_owned_byte(prior.game_segment, 0xda1e) != 8
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0) return std::nullopt;
    const auto hash = fingerprint_millennium_dos_secondary_screen(memory, saved_segment, saved_offset);
    if (!hash || *hash != saved_hash) return std::nullopt;
    if (vga.current_mode == 0x13)
        return copy_millennium_dos_mcga_map_screen(memory, {saved_generation,saved_segment,saved_offset}, true);
    return copy_millennium_dos_ega_saved_planes(memory, {saved_segment, saved_offset});
}

// $7172 restores the normal mouse limits through $0b0c before jumping
// into the shared map redraw at $af68.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult resume_millennium_dos_command_queue_map(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error="Command queue map return lacks its owned callback";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx!=0x6faa || prior.next_instruction!=0x7175
        || prior.next_target!=0x0b0c || game.size()!=54391
        || to_hex(sha256(game))!="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    for (const auto& [start,count] : {std::pair{0x7172U,6U},{0x0b0cU,0x2fU},{0xaf68U,0x0cU}})
        for (unsigned i=0;i<count;++i)
            if (memory.read_dos_owned_byte(prior.game_segment,static_cast<std::uint16_t>(start+i))
                != game[start-0x100U+i]) return out;
    using W=MemoryTransferElementWidth;
    out.effects={"command-queue-map-bounds-"+std::to_string(memory.revision()),true,{}};
    for (const auto& [at,value] : {std::pair{0x07e2U,0U},{0x07e4U,0x270U},
             {0x07e6U,8U},{0x07e8U,0xbcU}})
        out.effects.effects.push_back({out.effects.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented,prior.game_segment,at},W::word,
            NativeRuntimeByteOrder::little_endian,value});
    out.checkpoint=prior;
    out.checkpoint.next_instruction=0xaf6e;
    out.checkpoint.next_target=0x4e80;
    out.accepted=true; out.error.clear(); return out;
}

// $7175 jumps into $af68. The $4e80 caller clears the map area with
// rectangle $4e76 through video function 7, then calls $ae3a.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult clear_millennium_dos_mcga_command_queue_map(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, std::uint16_t vs,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error="Command map clear requires the owned MCGA rectangle";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx!=0x6faa || prior.next_instruction!=0xaf6e
        || prior.next_target!=0x4e80 || !vs || !vga.function_zero_complete || vga.original_bios_observed
        || vga.current_mode!=0x13 || vga.generation!=prior.generation || game.size()!=54391
        || driver.size()!=4366 || to_hex(sha256(game))!="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(driver))!="bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        return out;
    const auto byte=[&](std::uint16_t seg,unsigned at) { return memory.read_dos_owned_byte(seg,static_cast<std::uint16_t>(at)); };
    const auto word=[&](std::uint16_t seg,unsigned at)->std::optional<std::uint16_t> {
        const auto lo=byte(seg,at), hi=byte(seg,at+1);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    const auto cs=prior.game_segment;
    for (const auto& [start,count] : {std::pair{0xaf68U,0x0cU},{0x4e80U,0x1cU},{0x04d8U,0x17U},
             {0x0498U,0x20U},{0x0124U,13U}})
        for (unsigned i=0;i<count;++i) if (byte(cs,start+i)!=game[start-0x100U+i]) return out;
    for (const auto& [start,count] : {std::pair{0U,0x13U},{0x30cU,0x14U},{0x319U,7U},
             {0x572U,0xc0U},{0x815U,0x0bU}})
        for (unsigned i=0;i<count;++i) if (byte(vs,start+i)!=driver[start+i]) return out;
    if (word(0,0x244)!=0 || word(0,0x246)!=vs || word(cs,0x107)!=0xa000 || byte(cs,0xda05)!=1
        || byte(cs,0x07d8)!=0 || word(cs,0x4e76)!=33 || word(cs,0x4e78)!=0
        || word(cs,0x4e7a)!=167 || word(cs,0x4e7c)!=320 || word(cs,0x4e7e)!=0
        || word(vs,0xa0)!=0 || word(vs,0xa2)!=0xa000 || word(vs,0xa4)!=0
        || word(vs,0xa6)!=0 || word(vs,0xa8)!=199 || word(vs,0xaa)!=319 || byte(vs,0xaf)!=0)
        return out;
    const auto fill=byte(vs,0xb4), state=byte(vs,0xb0);
    if (!fill || !state) return out;
    out.effects={"command-map-clear-"+std::to_string(memory.revision()),true,{}};
    using W=MemoryTransferElementWidth;
    const auto put=[&](std::uint16_t seg,unsigned at,std::uint8_t value) {
        out.effects.effects.push_back({out.effects.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented,seg,at},W::byte,NativeRuntimeByteOrder::little_endian,value});
    };
    put(cs,0x4d7,0); put(cs,0xda02,15); put(cs,0x011e,15);
    put(vs,0x8d,0); put(vs,0x65b,*state);
    for (unsigned at=33U*320U;at<200U*320U;++at) put(0xa000,at,*fill);
    out.checkpoint=prior; out.checkpoint.next_instruction=0xaf71; out.checkpoint.next_target=0xae3a;
    out.accepted=true; out.error.clear(); return out;
}

// Render the $70a3 preview only when every visible bank string has an
// admitted localization. The $6e30 stream clears the previous preview.
[[nodiscard]] inline MillenniumDosCommandQueueRendered render_millennium_dos_command_queue_preview(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted) {
    MillenniumDosCommandQueueRendered out;
    out.error = "Command queue preview requires owned localized streams";
    const bool clear = prior.next_instruction == 0x7116;
    const bool mcga=vga.current_mode==0x13;
    if ((!clear && prior.next_instruction != 0x70a3) || prior.next_target != 0x05f7 || !driver_segment
        || (!mcga && vga.current_mode!=0x0e) || driver.size() != (mcga ? 1024U : 2040U)
        || to_hex(sha256(driver)) != (mcga ? "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"
            : "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20")) return out;
    auto poll = prior; poll.next_instruction = 0x7041; poll.next_target = 0x09fa;
    const auto list = plan_millennium_dos_command_queue_list(game, bank, initial, poll, true);
    const auto selected = initial.read_dos_owned_byte(prior.game_segment, 0x6e93);
    if (!list || !selected || (clear ? *selected != 0xff : *selected >= list->rows.size())
        || detail::command_word(initial, prior.game_segment, 0x6f98) != (clear ? 0x702c : 0x712a)
        || detail::command_word(initial, 0, 0x024c) != 0
        || detail::command_word(initial, 0, 0x024e) != driver_segment
        || initial.read_dos_owned_byte(prior.game_segment, 0xda05) != (mcga ? 1 : 4)) return out;
    const auto token_for = [&](unsigned index) -> const AdmittedGameText* {
        if (index * 2U + 1U >= bank.size()) return nullptr;
        const auto offset = static_cast<unsigned>(bank[index*2U] | (bank[index*2U+1U] << 8U));
        unsigned size=0;
        while (size < 64 && offset+size < bank.size() && bank[offset+size] >= 0x20 && bank[offset+size] < 0x80)
            ++size;
        if (!size || size == 64 || offset+size >= bank.size() || bank[offset+size]) return nullptr;
        for (unsigned i=0; i<=size; ++i)
            if (initial.read_dos_owned_byte(list->bank, static_cast<std::uint16_t>(offset+i)) != bank[offset+i])
                return nullptr;
        for (const auto& token : admitted)
            if (token.source_language == "en" && token.source_leaf == "2200AD4.BIN"
                && token.source_sha256.compare("1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") == 0
                && token.source_offset==offset && token.source_size==size) return &token;
        return nullptr;
    };
    std::vector<const AdmittedGameText*> tokens;
    std::optional<MillenniumDosCommandQueueRow> literal;
    if (clear) {
        tokens.push_back(token_for(0xdd));
    } else {
        const auto& row = list->rows[*selected];
        if (row.literal_name_size) {
            literal=row;
        }
        const auto mode = initial.read_dos_owned_byte(list->pool, static_cast<std::uint16_t>(row.record + 0x1a));
        const auto category = initial.read_dos_owned_byte(list->pool, static_cast<std::uint16_t>(row.record + 0x0e));
        if (!mode || !category) return out;
        const unsigned category_index = (*category & 0x3fU) ? (*category & 0x3fU) : 0xb8U;
        tokens = {literal ? nullptr : token_for(row.bank_index), token_for(0x41U + *selected),
            token_for(0x110U + *mode), token_for(category_index)};
    }
    for (unsigned i=0;i<tokens.size();++i) if (!tokens[i] && !(literal && i==0)) {
        out.error="Command preview missing token "+std::to_string(i);
        return out;
    }
    for (unsigned i=0; i<0x40; ++i)
        if (initial.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x6e30U+i))
            != game[0x6d30U+i]) return out;
    try {
        auto memory=initial;
        MillenniumDosInt93TextSession session(driver, mcga ? MillenniumDosTextDriverKind::vga : MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        std::uint64_t calls=0;
        const auto position = [&]() -> bool {
            const auto call=session.observe_call({++calls, driver_segment, session.profile().handler_offsets[3],
                3, 2, static_cast<std::uint16_t>(mcga ? 6U*2560U+4U*8U : 6U*640U+4U)});
            NativeRuntimeEffectBatch effects{"command-preview-position-"+std::to_string(memory.revision()),true,{}};
            for (const auto& w:call.writes)
                effects.effects.push_back({effects.effects.size()+1U,
                    {NativeRuntimeAddressSpace::dos_segmented,w.segment,w.offset},
                    w.width_bytes==1?MemoryTransferElementWidth::byte:MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian,w.value});
            return memory.apply(effects).accepted;
        };
        const auto stream = [&](std::uint16_t segment, std::uint16_t start, unsigned length) -> bool {
            auto s=prior; s.next_instruction=0x067b; s.next_target=0x05f7;
            s.helper_segment=segment; s.helper_offset=start; s.remaining=1;
            for (unsigned n=0;n<160;++n) {
                if (!s.stream_call_depth && s.helper_segment==segment && s.helper_offset==start+length) {
                    if (memory.read_dos_owned_byte(segment,s.helper_offset)!=0) return false;
                    using W=MemoryTransferElementWidth;
                    NativeRuntimeEffectBatch done{"command-preview-stream-"+std::to_string(memory.revision()),true,{
                        {1,{NativeRuntimeAddressSpace::dos_segmented,prior.game_segment,0x05ca},W::word,
                            NativeRuntimeByteOrder::little_endian,static_cast<std::uint16_t>(s.helper_offset+1U)},
                        {2,{NativeRuntimeAddressSpace::dos_segmented,prior.game_segment,0x05cc},W::word,
                            NativeRuntimeByteOrder::little_endian,segment}}};
                    return memory.apply(done).accepted;
                }
                const auto step=advance_millennium_dos_post_gx_stream(game,s,memory,driver,driver_segment,&vga);
                if (!step.accepted || step.checkpoint.next_instruction!=0x067b
                    || step.checkpoint.next_target!=0x05f7) return false;
                if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return false;
                s=step.checkpoint;
            }
            return false;
        };
        if (!stream(prior.game_segment,0x6e30,0x3f)) return out;
        for (unsigned index=0; index<tokens.size(); ++index) {
            const auto* token=tokens[index];
            if (index==1 && !position()) return out;
            if (literal && index==0) {
                if (!stream(list->pool,literal->name,literal->literal_name_size)) return out;
                continue;
            }
            const auto pos=detail::command_word(memory,driver_segment,0x20);
            const auto fg=mcga ? std::optional<std::uint16_t>{memory.read_dos_owned_byte(driver_segment,0x24).value_or(255)}
                : detail::command_word(memory,driver_segment,0x688);
            const auto bg=mcga ? std::optional<std::uint16_t>{memory.read_dos_owned_byte(driver_segment,0x25).value_or(255)}
                : detail::command_word(memory,driver_segment,0x68a);
            if (!pos || !fg || !bg) return out;
            const auto placement=mcga ? capture_millennium_dos_mcga_research_text_placement(
                memory,*token,*pos,static_cast<std::uint8_t>(*fg),static_cast<std::uint8_t>(*bg))
                : capture_millennium_dos_research_text_placement(memory,driver_segment,*token,*pos,*fg,*bg);
            if (!placement || !stream(list->bank,static_cast<std::uint16_t>(token->source_offset),
                static_cast<unsigned>(token->source_size))) return out;
            out.placements.push_back(*placement);
        }
        if (!clear) {
            NativeRuntimeEffectBatch done{"command-preview-return-"+std::to_string(memory.revision()),true,{{
                1,{NativeRuntimeAddressSpace::dos_segmented,prior.game_segment,0x6f98},MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian,0x712a}}};
            if (!memory.apply(done).accepted) return out;
        }
        out.memory=std::move(memory); out.checkpoint=prior;
        out.checkpoint.next_instruction=0x7041; out.checkpoint.next_target=0x09fa;
        out.accepted=true; out.error.clear(); return out;
    } catch (const std::exception&) { return out; }
}

// $7122 calls $d0c9 with AX=0. Neither byte is saved at $d0c7.
// A clear $0121 requests the video interrupt before the SIBM stop.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
return_millennium_dos_command_queue_sound(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue selection requires its owned sound service";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x6faa || prior.next_instruction != 0x7125
        || prior.next_target != 0xd0c9 || prior.ax || !detail::command_queue_code(game, memory, prior.game_segment))
        return out;
    for (const auto& [start, count] : {std::pair{0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    const auto enabled = memory.read_dos_owned_byte(prior.game_segment, 0x0121);
    if (!enabled || !detail::command_word(memory, prior.game_segment, 0xd0c7)) return out;
    out.checkpoint = prior;
    out.checkpoint.ax = *enabled ? 0 : 0x13;
    out.checkpoint.next_instruction = *enabled ? 0x7125 : 0x0129;
    out.checkpoint.next_target = *enabled ? 0 : 0x91;
    out.accepted = true; out.error.clear(); return out;
}

// After INT 91h, $d0fe calls $cfd4 with BX=0. Do not finish an
// active voice without a source-supported stop implementation.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_command_queue_stop(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::span<const std::uint8_t> driver, std::uint16_t segment) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue stop requires the owned inactive SIBM slot zero";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x6faa || prior.next_instruction != 0xd0fe
        || prior.next_target != 0xcfd4 || prior.ax || !segment
        || !detail::command_queue_code(game, memory, prior.game_segment)
        || driver.size() != 2871 || to_hex(sha256(driver))
            != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1") return out;
    const auto byte = [&](std::uint16_t seg, std::uint16_t at) {
        return memory.read_dos_owned_byte(seg, at);
    };
    for (const auto& [start, count] : {std::pair{0xd0c9U, 0x3bU}, {0xcfd4U, 9U},
             {0xcf8fU, 0x10U}, {0x0124U, 13U}})
        for (unsigned i=0; i<count; ++i)
            if (byte(prior.game_segment, static_cast<std::uint16_t>(start+i))
                != game[start-0x100U+i]) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x13U}, {0x3cU, 2U}, {0xacfU, 0x35U}})
        for (unsigned i=0; i<count; ++i)
            if (byte(segment, static_cast<std::uint16_t>(start+i)) != driver[start+i]) return out;
    if (byte(prior.game_segment, 0x0121) != 0) return out;
    const auto enabled=byte(segment,0xcd), initialized=byte(segment,0x71);
    if (!enabled || !initialized) return out;
    if (*enabled && *initialized) {
        const auto lo=byte(segment,0x72), hi=byte(segment,0x73);
        const auto sl=byte(segment,0x74), sh=byte(segment,0x75);
        if (!lo || !hi || !sl || !sh) return out;
        const auto offset=static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
        const auto status_segment=static_cast<std::uint16_t>(*sl | (static_cast<unsigned>(*sh)<<8U));
        if (byte(status_segment,offset) != 0) return out;
    }
    out.checkpoint=prior;
    out.checkpoint.ax=0x10;
    out.checkpoint.next_instruction=0x7125;
    out.checkpoint.next_target=0;
    out.accepted=true; out.error.clear(); return out;
}

} // namespace eon

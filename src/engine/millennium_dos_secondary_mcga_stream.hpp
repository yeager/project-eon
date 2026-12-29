#pragma once

#include "engine/millennium_dos_mcga_analysis_text.hpp"
#include "engine/millennium_dos_f4_list_drawing.hpp"
#include "engine/millennium_dos_research_completed_list_draw.hpp"
#include "engine/millennium_dos_f4_list_navigation.hpp"
#include "engine/millennium_dos_secondary_special_dialog.hpp"
#include <map>

namespace eon {

struct MillenniumDosSecondaryMcgaStream {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t terminator_offset = 0;
    // The stream commits atomically. This count becomes visible only when
    // accepted is true, and includes repeated glyphs but excludes controls.
    unsigned glyphs_written = 0;
};

// Execute one $05f7 stream reached from $9e30, including the $0666
// indexed-bank case. All writes are staged privately until the terminator.
[[nodiscard]] inline MillenniumDosSecondaryMcgaStream execute_millennium_dos_mcga_list_stream_impl(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation,
    std::uint16_t cs, std::uint16_t bs, std::uint16_t ds, const MillenniumDosF4DrawCursor& call,
    bool completed, const MillenniumDosF4NavigationDraw* navigation = nullptr,
    const MillenniumDosSecondarySpecialDialog* dialog = nullptr, unsigned dialog_stream = 0) {
    MillenniumDosSecondaryMcgaStream out;
    out.error = "Secondary MCGA stream lacks owned caller or source";
    if (!generation || !cs || !bs || !ds || vga.generation != generation || !vga.function_zero_complete
        || vga.current_mode != 0x13 || vga.original_bios_observed || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || driver.size() != 1024 || to_hex(sha256(driver)) != "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"
        || (!dialog && initial.read_dos_owned_byte(cs, 0xda13) != (completed ? 0 : 6))
        || (completed && initial.read_dos_owned_byte(cs, 0xda1e) != (navigation ? 2 : 0))
        || initial.read_dos_owned_byte(cs, 0xda05) != 1) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x05f7U, 0x2aU}, {0x0666U, 0x1cU},
             {0x0741U, 0x3dU}, {0x04efU, 0x4bU}, {0x077eU, 0x3fU}, {0x9e30U, 0x77U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (word(cs, 0x0116) != bs || word(0, 0x024c) != 0 || word(0, 0x024e) != ds) return out;
    unsigned offset = 0;
    std::uint16_t source_segment = 0;
    if (dialog) {
        if (!dialog->accepted || dialog_stream >= 4 || call.call != MillenniumDosF4DrawCall::graphics
            || call.target != 0x0666 || call.argument != dialog->indices[dialog_stream]
            || call.return_instruction != std::array<unsigned,4>{0x831c,0x8322,0x8326,0x832c}[dialog_stream]
            || initial.read_dos_owned_byte(cs, 0x05c8) != 0) return out;
        for (unsigned i = 0; i < 0x2dU; ++i)
            if (byte(cs, 0x830fU + i) != game[0x820fU + i]) return out;
        const unsigned ptr = call.argument * 2U;
        if (ptr + 1U >= bank.size() || byte(bs, ptr) != bank[ptr] || byte(bs, ptr + 1U) != bank[ptr + 1U]) return out;
        offset = bank[ptr] | (static_cast<unsigned>(bank[ptr + 1U]) << 8U);
        if (offset != dialog->offsets[dialog_stream] || !dialog->sizes[dialog_stream]) return out;
        source_segment = bs;
    } else if (completed) {
        for (unsigned i = 0; i < 0x5aU; ++i)
            if (byte(cs, 0x9d71U + i) != game[0x9c71U + i]) {
                out.error = "Completed MCGA loop source differs offset=" + std::to_string(0x9d71U + i); return out;
            }
        const auto count = word(cs, 0x2aa0);
        if (!count || !*count || *count > 23 || call.index > *count
            || word(cs, 0x972a) != 0x9a22 || word(cs, 0x972e) != count
            || byte(cs, 0x7c12) != 0x16) {
            out.error = "Completed MCGA layout detached count=" + (count ? std::to_string(*count) : "unowned")
                + " index=" + std::to_string(call.index); return out;
        }
        if (navigation) {
            for (unsigned i = 0; i < 0x6eU; ++i)
                if (byte(cs, 0xa0d6U + i) != game[0x9fd6U + i]) return out;
            if (navigation->segment != cs || navigation->selected != call.index
                || navigation->target != 0x0666 || call.target != 0x0666
                || navigation->argument != call.argument || navigation->return_instruction != call.return_instruction
                || word(cs, 0x9726) != call.index) return out;
            if (call.index) {
                const auto record = static_cast<std::uint16_t>(0x9a22U + (call.index - 1U) * 0x1cU);
                if (word(cs, 0x972c) != record || word(cs, record + 2U) != navigation->record_graphics)
                    return out;
            } else if (navigation->record_graphics) return out;
            if (!((call.return_instruction == 0xa13b && call.argument == 0x2f)
                || (call.return_instruction == 0xa143 && navigation->record_graphics
                    && call.argument == navigation->record_graphics))) return out;
            const auto target = word(bs, call.argument * 2U);
            if (!target || *target >= bank.size() || call.argument * 2U + 1U >= bank.size()
                || *target != static_cast<unsigned>(bank[call.argument * 2U]
                    | (static_cast<unsigned>(bank[call.argument * 2U + 1U]) << 8U))) return out;
            source_segment = bs; offset = *target;
        } else if (call.index >= *count) return out;
        else if (call.call == MillenniumDosF4DrawCall::template_stream && call.target == 0x05f7
            && call.argument == 0x7c12 && call.return_instruction == 0x9da5) {
            source_segment = cs; offset = 0x7c12;
            for (unsigned i = 0; i < 6; ++i)
                if (i != 1 && i != 2 && i != 4 && byte(cs, offset + i) != game[offset - 0x100U + i]) return out;
        } else if (call.call == MillenniumDosF4DrawCall::graphics && call.target == 0x0666
            && call.return_instruction == 0x9da9) {
            const auto graphics = word(cs, 0x9a24U + 0x1cU * call.index);
            if (!graphics || call.argument != *graphics) return out;
            const auto target = word(bs, call.argument * 2U);
            if (!target || *target >= bank.size() || call.argument * 2U + 1U >= bank.size()
                || *target != static_cast<unsigned>(bank[call.argument * 2U]
                    | (static_cast<unsigned>(bank[call.argument * 2U + 1U]) << 8U))) return out;
            source_segment = bs; offset = *target;
        } else return out;
    } else if (call.call == MillenniumDosF4DrawCall::template_stream && call.target == 0x05f7
        && call.argument == 0x7c12 && (call.return_instruction == 0x9e30 || call.return_instruction == 0x9e7b)) {
        source_segment = cs; offset = 0x7c12;
        for (unsigned i = 0; i < 6; ++i)
            if (i != 1 && i != 2 && i != 4 && byte(cs, offset + i) != game[offset - 0x100U + i]) return out;
    } else if (call.call == MillenniumDosF4DrawCall::graphics && call.target == 0x0666
        && ((call.return_instruction == 0x9e3f && call.argument == 0xb7)
            || (call.return_instruction == 0x9e7f && call.argument >= 8 && call.argument <= 45)
            || (call.return_instruction == 0x9fd8 && call.argument == 0x2f)
            || (call.return_instruction == 0xa13b && call.argument == 0x2f)
            || (call.return_instruction == 0xa143 && call.argument >= 8 && call.argument <= 45))) {
        source_segment = bs;
        const auto target = word(bs, call.argument * 2U);
        if (!target || *target >= bank.size()) return out;
        offset = *target;
        if (*target != static_cast<unsigned>(bank[call.argument * 2U]
            | (static_cast<unsigned>(bank[call.argument * 2U + 1U]) << 8U))) return out;
    } else return out;

    auto memory = initial;
    const auto fail = [&](const std::string& reason, unsigned at) {
        MillenniumDosSecondaryMcgaStream failure;
        failure.error = "MCGA list stream " + reason + " segment=" + std::to_string(source_segment)
            + " offset=" + std::to_string(at) + " return=" + std::to_string(call.return_instruction);
        return failure;
    };
    std::map<NativeRuntimeLocation, std::uint8_t> final_writes;
    out.effects = {"millennium-secondary-mcga-stream-" + std::to_string(generation)
        + "-" + std::to_string(initial.revision()), true, {}};
    const auto append = [&](const NativeRuntimeEffectBatch& batch) {
        if (!batch.effects.empty() && !memory.apply(batch).accepted) return false;
        for (const auto& effect : batch.effects) {
            const unsigned size = effect.width == MemoryTransferElementWidth::word ? 2U : 1U;
            for (unsigned i = 0; i < size; ++i) {
                auto location = effect.location;
                location.offset += i;
                final_writes[location] = static_cast<std::uint8_t>(effect.value >> (8U * i));
            }
        }
        return true;
    };
    const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        NativeRuntimeEffectBatch batch{"secondary-mcga-write-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width, NativeRuntimeByteOrder::little_endian, value}}};
        return append(batch);
    };
    const auto read = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        const auto value = memory.read_dos_owned_byte(source_segment, static_cast<std::uint16_t>(at));
        if (source_segment == bs && (at >= bank.size() || value != bank[at])) return std::nullopt;
        return value;
    };
    // $07bd saves the outer DS:SI and AX, then resolves a big-endian
    // index through the admitted bank. $07d2 restores the caller.
    for (unsigned i = 0; i < 0x19U; ++i)
        if (byte(cs, 0x07bdU + i) != game[0x06bdU + i])
            return fail("nested dispatcher source differs", 0x07bdU + i);
    struct Frame { std::uint16_t segment; unsigned offset; };
    std::array<Frame, 8> frames{};
    unsigned depth = 0;
    if (call.call == MillenniumDosF4DrawCall::graphics
        && !put(cs, 0x05c8, MemoryTransferElementWidth::byte, 0)) return fail("cursor write rejected", offset);
    for (unsigned budget = 0; budget < 256; ++budget) {
        const unsigned opcode_at = offset;
        const auto op = read(offset++);
        if (!op) return fail("source byte unowned", opcode_at);
        if (!*op) {
            using W = MemoryTransferElementWidth;
            if (!put(cs, 0x05ca, W::word, static_cast<std::uint16_t>(offset))
                || !put(cs, 0x05cc, W::word, source_segment)) return fail("terminator write rejected", opcode_at);
            if (depth) {
                const auto frame = frames[--depth];
                source_segment = frame.segment;
                offset = frame.offset;
                continue;
            }
            for (const auto& [location, value] : final_writes)
                out.effects.effects.push_back({out.effects.effects.size() + 1U, location,
                    W::byte, NativeRuntimeByteOrder::little_endian, value});
            out.terminator_offset = static_cast<std::uint16_t>(offset - 1U);
            out.accepted = true; out.error.clear(); return out;
        }
        std::uint8_t ah = 1;
        std::uint16_t argument = *op;
        unsigned repeat = 1;
        if (*op == 0x1a) {
            const auto high = read(offset++), low = read(offset++);
            if (!high || !low || depth >= frames.size()) return fail("nested call detached or too deep", opcode_at);
            const unsigned index = (static_cast<unsigned>(*high) << 8U) | *low;
            if (index >= bank.size() / 2U) return fail("nested index outside bank", opcode_at);
            const auto target = word(bs, index * 2U);
            const unsigned expected = bank[index * 2U] | (static_cast<unsigned>(bank[index * 2U + 1U]) << 8U);
            if (!target || *target != expected || *target >= bank.size()) return fail("nested target unowned", opcode_at);
            frames[depth++] = {source_segment, offset};
            source_segment = bs;
            offset = *target;
            continue;
        } else if (*op == 0x10 || *op == 0x11) {
            const auto value = read(offset++);
            if (!value) return fail("control argument unowned", opcode_at);
            ah = *op == 0x10 ? 4 : 5; argument = *value;
        } else if (*op == 0x16) {
            const auto x = read(offset++), y = read(offset++);
            if (!x || !y || *x >= 40 || *y >= 25) return fail("position outside supported screen", opcode_at);
            ah = 3; argument = static_cast<std::uint16_t>(*x | (static_cast<unsigned>(*y) << 8U));
        } else if (*op == 0x12) {
            const auto count = read(offset++), glyph = read(offset++);
            if (!count || !*count || *count > 40 || !glyph || *glyph < 0x20)
                return fail("repeat outside supported range", opcode_at);
            repeat = *count; argument = *glyph;
        } else if (*op < 0x20) return fail("unsupported control " + std::to_string(*op), opcode_at);
        for (unsigned n = 0; n < repeat; ++n) {
            const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga, cs, ds, ah, argument);
            if (!step.accepted) return fail("text step rejected ah=" + std::to_string(ah)
                + " argument=" + std::to_string(argument) + " reason=" + step.error, opcode_at);
            if (!append(step.effects)) return fail("text effects rejected", opcode_at);
            if (ah == 1) ++out.glyphs_written;
        }
    }
    return fail("operation budget exhausted", offset);
}

[[nodiscard]] inline MillenniumDosSecondaryMcgaStream execute_millennium_dos_secondary_mcga_stream(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation,
    std::uint16_t cs, std::uint16_t bs, std::uint16_t ds, const MillenniumDosF4DrawCursor& call) {
    return execute_millennium_dos_mcga_list_stream_impl(game, bank, driver, memory, vga,
        generation, cs, bs, ds, call, false);
}

[[nodiscard]] inline MillenniumDosSecondaryMcgaStream execute_millennium_dos_completed_mcga_stream(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation,
    std::uint16_t cs, std::uint16_t bs, std::uint16_t ds, const MillenniumDosCompletedDrawCursor& cursor) {
    MillenniumDosF4DrawCursor call;
    if (cursor.segment != cs || (cursor.phase != MillenniumDosCompletedDrawPhase::template_stream
        && cursor.phase != MillenniumDosCompletedDrawPhase::graphics)) {
        MillenniumDosSecondaryMcgaStream failure;
        failure.error = "Completed MCGA stream has detached cursor";
        return failure;
    }
    call = {cursor.phase == MillenniumDosCompletedDrawPhase::template_stream
        ? MillenniumDosF4DrawCall::template_stream : MillenniumDosF4DrawCall::graphics,
        cursor.segment, cursor.index, cursor.target, cursor.argument, cursor.return_instruction};
    return execute_millennium_dos_mcga_list_stream_impl(game, bank, driver, memory, vga,
        generation, cs, bs, ds, call, true);
}

[[nodiscard]] inline MillenniumDosSecondaryMcgaStream execute_millennium_dos_completed_mcga_navigation_stream(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation,
    std::uint16_t cs, std::uint16_t bs, std::uint16_t ds, const MillenniumDosF4NavigationDraw& navigation) {
    const MillenniumDosF4DrawCursor call{MillenniumDosF4DrawCall::graphics, navigation.segment,
        navigation.selected, navigation.target, navigation.argument, navigation.return_instruction};
    return execute_millennium_dos_mcga_list_stream_impl(game, bank, driver, memory, vga,
        generation, cs, bs, ds, call, true, &navigation);
}

[[nodiscard]] inline MillenniumDosSecondaryMcgaStream execute_millennium_dos_mcga_dialog_stream(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation,
    std::uint16_t cs, std::uint16_t bs, std::uint16_t ds,
    const MillenniumDosSecondarySpecialDialog& dialog, unsigned stream) {
    if (!dialog.accepted || stream >= 4) {
        MillenniumDosSecondaryMcgaStream out;
        out.error = "MCGA dialog stream lacks owned caller";
        return out;
    }
    constexpr std::array<std::uint16_t, 4> returns{0x831c, 0x8322, 0x8326, 0x832c};
    const MillenniumDosF4DrawCursor call{MillenniumDosF4DrawCall::graphics, cs, 0,
        0x0666, dialog.indices[stream], returns[stream]};
    return execute_millennium_dos_mcga_list_stream_impl(game, bank, driver, memory, vga,
        generation, cs, bs, ds, call, false, nullptr, &dialog, stream);
}

} // namespace eon

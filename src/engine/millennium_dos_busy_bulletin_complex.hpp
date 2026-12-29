#pragma once

#include "engine/millennium_dos_bulletin_record_draw.hpp"

namespace eon {

// The loaded English slot contains three indexed-name streams and one
// far-pointer stream. The latter is empty only when its owned first byte is
// zero. The $ff high byte adds a second indexed call at $be97.
struct MillenniumDosComplexBulletinRow {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::vector<MillenniumDosF4LabelPresentation::SelectedText> cells;
};

[[nodiscard]] inline MillenniumDosComplexBulletinRow draw_millennium_dos_complex_bulletin_row(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, std::span<const AdmittedGameText> admitted, unsigned row) {
    MillenniumDosComplexBulletinRow out;
    out.error = "Complex bulletin row requires its owned source streams";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !(prior.busy_bulletin_active || prior.map_function_five)
        || (prior.next_instruction != 0xbe3c && prior.next_instruction != 0xbea0
            && prior.next_instruction != 0xbea2)
        || row >= 8 || (vga.current_mode != 0x0e && vga.current_mode != 0x13) || vga.generation != prior.generation
        || !driver_segment || game.size() != 54391 || bank.size() != 12494
        || driver.size() != (vga.current_mode == 0x13 ? 1024U : 2040U)
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || to_hex(sha256(driver)) != (vga.current_mode == 0x13
            ? "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"
            : "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20")) return out;
    out.error = "Complex bulletin source code differs";
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xbe3cU, 0x73U}, {0x0666U, 0x1cU},
             {0x05f7U, 0x1bU}, {0x07bdU, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) {
                out.error += " at " + std::to_string(start + i);
                return out;
            }
    const auto kind = word(cs, 0xda46U + row * 6U), name = word(cs, 0xda48U + row * 6U);
    const auto style = word(cs, 0xda4aU + row * 6U), segment = word(cs, 0x0116);
    const auto cursor = byte(cs, 0xdad7);
    out.error = "Complex bulletin record state differs";
    if (!kind || !name || !style || !segment || !*segment || !cursor || *cursor > 8) return out;
    const bool nested = *kind == 2 && (*name == 0x669 || *name == 0x67b || *name == 0x684)
        && (*style == 0x150 || *style == 0x151);
    const bool far = *kind == 1 && *style == 0xff0a;
    const bool lost = *kind == 1 && *style == 0x156;
    if (!nested && !far && !lost) {
        out.error += " kind=" + std::to_string(*kind) + " name=" + std::to_string(*name)
            + " style=" + std::to_string(*style);
        return out;
    }
    out.error = "Complex bulletin source tokens differ, row=" + std::to_string(row);
    const auto owned_token = [&](unsigned at, std::string_view id) -> std::optional<AdmittedGameText> {
        const auto it = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
            return t.id == id && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && t.source_offset == at && t.source_size == t.original_text.size() && t.source_size <= 64;
        });
        if (it == admitted.end() || at + it->source_size >= bank.size()) return std::nullopt;
        for (unsigned i = 0; i < it->source_size; ++i)
            if (byte(*segment, at + i) != static_cast<std::uint8_t>(it->original_text[i])) return std::nullopt;
        const unsigned end = static_cast<unsigned>(at + it->source_size);
        if (at == 0x65c) {
            if (byte(*segment, end) != ' ' || byte(*segment, end + 1U) != 0) return std::nullopt;
        } else if (at == 0xddc || at == 0xdee || at == 0xdf7) {
            if (byte(*segment, end) != 0x16) return std::nullopt;
        } else if (byte(*segment, end) != 0) return std::nullopt;
        return *it;
    };
    std::uint16_t first_segment = *segment, first_offset = *name;
    std::vector<AdmittedGameText> labels;
    if (nested) {
        if (byte(*segment, *name) != 0x1a || byte(*segment, *name + 1U) != 0
            || byte(*segment, *name + 2U) != 0x50 || word(*segment, 0xa0) != 0x65c) return out;
        auto base = owned_token(0x65c, "millennium.dos.solar-generator.name");
        const unsigned mark_at = *name + 3U;
        const unsigned canonical = *name == 0x669 ? 0xddcU : *name == 0x67b ? 0xdeeU : 0xdf7U;
        const auto id = *name == 0x669 ? "millennium.dos.energy.mark-01"
            : *name == 0x67b ? "millennium.dos.energy.mark-03" : "millennium.dos.energy.mark-04";
        auto mark = owned_token(canonical, id);
        if (!base || !mark || mark->original_text.size() != 6 || mark->original_text[0] != ' ') return out;
        for (unsigned i = 0; i < 5; ++i)
            if (byte(*segment, mark_at + i) != static_cast<std::uint8_t>(mark->original_text[i + 1U])) return out;
        if (byte(*segment, mark_at + 5U) != 0) return out;
        ++mark->source_offset; --mark->source_size; mark->original_text.erase(0, 1);
        labels.push_back(*base); labels.push_back(*mark);
    } else if (far) {
        const auto pool = word(cs, 0x114);
        if (!pool || !*pool || byte(*pool, *name) != 0 || word(*segment, 0x14) != 0x3f3)
            return out;
        first_segment = *pool;
        const auto earth = owned_token(0x3f3, "millennium.dos.celestial.04-earth");
        if (!earth) return out;
        labels.push_back(*earth);
    } else {
        const auto pool = word(cs, 0x114);
        // $be7a selects the object-pool segment for a type-one stream.
        // The removed-contact queue can contain an empty name stream.
        if (!pool || !*pool || byte(*pool, *name) != 0) return out;
        first_segment = *pool;
    }
    const unsigned suffix_index = *style >> 8U == 0xff ? 0x157U : *style;
    const unsigned suffix_at = suffix_index == 0x150 ? 0x1c0fU : suffix_index == 0x151 ? 0x1c22U
        : suffix_index == 0x156 ? 0x1c89U : 0x1c9bU;
    const auto suffix_id = suffix_index == 0x150 ? "millennium.dos.f5.research-complete"
        : suffix_index == 0x151 ? "millennium.dos.f5.production-complete"
        : suffix_index == 0x156 ? "millennium.dos.f5.contact-lost" : "millennium.dos.f5.orbit-achieved";
    const auto suffix = owned_token(suffix_at, suffix_id);
    if (!suffix || word(*segment, suffix_index * 2U) != suffix_at) return out;
    labels.push_back(*suffix);
    const bool mcga = vga.current_mode == 0x13;
    const auto bg_word = mcga ? std::optional<std::uint16_t>{byte(driver_segment, 0x25)}
                              : word(driver_segment, 0x068a);
    out.error = "Complex bulletin positioning or background differs, row=" + std::to_string(row);
    if (!bg_word || (!mcga && (*bg_word < 0x0608 || *bg_word > 0x0680 || (*bg_word - 0x0608U) % 8U))) return out;
    const unsigned bg = mcga ? *bg_word : (*bg_word - 0x0608U) / 8U;
    const unsigned colour = row < *cursor ? 14U : 7U;
    unsigned x = 32, y = 48U + row * 8U;
    for (const auto& label : labels) {
        const unsigned width = static_cast<unsigned>(label.source_size) * 16U;
        if (x + width > 640 || y + 8U > 200) return out;
        MillenniumDosF4LabelPresentation::SelectedText cell;
        cell.text = label; cell.x = static_cast<std::uint16_t>(x); cell.y = static_cast<std::uint16_t>(y);
        cell.width = cell.visible_width = static_cast<std::uint16_t>(width);
        cell.height = 8; cell.foreground_index = static_cast<std::uint8_t>(colour);
        cell.background_index = static_cast<std::uint8_t>(bg); cell.complete = true;
        for (unsigned dy = 0; dy < 8; ++dy) for (unsigned dx = 0; dx < width; ++dx) {
            if (mcga) {
                const auto p = initial.read_dos_owned_byte(0xa000,
                    static_cast<std::uint16_t>((y + dy) * 320U + (x + dx) / 2U));
                if (!p) return out;
                cell.background_pixels.push_back(*p);
                continue;
            }
            std::uint8_t pixel = 0;
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto p = initial.read_byte({NativeRuntimeAddressSpace::ega_planar,
                    static_cast<std::uint16_t>(plane), (y + dy) * 80U + (x + dx) / 8U});
                if (!p) return out;
                pixel |= static_cast<std::uint8_t>(((*p >> (7U - ((x + dx) % 8U))) & 1U) << plane);
            }
            cell.background_pixels.push_back(pixel);
        }
        out.cells.push_back(std::move(cell)); x += width;
        // The nested SolaGen stream includes a trailing space.
        if (nested && out.cells.size() == 1) x += 16U;
    }
    auto memory = initial;
    NativeRuntimeEffectBatch setup{"millennium-complex-bulletin-position-" + std::to_string(memory.revision()), true, {}};
    setup.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x011e},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, colour});
    try {
        if (mcga) {
            const auto c = step_millennium_dos_mcga_analysis_text(game, driver, initial, vga,
                cs, driver_segment, 4, colour);
            const auto p = step_millennium_dos_mcga_analysis_text(game, driver, initial, vga,
                cs, driver_segment, 3, static_cast<std::uint16_t>(((6U + row) << 8U) | 2U));
            if (!c.accepted || !p.accepted) { out.error = "Complex MCGA bulletin driver differs"; return out; }
            setup.effects.clear();
            for (const auto* batch : {&c.effects, &p.effects}) for (auto effect : batch->effects) {
                effect.order = setup.effects.size() + 1U; setup.effects.push_back(effect);
            }
        } else {
            MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
                {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
            const auto cursor_word = static_cast<std::uint16_t>((6U + row) * 640U + 4U);
            const auto c = session.observe_call({1, driver_segment, session.profile().handler_offsets[4], 4,
                static_cast<std::uint8_t>(colour), 0});
            const auto p = session.observe_call({2, driver_segment, session.profile().handler_offsets[3], 3, 0, cursor_word});
            for (const auto* call : {&c, &p}) for (const auto& w : call->writes)
                setup.effects.push_back({setup.effects.size() + 1U, {NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                    w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, w.value});
        }
        if (!memory.apply(setup).accepted) return out;
        auto stream = prior;
        const auto draw_stream = [&](std::uint16_t seg, std::uint16_t at) {
            stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
            stream.helper_segment = seg; stream.helper_offset = at;
            stream.remaining = 1; stream.stream_call_depth = 0;
            for (unsigned step = 0; step < 128; ++step) {
                const auto op = memory.read_dos_owned_byte(stream.helper_segment, stream.helper_offset);
                if (!op) { out.error = "Complex bulletin stream is unowned"; return false; }
                if (!*op && !stream.stream_call_depth) {
                    NativeRuntimeEffectBatch ret{"millennium-complex-bulletin-stream-return-"
                        + std::to_string(memory.revision()), true, {
                        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(stream.helper_offset + 1U)},
                        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                            NativeRuntimeByteOrder::little_endian, stream.helper_segment}}};
                    return memory.apply(ret).accepted;
                }
                const auto next = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
                if (!next.accepted) { out.error = "Complex bulletin stream: " + next.error; return false; }
                if (!next.effects.effects.empty() && !memory.apply(next.effects).accepted) {
                    out.error = "Complex bulletin stream effects rejected"; return false;
                }
                stream = next.checkpoint;
            }
            return false;
        };
        if (!draw_stream(first_segment, first_offset)) return out;
        if (far && !draw_stream(*segment, 0x3f3)) return out;
        if (!draw_stream(*segment, static_cast<std::uint16_t>(suffix_at))) return out;
        out.checkpoint = prior; out.checkpoint.bulletin_record_row = static_cast<std::uint8_t>(row);
        out.checkpoint.bulletin_record_phase = 0; out.checkpoint.next_instruction = 0xbea0;
        out.checkpoint.next_target = 0; out.checkpoint.helper_segment = out.checkpoint.helper_offset = 0;
        out.checkpoint.remaining = 0;
        out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

} // namespace eon

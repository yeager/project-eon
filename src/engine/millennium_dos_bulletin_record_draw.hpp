#pragma once

#include "engine/millennium_dos_bulletin_record_plan.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_f4_label_presentation.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

enum class MillenniumDosBulletinRecordPhase { name, suffix, complete };

struct MillenniumDosBulletinRecordDraw {
    MillenniumDosPostGxSequenceResult step;
    MillenniumDosBulletinRecordPhase phase = MillenniumDosBulletinRecordPhase::name;
};

// $be49 sets the colour through $06c3, then $073c positions the text
// driver. The caller must commit these effects before drawing the stream.
[[nodiscard]] inline MillenniumDosBulletinRecordDraw begin_millennium_dos_bulletin_record_draw(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    std::span<const AdmittedGameText> admitted, unsigned row) {
    MillenniumDosBulletinRecordDraw out;
    auto& result = out.step;
    result.error = "Bulletin row requires the owned EGA text driver and source record";
    const auto plan = plan_millennium_dos_bulletin_record(game, prior, memory, admitted, row);
    if (vga.current_mode == 0x13) {
        if (!plan.accepted || !driver_segment || vga.generation != prior.generation) return out;
        const auto colour = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga,
            prior.game_segment, driver_segment, 4, plan.colour);
        const auto position = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga,
            prior.game_segment, driver_segment, 3, plan.position);
        if (!colour.accepted || !position.accepted) return out;
        result.effects = {"millennium-mcga-bulletin-row-" + std::to_string(memory.revision()), true, {}};
        for (const auto* batch : {&colour.effects, &position.effects})
            for (auto effect : batch->effects) {
                effect.order = result.effects.effects.size() + 1U;
                result.effects.effects.push_back(effect);
            }
        result.checkpoint = prior;
        auto& next = result.checkpoint;
        if (plan.empty) {
            next.helper_segment = next.helper_offset = next.remaining = 0;
            next.next_instruction = 0xbea2; next.next_target = 0;
            out.phase = MillenniumDosBulletinRecordPhase::complete;
        } else {
            next.helper_segment = plan.bank; next.helper_offset = plan.name_offset;
            next.next_instruction = 0x067b; next.next_target = 0x05f7; next.remaining = 1;
        }
        result.accepted = true; result.error.clear(); return out;
    }
    if (!plan.accepted || !driver_segment || driver.size() != 2040
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || vga.generation != prior.generation || !vga.function_zero_complete
        || vga.original_bios_observed || vga.current_mode != 0x0e) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    if (byte(0, 0x024c) != 0 || byte(0, 0x024d) != 0
        || byte(0, 0x024e) != static_cast<std::uint8_t>(driver_segment)
        || byte(0, 0x024f) != static_cast<std::uint8_t>(driver_segment >> 8U)
        || byte(prior.game_segment, 0xda05) != 4
        || byte(prior.game_segment, 0x05c8) != 0) return out;
    for (const auto& [start, count] : {std::pair{0x06c3U, 0x18U}, {0x073cU, 0x42U},
             {0x04efU, 0x4bU}, {0x0131U, 13U}, {0x05f7U, 27U}, {0x0666U, 28U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return out;
    for (unsigned i = 0; i < 31; ++i) if (byte(driver_segment, i) != driver[i]) return out;
    for (unsigned i = 0x27; i < 0x3b; ++i) if (byte(driver_segment, i) != driver[i]) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto colour_handler = session.profile().handler_offsets[4];
        const auto position_handler = session.profile().handler_offsets[3];
        for (const auto handler : {colour_handler, position_handler}) {
            if (handler + 17U > driver.size()) return out;
            for (unsigned i = 0; i < 17; ++i)
                if (byte(driver_segment, handler + i) != driver[handler + i]) return out;
        }
        const auto cursor = static_cast<std::uint16_t>((plan.position >> 8U) * 640U
            + (plan.position & 0xffU) * 2U);
        const auto colour = session.observe_call({1, driver_segment, colour_handler, 4, plan.colour, 0});
        const auto position = session.observe_call({2, driver_segment, position_handler, 3, 0, cursor});
        result.effects = {"millennium-bulletin-row-position-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t seg, std::uint16_t at, MemoryTransferElementWidth width,
                             std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        put(prior.game_segment, 0x011e, MemoryTransferElementWidth::byte, plan.colour);
        for (const auto* call : {&colour, &position}) for (const auto& w : call->writes)
            put(w.segment, w.offset, w.width_bytes == 1 ? MemoryTransferElementWidth::byte
                : MemoryTransferElementWidth::word, w.value);
        result.checkpoint = prior;
        auto& next = result.checkpoint;
        if (plan.empty) {
            // Even an empty record executes $06c3 and $073c before $bea2.
            next.helper_segment = next.helper_offset = 0;
            next.next_instruction = 0xbea2; next.next_target = 0; next.remaining = 0;
            out.phase = MillenniumDosBulletinRecordPhase::complete;
        } else {
            next.helper_segment = plan.bank; next.helper_offset = plan.name_offset;
            next.next_instruction = 0x067b; next.next_target = 0x05f7; next.remaining = 1;
        }
        result.accepted = true; result.error.clear(); return out;
    } catch (const std::exception& e) { result.error = e.what(); return out; }
}

// Capture the original pixels before the first glyph. Detached cells allow
// the host to localize each admitted stream without changing native memory.
[[nodiscard]] inline std::optional<std::array<MillenniumDosF4LabelPresentation::SelectedText, 2>>
capture_millennium_dos_bulletin_record_text(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::span<const AdmittedGameText> admitted, std::uint16_t driver_segment, unsigned row,
    bool mcga = false) {
    const auto plan = plan_millennium_dos_bulletin_record(game, prior, memory, admitted, row);
    if (!plan.accepted || plan.empty || !plan.name || !plan.suffix || !driver_segment) return std::nullopt;
    const auto lo = memory.read_dos_owned_byte(driver_segment, mcga ? 0x0025 : 0x068a);
    const auto hi = mcga ? std::optional<std::uint8_t>{0}
                         : memory.read_dos_owned_byte(driver_segment, 0x068b);
    if (!lo || !hi) return std::nullopt;
    const unsigned bg = *lo | (static_cast<unsigned>(*hi) << 8U);
    if (!mcga && (bg < 0x0608 || bg > 0x0680 || (bg - 0x0608U) % 8U)) return std::nullopt;
    const unsigned background = mcga ? *lo : (bg - 0x0608U) / 8U;
    const unsigned x = (plan.position & 0xffU) * 16U, y = (plan.position >> 8U) * 8U;
    if (x + (plan.name->source_size + plan.suffix->source_size) * 16U > 640U || y + 8U > 200U)
        return std::nullopt;
    std::array<MillenniumDosF4LabelPresentation::SelectedText, 2> cells;
    unsigned left = x;
    for (unsigned n = 0; n < cells.size(); ++n) {
        const auto& token = n ? *plan.suffix : *plan.name;
        auto& cell = cells[n];
        cell.text = token; cell.x = static_cast<std::uint16_t>(left); cell.y = static_cast<std::uint16_t>(y);
        cell.width = static_cast<std::uint16_t>(token.source_size * 16U); cell.height = 8;
        cell.foreground_index = plan.colour; cell.background_index = static_cast<std::uint8_t>(background);
        for (unsigned dy = 0; dy < 8; ++dy) for (unsigned dx = 0; dx < cell.width; ++dx) {
            if (mcga) {
                const auto pixel = memory.read_dos_owned_byte(0xa000,
                    static_cast<std::uint16_t>((y + dy) * 320U + (left + dx) / 2U));
                if (!pixel) return std::nullopt;
                cell.background_pixels.push_back(*pixel);
                continue;
            }
            const unsigned at = (y + dy) * 80U + (left + dx) / 8U;
            std::uint8_t pixel = 0;
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto value = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                    static_cast<std::uint16_t>(plane), at});
                if (!value) return std::nullopt;
                pixel |= static_cast<std::uint8_t>(((*value >> (7U - ((left + dx) % 8U))) & 1U) << plane);
            }
            cell.background_pixels.push_back(pixel);
        }
        left += cell.width;
    }
    return cells;
}

// Draw only admitted printable bytes. The two terminators return to
// different callers: the name is a direct $05f7 call, the suffix is $0666.
[[nodiscard]] inline MillenniumDosBulletinRecordDraw advance_millennium_dos_bulletin_record_draw(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    std::span<const AdmittedGameText> admitted, unsigned row, MillenniumDosBulletinRecordPhase phase) {
    MillenniumDosBulletinRecordDraw out;
    out.phase = phase;
    auto& result = out.step;
    result.error = "Bulletin glyph requires the owned row stream";
    const auto plan = plan_millennium_dos_bulletin_record(game, prior, memory, admitted, row);
    if (!plan.accepted || plan.empty || phase == MillenniumDosBulletinRecordPhase::complete
        || prior.next_instruction != 0x067b || prior.next_target != 0x05f7 || prior.remaining != 1
        || prior.helper_segment != plan.bank || prior.stream_call_depth) return out;
    const auto& token = phase == MillenniumDosBulletinRecordPhase::name ? plan.name : plan.suffix;
    const auto start = phase == MillenniumDosBulletinRecordPhase::name ? plan.name_offset : plan.suffix_offset;
    if (!token || prior.helper_offset < start
        || static_cast<unsigned>(prior.helper_offset) > start + token->source_size) return out;
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = memory.read_dos_owned_byte(driver_segment, at);
        const auto hi = memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const unsigned preceding = phase == MillenniumDosBulletinRecordPhase::suffix
        ? static_cast<unsigned>(plan.name->source_size) : 0U;
    const unsigned glyph_index = preceding + prior.helper_offset - start;
    const bool mcga = vga.current_mode == 0x13;
    const unsigned cursor = (plan.position >> 8U) * (mcga ? 2560U : 640U)
        + (plan.position & 0xffU) * (mcga ? 8U : 2U) + glyph_index * (mcga ? 8U : 2U);
    if (!driver_segment || word(0x0020) != cursor
        || (mcga ? memory.read_dos_owned_byte(driver_segment, 0x0024) != plan.colour
                 : word(0x0688) != 0x0608U + plan.colour * 8U)
        || memory.read_dos_owned_byte(prior.game_segment, 0x05c8) != 0) return out;
    const auto byte = memory.read_dos_owned_byte(plan.bank, prior.helper_offset);
    if (!byte) return out;
    if (*byte) {
        if (*byte < 0x20 || *byte >= 0x7f) return out;
        result = advance_millennium_dos_post_gx_stream(game, prior, memory, driver, driver_segment, &vga);
        return out;
    }
    result.effects = {"millennium-bulletin-row-return-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05ca},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(prior.helper_offset + 1U)},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05cc},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, plan.bank}}};
    result.checkpoint = prior;
    if (phase == MillenniumDosBulletinRecordPhase::name) {
        // $be90 tests the high byte of the record's style word. The
        // admitted $0150/$0151 styles both take the $be9d suffix call.
        result.checkpoint.helper_offset = plan.suffix_offset;
        result.checkpoint.ax = plan.style;
        result.effects.effects.push_back({3,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05c8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
        out.phase = MillenniumDosBulletinRecordPhase::suffix;
    } else {
        result.checkpoint.helper_segment = result.checkpoint.helper_offset = 0;
        result.checkpoint.remaining = 0;
        result.checkpoint.next_instruction = 0xbea0; result.checkpoint.next_target = 0;
        out.phase = MillenniumDosBulletinRecordPhase::complete;
    }
    result.accepted = true; result.error.clear(); return out;
}

} // namespace eon

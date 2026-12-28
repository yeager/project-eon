#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_f4_selected_text.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"
#include "engine/millennium_dos_f4_label_presentation.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "data/sha256.hpp"

namespace eon {

enum class MillenniumDosAnalysisCallKind { position, foreground, background, bank, decimal_byte };
struct MillenniumDosAnalysisCall {
    MillenniumDosAnalysisCallKind kind;
    std::uint16_t argument;
    std::uint16_t bank_offset = 0;
};
struct MillenniumDosAnalysisShortPlan {
    bool accepted = false;
    std::string error;
    std::vector<MillenniumDosAnalysisCall> calls;
    std::uint16_t return_instruction = 0;
};

// $7e56–$7ea4. The calls are a plan only. In particular $068a is a
// text-bank lookup, and each bank stream must execute before the next call.
// The diagram branch and unowned data remain explicit boundaries.
[[nodiscard]] inline MillenniumDosAnalysisShortPlan plan_millennium_dos_analysis_short(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t segment, std::uint16_t instruction, bool mcga = false) {
    MillenniumDosAnalysisShortPlan out;
    out.error = "Analysis requires the owned $7e56 caller and English bank";
    if (!segment || instruction != 0x7e56 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x7e56U, 0x50U}, {0x7c20U, 12U},
             {0x068aU, 0x1cU}, {0x06dcU, 0x3fU}, {0x073cU, 0x42U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(segment, start + i) != game[start - 0x100U + i]) return out;
    const auto record = word(segment, 0xda20), bank_segment = word(segment, 0x0116);
    if (record != 0x12cc || !bank_segment || !*bank_segment || byte(segment, 0xda05) != (mcga ? 1 : 4)) return out;
    const auto index = word(segment, *record + 0x2eU);
    if (!index) { out.error = "Analysis record field is not owned"; return out; }
    const auto add_bank = [&](std::uint16_t id) {
        // Only these visible streams have admitted localization keys.
        if (id != 0xbf && id != 0xd5 && id != 0x43 && id != 0x45 && id != 0x47) return false;
        if (static_cast<unsigned>(id) * 2U + 1U >= bank.size()) return false;
        const auto offset = static_cast<std::uint16_t>(bank[id * 2U] | (static_cast<unsigned>(bank[id * 2U + 1U]) << 8U));
        if (word(*bank_segment, id * 2U) != offset || offset >= bank.size()) return false;
        unsigned pos = offset;
        for (unsigned n = 0; n < 64 && pos < bank.size(); ++n) {
            const auto op = bank[pos];
            if (byte(*bank_segment, pos) != op) return false;
            ++pos;
            if (!op) { out.calls.push_back({MillenniumDosAnalysisCallKind::bank, id, offset}); return true; }
            const unsigned extra = op == 0x10 || op == 0x11 ? 1U : op == 0x16 ? 2U : 0U;
            for (unsigned j = 0; j < extra; ++j, ++pos)
                if (pos >= bank.size() || byte(*bank_segment, pos) != bank[pos]) return false;
        }
        return false;
    };
    using K = MillenniumDosAnalysisCallKind;
    out.calls = {{K::position, 0x0c10}, {K::background, 0x32}, {K::foreground, 0}};
    if (!*index) {
        if (!add_bank(0xbf)) { out.calls.clear(); out.error = "Analysis empty label bank is not owned"; return out; }
    } else {
        // $7c20 computes BX=$281c+AX-1 without multiplying AX.
        const unsigned base = 0x281cU + *index - 1U;
        if (base + 7U > 0xffffU) { out.calls.clear(); return out; }
        const auto label = word(segment, base + 2U);
        const auto progress = byte(segment, base + 7U);
        if (!label || !progress || *progress >= 100U) {
            out.calls.clear(); out.error = "Analysis diagram or unowned data is outside the short branch"; return out;
        }
        if (!add_bank(*label & 0xffU) || !add_bank(0xd5)) {
            out.calls.clear(); out.error = "Analysis label or progress bank is not owned"; return out;
        }
        out.calls.push_back({K::decimal_byte, *progress});
    }
    out.return_instruction = 0x7f6a;
    out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosAnalysisDigits {
    bool accepted = false;
    std::array<std::uint8_t, 2> glyphs{};
};

// $0700 divides by ten, $0715 suppresses a leading zero according to
// $06db, and $070c clears that flag before the final digit. The caller
// executes the glyphs in order and commits the flag write separately.
[[nodiscard]] inline MillenniumDosAnalysisDigits plan_millennium_dos_analysis_digits(
    const NativeRuntimeMemory& memory, std::uint16_t segment, std::uint8_t value) {
    MillenniumDosAnalysisDigits out;
    const auto flag = memory.read_dos_owned_byte(segment, 0x06db);
    if (!segment || value >= 100 || !flag) return out;
    const unsigned tens = value / 10U;
    out.glyphs = {static_cast<std::uint8_t>(tens ? '0' + tens : (*flag ? '0' : ' ')),
        static_cast<std::uint8_t>('0' + value % 10U)};
    out.accepted = true;
    return out;
}

struct MillenniumDosAnalysisGlyph {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
};

[[nodiscard]] inline MillenniumDosAnalysisGlyph set_millennium_dos_analysis_color(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, std::uint16_t segment, std::uint16_t driver_segment,
    bool background, std::uint8_t color) {
    MillenniumDosAnalysisGlyph out;
    out.error = "Analysis colour requires owned EG6 state";
    if (!segment || !driver_segment || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2040 || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || memory.read_dos_owned_byte(0, 0x024c) != 0 || memory.read_dos_owned_byte(0, 0x024d) != 0
        || memory.read_dos_owned_byte(0, 0x024e) != static_cast<std::uint8_t>(driver_segment)
        || memory.read_dos_owned_byte(0, 0x024f) != static_cast<std::uint8_t>(driver_segment >> 8U)) return out;
    for (unsigned i = 0; i < 12; ++i)
        if (memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(0x06c3U + i)) != game[0x5c3U + i]) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto ah = static_cast<std::uint8_t>(background ? 5 : 4);
        const auto handler = session.profile().handler_offsets[ah];
        for (unsigned i = 0; i < 17 && handler + i < driver.size(); ++i)
            if (memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(handler + i)) != driver[handler + i]) return out;
        const auto call = session.observe_call({1, driver_segment, handler, ah, color, 0, 0, 0});
        out.effects = {"millennium-analysis-color-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, loc, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        put({NativeRuntimeAddressSpace::dos_segmented, segment, background ? 0x011fU : 0x011eU},
            MemoryTransferElementWidth::byte, color);
        for (const auto& w : call.writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
            w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

// Draw a single numeric glyph through the original EG6 handler. The caller
// executes the planned glyphs in order and commits the port writes per glyph.
[[nodiscard]] inline MillenniumDosAnalysisGlyph draw_millennium_dos_analysis_digit(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t segment, std::uint16_t driver_segment, std::uint8_t glyph, bool research_marker = false,
    bool opaque = false) {
    MillenniumDosAnalysisGlyph out;
    out.error = "Analysis digit requires owned EG6 state";
    if (!segment || !driver_segment || (research_marker ? glyph != ',' : (glyph != ' ' && (glyph < '0' || glyph > '9')))
        || game.size() != 54391 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2040 || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed) return out;
    constexpr unsigned required = (1U << 1U) | (1U << 5U) | (1U << 8U);
    if (vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (vga.ega_mode_graphics_controller_known_mask & required) != required
        || vga.ega_mode_graphics_controller_registers[1] || (vga.ega_mode_graphics_controller_registers[5] & 3U)
        || vga.ega_mode_graphics_controller_registers[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto matches = [&](std::uint16_t seg, unsigned at, std::span<const std::uint8_t> expected) {
        for (std::size_t i = 0; i < expected.size(); ++i)
            if (byte(seg, at + static_cast<unsigned>(i)) != expected[i]) return false;
        return true;
    };
    if (byte(segment, 0x05c8) != (opaque ? 0 : 1) || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment
        || !matches(segment, 0x077e, game.subspan(0x67e, 0x3f))
        || !matches(driver_segment, 0, driver.first(31))
        || !matches(driver_segment, 0x27, driver.subspan(0x27, 20))) return out;
    const auto cursor = word(driver_segment, 0x20), page = word(driver_segment, 0x22);
    const auto fg = word(driver_segment, 0x688), bg = word(driver_segment, 0x68a);
    if (!cursor || *cursor > 15438 || !page || !fg || !bg || *fg < 0x608 || *fg > 0x680
        || (*fg - 0x608U) % 8U || (*bg != 0x798
            && (*bg < 0x608 || *bg > 0x680 || (*bg - 0x608U) % 8U))) return out;
    const unsigned source = 0x58U + (glyph - 0x20U) * 16U;
    if (source + 16U > driver.size() || !matches(driver_segment, source, driver.subspan(source, 16))) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto handler = session.profile().handler_offsets[opaque ? 1 : 2];
        if (handler + 17U > driver.size() || !matches(driver_segment, handler, driver.subspan(handler, 17))) return out;
        MillenniumDosInt93EgaDrawObservation draw;
        draw.sequence = 1; draw.handler_segment = driver_segment; draw.handler_offset = handler;
        draw.ah = opaque ? 1 : 2; draw.al = glyph; draw.cursor_word = *cursor;
        for (unsigned plane = 0; plane < 4; ++plane) {
            const auto f = word(driver_segment, *fg + plane * 2U), b = word(driver_segment, *bg + plane * 2U);
            if (!f || !b) return out;
            draw.foreground_plane_words[plane] = *f; draw.background_plane_words[plane] = *b;
        }
        for (unsigned row = 0; !opaque && row < 8; ++row) {
            const unsigned at = *cursor + row * 80U;
            const auto lo = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at});
            const auto hi = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at + 1U});
            if (!lo || !hi) return out;
            draw.read_plane0_words[row] = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        }
        const auto rendered = session.observe_ega_draw(draw);
        out.effects = {"millennium-analysis-digit-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, loc, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& w : rendered.driver_writes)
            put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
        for (const auto& w : rendered.plane_writes)
            put({NativeRuntimeAddressSpace::ega_planar, w.plane, w.offset}, MemoryTransferElementWidth::word, w.value);
        out.ports = rendered.port_writes;
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

struct MillenniumDosAnalysisStep {
    MillenniumDosPostGxSequenceResult sequence;
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
};

// Each step represents one owned call or one text operation. The caller
// commits the effects and VGA port writes together before the next step.
[[nodiscard]] inline MillenniumDosAnalysisStep advance_millennium_dos_analysis_short(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosAnalysisStep out;
    auto& r = out.sequence;
    r.error = "Analysis continuation lacks its owned call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_analysis_panel || !prior.map_navigation) return out;
    auto next = prior;
    const bool mcga = vga.function_zero_complete && vga.current_mode == 0x13 && !vga.original_bios_observed;
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto finish = [&]() {
        r.checkpoint = next; r.accepted = true; r.error.clear();
    };
    r.effects = {"millennium-analysis-step-" + std::to_string(memory.revision()), true, {}};
    if (!prior.analysis_phase && prior.next_instruction == 0x7e56 && !prior.next_target) {
        const auto plan = plan_millennium_dos_analysis_short(game, bank, memory, prior.game_segment, 0x7e56, mcga);
        if (!plan.accepted) { r.error = plan.error; return out; }
        next.analysis_short = plan.calls.size() == 6;
        const unsigned n = next.analysis_short ? 2U : 1U;
        for (unsigned i = 0; i < n; ++i) {
            next.analysis_indices[i] = plan.calls[3U + i].argument;
            next.analysis_offsets[i] = plan.calls[3U + i].bank_offset;
        }
        if (next.analysis_short) next.analysis_value = static_cast<std::uint8_t>(plan.calls[5].argument);
        const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0x0116);
        const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0x0117);
        if (!lo || !hi) return out;
        next.helper_segment = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        next.analysis_phase = 1; next.next_instruction = 0x7e5c; next.next_target = 0x073c;
        finish(); return out;
    }
    if (prior.analysis_phase == 1 && prior.next_instruction == 0x7e5c && prior.next_target == 0x073c) {
        const auto mcga_step = mcga ? step_millennium_dos_mcga_analysis_text(game,driver,memory,vga,
            prior.game_segment,driver_segment,3,0x0c10) : MillenniumDosMcgaAnalysisTextStep{};
        if (mcga) {
            if (!mcga_step.accepted) { r.error=mcga_step.error; return out; }
            r.effects=mcga_step.effects;
        } else {
        const auto step = position_millennium_dos_f4_selected_text(game, driver, memory,
            prior.game_segment, driver_segment, 0x0c10, true);
        if (!step.accepted) { r.error = step.error; return out; }
        r.effects = step.effects;
        }
        next.analysis_phase = 2; next.next_instruction = 0x7e61; next.next_target = 0x06cf;
    } else if ((prior.analysis_phase == 2 && prior.next_instruction == 0x7e61 && prior.next_target == 0x06cf)
        || (prior.analysis_phase == 3 && prior.next_instruction == 0x7e66 && prior.next_target == 0x06c3)) {
        const bool background = prior.analysis_phase == 2;
        if (mcga) {
            const auto step=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga,
                prior.game_segment,driver_segment,background ? 5 : 4,background ? 0x32 : 0);
            if (!step.accepted) { r.error=step.error; return out; }
            r.effects=step.effects;
        } else {
        const auto step = set_millennium_dos_analysis_color(game, driver, memory, prior.game_segment,
            driver_segment, background, background ? 0x32 : 0);
        if (!step.accepted) { r.error = step.error; return out; }
        r.effects = step.effects;
        }
        if (background) {
            next.analysis_phase = 3; next.next_instruction = 0x7e66; next.next_target = 0x06c3;
        } else {
            next.analysis_phase = 4; next.next_instruction = prior.analysis_short ? 0x7e97 : 0x7e7e;
            next.next_target = 0x068a;
        }
    } else if ((prior.analysis_phase == 4 || prior.analysis_phase == 5) && prior.next_target == 0x068a) {
        const unsigned n = prior.analysis_phase - 4U;
        if (n && !prior.analysis_short) return out;
        put(0x05c8, MemoryTransferElementWidth::byte, 1);
        next.helper_offset = prior.analysis_offsets[n]; next.next_instruction = 0x069f; next.next_target = 0x05f7;
    } else if ((prior.analysis_phase == 4 || prior.analysis_phase == 5)
        && prior.next_instruction == 0x069f && prior.next_target == 0x05f7) {
        const unsigned n = prior.analysis_phase - 4U;
        const auto op = memory.read_dos_owned_byte(prior.helper_segment, prior.helper_offset);
        if (!op) return out;
        if (*op == 0x16) {
            const auto lo = memory.read_dos_owned_byte(prior.helper_segment, static_cast<std::uint16_t>(prior.helper_offset + 1U));
            const auto hi = memory.read_dos_owned_byte(prior.helper_segment, static_cast<std::uint16_t>(prior.helper_offset + 2U));
            if (!lo || !hi) return out;
            const auto pos = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            if (mcga) {
                const auto step=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga,
                    prior.game_segment,driver_segment,3,pos);
                if (!step.accepted) { r.error=step.error; return out; }
                r.effects=step.effects;
            } else {
            const auto step = position_millennium_dos_f4_selected_text(game, driver, memory,
                prior.game_segment, driver_segment, pos, true);
            if (!step.accepted) { r.error = step.error; return out; }
            r.effects = step.effects;
            }
            next.helper_offset += 3;
        } else if (*op == 0x0d) {
            ++next.helper_offset; // $077e returns immediately for control characters.
        } else {
            if (mcga) {
                if (*op>=0x20 && !prior.analysis_drawn[n]) {
                    const auto color=memory.read_dos_owned_byte(driver_segment,0x24);
                    if (!color || *color>15) { r.error="MCGA analysis label colour is outside presentation"; return out; }
                    next.analysis_color[n]=*color;
                    const unsigned width=prior.analysis_indices[n]==0xbf ? 64U
                        : prior.analysis_indices[n]==0x43 ? 112U
                        : prior.analysis_indices[n]==0x45 ? 160U
                        : prior.analysis_indices[n]==0x47 ? 144U : 208U;
                    const unsigned y=prior.analysis_indices[n]==0xd5 ? 104U : 96U;
                    std::vector<std::uint8_t> pixels;
                    pixels.reserve(width*8U);
                    for(unsigned row=0;row<8;++row) for(unsigned x=0;x<width/2U;++x) {
                        const auto pixel=memory.read_dos_owned_byte(0xa000,
                            static_cast<std::uint16_t>((y+row)*320U+128U+x));
                        if (!pixel) { pixels.clear(); break; }
                        pixels.push_back(*pixel); pixels.push_back(*pixel);
                    }
                    if(pixels.size()==width*8U) next.analysis_background[n]=std::move(pixels);
                }
                const auto step=step_millennium_dos_mcga_analysis_bank(game,bank,driver,memory,vga,
                    prior.game_segment,prior.helper_segment,driver_segment,prior.analysis_indices[n],prior.helper_offset);
                if (!step.accepted) { r.error=step.error; return out; }
                r.effects=step.effects; next.helper_offset=step.next_offset;
                if (*op>=0x20) ++next.analysis_drawn[n];
                if (step.complete) {
                    put(0x05ca,MemoryTransferElementWidth::word,step.next_offset);
                    put(0x05cc,MemoryTransferElementWidth::word,prior.helper_segment);
                    if (!n && prior.analysis_short) {
                        next.analysis_phase=5; next.next_instruction=0x7e9d; next.next_target=0x068a;
                    } else if (prior.analysis_short) {
                        next.analysis_phase=6; next.next_instruction=0x0700; next.next_target=0;
                    } else {
                        next.analysis_phase=8; next.next_instruction=0x7f6a; next.next_target=0;
                    }
                }
                finish(); return out;
            }
            if (*op >= 0x20 && !prior.analysis_drawn[n]) {
                const auto lo = memory.read_dos_owned_byte(driver_segment, 0x0688);
                const auto hi = memory.read_dos_owned_byte(driver_segment, 0x0689);
                if (!lo || !hi) return out;
                const unsigned table = *lo | (static_cast<unsigned>(*hi) << 8U);
                if (table < 0x608 || table > 0x680 || (table - 0x608U) % 8U) return out;
                std::uint8_t color = 0;
                for (unsigned plane = 0; plane < 4; ++plane) {
                    const auto a = memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(table + 2U * plane));
                    const auto b = memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(table + 2U * plane + 1U));
                    if (!a || !b || !((*a == 0 && *b == 0) || (*a == 255 && *b == 255))) return out;
                    if (*a) color |= static_cast<std::uint8_t>(1U << plane);
                }
                next.analysis_color[n] = color;
                // Capture the owned preimage before the first native glyph.
                // A missing plane leaves presentation unavailable without
                // changing the native drawing contract.
                const unsigned width = prior.analysis_indices[n] == 0xbf ? 64U
                    : prior.analysis_indices[n] == 0x43 ? 112U
                    : prior.analysis_indices[n] == 0x45 ? 160U
                    : prior.analysis_indices[n] == 0x47 ? 144U : 208U;
                const unsigned y = prior.analysis_indices[n] == 0xd5 ? 104U : 96U;
                std::vector<std::uint8_t> pixels;
                pixels.reserve(width * 8U);
                for (unsigned row = 0; row < 8; ++row) {
                    for (unsigned col = 0; col < width / 8U; ++col) {
                        std::array<std::optional<std::uint8_t>, 4> planes;
                        for (unsigned plane = 0; plane < 4; ++plane)
                            planes[plane] = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                                static_cast<std::uint16_t>(plane), (y + row) * 80U + 32U + col});
                        if (!std::ranges::all_of(planes, [](const auto& p) { return p.has_value(); })) {
                            pixels.clear(); break;
                        }
                        for (unsigned bit = 0; bit < 8; ++bit) {
                            std::uint8_t color_index = 0;
                            for (unsigned plane = 0; plane < 4; ++plane)
                                color_index |= static_cast<std::uint8_t>(((*planes[plane] >> (7U - bit)) & 1U) << plane);
                            pixels.push_back(color_index);
                        }
                    }
                    if (pixels.empty()) break;
                }
                if (pixels.size() == width * 8U) next.analysis_background[n] = std::move(pixels);
            }
            const auto step = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga,
                prior.game_segment, prior.helper_segment, driver_segment, prior.analysis_indices[n],
                prior.helper_offset, true);
            if (!step.accepted) { r.error = step.error; return out; }
            r.effects = step.effects; out.ports = step.ports; next.helper_offset = step.next_offset;
            if (*op >= 0x20) ++next.analysis_drawn[n];
            if (step.complete) {
                put(0x05ca, MemoryTransferElementWidth::word, step.next_offset);
                put(0x05cc, MemoryTransferElementWidth::word, prior.helper_segment);
                if (!n && prior.analysis_short) {
                    next.analysis_phase = 5; next.next_instruction = 0x7e9d; next.next_target = 0x068a;
                } else if (prior.analysis_short) {
                    next.analysis_phase = 6; next.next_instruction = 0x0700; next.next_target = 0;
                } else {
                    next.analysis_phase = 8; next.next_instruction = 0x7f6a; next.next_target = 0;
                }
            }
        }
    } else if ((prior.analysis_phase == 6 || prior.analysis_phase == 7)
        && prior.next_instruction == 0x0700 && !prior.next_target && prior.analysis_short) {
        const auto digits = plan_millennium_dos_analysis_digits(memory, prior.game_segment, prior.analysis_value);
        if (!digits.accepted) return out;
        if (mcga) {
            const auto step=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga,
                prior.game_segment,driver_segment,2,digits.glyphs[prior.analysis_phase-6U]);
            if (!step.accepted) { r.error=step.error; return out; }
            r.effects=step.effects;
        } else {
        const auto step = draw_millennium_dos_analysis_digit(game, driver, memory, vga, prior.game_segment,
            driver_segment, digits.glyphs[prior.analysis_phase - 6U]);
        if (!step.accepted) { r.error = step.error; return out; }
        r.effects = step.effects; out.ports = step.ports;
        }
        if (prior.analysis_phase == 6) {
            put(0x06db, MemoryTransferElementWidth::byte, 0);
            next.analysis_phase = 7;
        } else {
            next.analysis_phase = 8; next.next_instruction = 0x7f6a;
        }
    } else return out;
    finish(); return out;
}

[[nodiscard]] inline MillenniumDosF4LabelPresentation millennium_dos_analysis_presentation(
    const MillenniumDosPostGxSequenceCheckpoint& sequence, std::span<const AdmittedGameText> admitted) {
    MillenniumDosF4LabelPresentation view;
    view.generation = sequence.generation;
    for (unsigned n = 0; n < 2; ++n) {
        if (!sequence.analysis_drawn[n] || sequence.analysis_color[n] > 15) continue;
        const auto id = sequence.analysis_indices[n];
        const char* key = id == 0xbf ? "millennium.dos.analysis.none"
            : id == 0xd5 ? "millennium.dos.analysis.progress"
            : id == 0x43 ? "millennium.dos.research-project.grazer"
            : id == 0x45 ? "millennium.dos.research-project.waverider"
            : id == 0x47 ? "millennium.dos.research-project.sios" : "";
        const unsigned offset = id == 0xbf ? 0x0c1cU : id == 0x43 ? 0x05d6U
            : id == 0x45 ? 0x05e7U
            : id == 0x47 ? 0x05fbU : 0x0e55U;
        const unsigned size = id == 0xbf ? 4U : id == 0x43 ? 7U : id == 0x45 ? 10U
            : id == 0x47 ? 9U : 13U;
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
            return t.id == key && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && t.source_offset == offset && t.source_size == size && t.original_text.size() == size;
        });
        if (token == admitted.end() || sequence.analysis_drawn[n] > size) continue;
        const auto count = sequence.analysis_drawn[n];
        view.selected_text.push_back({*token, 256, static_cast<std::uint16_t>(id == 0xd5 ? 104 : 96),
            static_cast<std::uint16_t>(size * 16U), 8, static_cast<std::uint16_t>(count * 16U),
            sequence.analysis_color[n], 0, count == size, true, sequence.analysis_background[n]});
    }
    return view;
}

} // namespace eon

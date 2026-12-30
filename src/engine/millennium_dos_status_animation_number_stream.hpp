#pragma once

#include "engine/millennium_dos_status_animation_text.hpp"
#include "engine/millennium_dos_status_inline_number.hpp"

namespace eon {

// $0700 emits the quotient using $0715, then the units digit via $077e.
// The caller's increment is 3..10; the formatter resets $06db before units.
[[nodiscard]] inline MillenniumDosStatusInlineNumber render_millennium_dos_status_animation_number(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::span<const std::uint8_t> driver, std::uint16_t driver_segment, std::uint16_t saved_increment,
    bool progress = false) {
    MillenniumDosStatusInlineNumber out;
    out.error = "Status animation number requires owned $0700 and saved increment";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.next_instruction != (progress ? 0xa438 : 0xa3ef) || prior.next_target != 0x0700
        || prior.remaining || prior.stream_call_depth || saved_increment < 3 || saved_increment > 10
        || (progress ? prior.ax > 99 || prior.status_animation_stage != MillenniumDosStatusAnimationStage::progress_pending
            : prior.ax != saved_increment) || !driver_segment || initial_vga.checkpoint().generation != prior.generation
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xa3eaU, 9U}, {0x0700U, 0x3cU}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (initial.read_dos_owned_byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (progress) {
        for (unsigned i = 0; i < 0x1a; ++i)
            if (initial.read_dos_owned_byte(cs, 0xa41eU + i) != game[0xa31eU + i]) return out;
        const auto l = initial.read_dos_owned_byte(cs, 0xda20), h = initial.read_dos_owned_byte(cs, 0xda21);
        if (!l || !h) return out;
        const unsigned record = *l | (static_cast<unsigned>(*h) << 8U);
        if (record + 0x21U > 0xffffU) return out;
        const auto vl = initial.read_dos_owned_byte(cs, record + 0x20U);
        const auto vh = initial.read_dos_owned_byte(cs, record + 0x21U);
        if (!vl || !vh || prior.ax != std::min<unsigned>(*vl | (static_cast<unsigned>(*vh) << 8U), 99U))
            return out;
    }
    const auto flag = initial.read_dos_owned_byte(cs, 0x06db);
    if (!flag || *flag > 2 || initial.read_dos_owned_byte(cs, 0x05c8) != 0) return out;
    auto memory = initial;
    auto vga = initial_vga;
    const auto glyph = [&](std::uint8_t ch) {
        if (vga.checkpoint().current_mode == 0x13) {
            const auto draw = step_millennium_dos_mcga_analysis_text(game, driver, memory,
                vga.checkpoint(), cs, driver_segment, 1, ch);
            if (!draw.accepted) { out.error = draw.error; return false; }
            return draw.effects.effects.empty() || memory.apply(draw.effects).accepted;
        }
        const auto draw = draw_millennium_dos_energy_ega_glyph(game, driver, memory, vga.checkpoint(),
            cs, driver_segment, ch, false, std::nullopt);
        if (!draw.accepted) { out.error = draw.error; return false; }
        const auto ports = draw.ports.size() == 66
            ? vga.execute_ega_opaque_text_ports(driver, draw.ports, prior.generation)
            : vga.execute_ega_f4_selected_text_ports(driver, draw.ports, prior.generation);
        if (!ports.accepted) { out.error = ports.error; return false; }
        return memory.apply(draw.effects).accepted;
    };
    const auto set_flag = [&](unsigned f) {
        return memory.apply({"status-animation-number-flag-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(f)}}}).accepted;
    };
    const unsigned value = progress ? prior.ax : saved_increment;
    const unsigned tens = value / 10U;
    if (tens) {
        if (!set_flag(1) || !glyph(static_cast<std::uint8_t>('0' + tens))) return out;
    } else if (*flag != 2 && !glyph(*flag ? '0' : ' ')) return out;
    if (!set_flag(0) || !glyph(static_cast<std::uint8_t>('0' + value % 10U))) return out;
    out.checkpoint = prior; out.checkpoint.next_target = 0;
    out.memory = std::move(memory); out.vga = std::move(vga);
    out.accepted = true; out.error.clear(); return out;
}

// $05ce restores SI/DS after resuming the stream left by $068a.
// Admit only the exact $cf successor, including its position controls.
[[nodiscard]] inline MillenniumDosStatusAnimationText resume_millennium_dos_status_animation_stream(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted) {
    MillenniumDosStatusAnimationText out;
    out.error = "Status animation stream requires owned $05ce and $cf continuation";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.next_instruction != 0xa3f2 || prior.next_target != 0x05ce || prior.remaining
        || prior.stream_call_depth || !driver_segment || initial_vga.checkpoint().generation != prior.generation
        || game.size() != 54391 || bank.size() != 12494
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto l = byte(seg, at), h = byte(seg, at + 1U);
        if (!l || !h) return std::nullopt;
        return static_cast<std::uint16_t>(*l | (static_cast<unsigned>(*h) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xa3efU, 7U}, {0x05ceU, 0x13U}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto segment = word(cs, 0x116);
    if (!segment || !*segment || word(cs, 0x5ca) != 0xd37 || word(cs, 0x5cc) != *segment
        || byte(cs, 0x5c8) != 0) return out;
    for (unsigned i = 0xd37; i <= 0xd4d; ++i) if (byte(*segment, i) != bank[i]) return out;
    auto memory = initial;
    auto vga = initial_vga;
    auto stream = prior;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = *segment; stream.helper_offset = 0xd37; stream.remaining = 1;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    constexpr std::array<unsigned, 2> offsets{0xd3a, 0xd44};
    constexpr std::array<std::string_view, 2> ids{"target-count", "destroyed"};
    for (unsigned budget = 0; budget < 32; ++budget) {
        const unsigned at = stream.helper_offset;
        if (at > 0xd4d) return out;
        if (at == 0xd4d) {
            const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment,
                &vga.checkpoint());
            if (!step.accepted || !memory.apply(step.effects).accepted || placements.size() != 2) return out;
            auto view = millennium_dos_research_presentation(prior.generation, placements);
            if (!view) return out;
            out.checkpoint = prior; out.checkpoint.next_target = 0;
            out.memory = std::move(memory); out.vga = std::move(vga); out.presentation = std::move(*view);
            out.accepted = true; out.error.clear(); return out;
        }
        for (unsigned i = 0; i < offsets.size(); ++i) if (at == offsets[i]) {
            const unsigned length = i ? 9U : 7U;
            const auto id = std::string("millennium.dos.status-animation.") + std::string(ids[i]);
            const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
                return t.id == id && t.source_leaf == "2200AD4.BIN" && t.source_language == "en"
                    && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                    && t.source_offset == at && t.source_size == length && t.original_text.size() == length
                    && std::equal(t.original_text.begin(), t.original_text.end(), bank.begin() + at);
            });
            if (token == admitted.end()) { out.error = "Status stream lacks localized text"; return out; }
            const auto current_word = [&](unsigned pos) -> std::optional<std::uint16_t> {
                const auto l = memory.read_dos_owned_byte(driver_segment, pos);
                const auto h = memory.read_dos_owned_byte(driver_segment, pos + 1U);
                if (!l || !h) return std::nullopt;
                return static_cast<std::uint16_t>(*l | (static_cast<unsigned>(*h) << 8U));
            };
            const auto cursor = current_word(0x20);
            if (!cursor) return out;
            std::optional<MillenniumDosResearchTextPlacement> placement;
            if (vga.checkpoint().current_mode == 0x0e) {
                const auto fg = current_word(0x688), bg = current_word(0x68a);
                if (fg && bg) placement = capture_millennium_dos_research_text_placement(
                    memory, driver_segment, *token, *cursor, *fg, *bg);
            } else if (vga.checkpoint().current_mode == 0x13) {
                const auto fg = memory.read_dos_owned_byte(driver_segment, 0x24);
                const auto bg = memory.read_dos_owned_byte(driver_segment, 0x25);
                if (fg && bg) placement = capture_millennium_dos_mcga_research_text_placement(
                    memory, *token, *cursor, *fg, *bg);
            }
            if (!placement) return out;
            placements.push_back(std::move(*placement));
        }
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver,
            driver_segment, &vga.checkpoint());
        if (!step.accepted || step.checkpoint.helper_segment != *segment
            || step.checkpoint.helper_offset <= at || step.checkpoint.helper_offset > 0xd4d
            || step.checkpoint.stream_call_depth) { out.error = step.error; return out; }
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
        stream = step.checkpoint;
    }
    return out;
}

} // namespace eon

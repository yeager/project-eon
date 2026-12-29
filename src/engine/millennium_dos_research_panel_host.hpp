#pragma once

#include "engine/millennium_dos_research_panel_coordinator.hpp"
#include "engine/millennium_dos_research_resource_check.hpp"
#include "engine/millennium_dos_research_panel_graphics.hpp"
#include "engine/millennium_dos_research_panel_decoration.hpp"
#include "engine/millennium_dos_research_debit_animation.hpp"
#include "engine/millennium_dos_research_panel_mcga_outline.hpp"

namespace eon {

// Services only the source-bounded calls listed below. The host retains its
// ordinary GX, audio and panel decoration services for the other requests.
struct MillenniumDosResearchPanelHostResult {
    bool accepted = false;
    std::string error;
    MillenniumDosResearchPanelTransition transition;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
    std::optional<MillenniumDosResearchDebitAnimation> debit_animation;
    std::vector<MillenniumDosResearchTextPlacement> placements;
};

[[nodiscard]] inline MillenniumDosResearchPanelHostResult service_millennium_dos_research_panel(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    const MillenniumDosResearchPanelCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& host, std::uint16_t bs, std::uint16_t ds,
    std::span<const AdmittedGameText> admitted, std::optional<MillenniumDosMouseState> mouse = std::nullopt,
    std::span<const std::uint8_t> video = {}, std::uint16_t video_segment = 0) {
    MillenniumDosResearchPanelHostResult out;
    out.error = "Research panel service is outside the owned host boundary";
    const auto& q = prior.request;
    if (!millennium_dos_research_panel_receipt_matches(prior, q, initial)
        || initial.revision() != q.memory_revision || !host.eon_owned || host.original_execution_observed
        || host.generation != prior.generation || host.game_segment != prior.game_segment
        || host.status_video_segment != 0xa000 || !bs || !ds) return out;

    auto memory = initial;
    auto vga = initial_vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    const auto apply = [&](const NativeRuntimeEffectBatch& effects,
                           std::span<const MillenniumDosInt93EgaPortWrite> ports) {
        if (!ports.empty()) {
            const auto p = ports.size() == 66
                ? vga.execute_ega_opaque_text_ports(driver, ports, prior.generation)
                : vga.execute_ega_f4_selected_text_ports(driver, ports, prior.generation);
            if (!p.accepted) { out.error = p.error; return false; }
        }
        if (!effects.effects.empty()) {
            const auto a = memory.apply(effects);
            if (!a.accepted) { out.error = a.error; return false; }
        }
        return true;
    };
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        NativeRuntimeEffectBatch effects{"research-panel-host-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
              NativeRuntimeByteOrder::little_endian, value}}};
        return apply(effects, {});
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        if (at >= 0xffffU) return std::nullopt;
        const auto lo = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto position = [&](std::uint16_t value) {
        if (vga.checkpoint().current_mode == 0x13) {
            const auto p = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                prior.game_segment, ds, 3, value);
            if (!p.accepted) { out.error = p.error; return false; }
            return apply(p.effects, {});
        }
        const auto p = position_millennium_dos_f4_selected_text(game, driver, memory,
            prior.game_segment, ds, value, false, false, false, true);
        if (!p.accepted) { out.error = p.error; return false; }
        return apply(p.effects, p.ports);
    };
    const auto color = [&](std::uint8_t value) {
        if (vga.checkpoint().current_mode == 0x13) {
            const auto c = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                prior.game_segment, ds, 4, value);
            if (!c.accepted) { out.error = c.error; return false; }
            return apply(c.effects, {});
        }
        const auto c = set_millennium_dos_analysis_color(game, driver, memory,
            prior.game_segment, ds, false, value);
        if (!c.accepted) { out.error = c.error; return false; }
        return apply(c.effects, c.ports);
    };
    const auto glyph = [&](std::uint8_t value, bool opaque) {
        if (vga.checkpoint().current_mode == 0x13) {
            const auto g = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                prior.game_segment, ds, opaque ? 1 : 2, value);
            if (!g.accepted) {
                out.error = g.error + " glyph=" + std::to_string(value)
                    + " cursor=" + std::to_string(word(ds, 0x20).value_or(65535))
                    + " call=" + std::to_string(q.target);
                return false;
            }
            return apply(g.effects, {});
        }
        const auto g = draw_millennium_dos_analysis_digit(game, driver, memory, vga.checkpoint(),
            prior.game_segment, ds, value, false, opaque);
        if (!g.accepted) { out.error = g.error; return false; }
        return apply(g.effects, g.ports);
    };
    using W = MemoryTransferElementWidth;
    bool serviced = false;
    if (q.target == 0x0666 && ((q.return_instruction == 0x8107 && (q.argument == 0x129 || q.argument == 0x120))
        || q.return_instruction == 0x801f
        || (q.return_instruction == 0x7fc7 && q.argument == 0xd6)
        || (q.return_instruction == 0x803e && q.argument == 0x100)
        || (q.return_instruction == 0x8118 && q.argument == 0x121)
        || (q.return_instruction == 0x811f && (q.argument == 0x123 || q.argument == 0x128)))) {
        // The indexed adapter verifies each admitted source stream.
        auto drawn = execute_millennium_dos_research_panel_text(game, bank, driver, memory, vga,
            prior.game_segment, bs, ds, q.argument, prior.generation, admitted);
        if (!drawn.accepted) {
            out.error = drawn.error + " (return=" + std::to_string(q.return_instruction)
                + ", index=" + std::to_string(q.argument) + ")";
            return out;
        }
        memory = std::move(*drawn.memory); vga = std::move(*drawn.vga);
        placements = std::move(drawn.placements); serviced = true;
    } else if (vga.checkpoint().current_mode == 0x13
        && q.target == 0x4d2c && q.argument == 0x13 && q.return_instruction == 0x8032) {
        const auto saved = save_millennium_dos_mcga_research_panel_screen(game, memory, vga.checkpoint(), prior);
        if (!saved) { out.error = "MCGA research screen save is detached"; return out; }
        const auto drawn = draw_millennium_dos_mcga_research_panel_outline(game, memory, vga.checkpoint(),
            prior, driver, ds, video, video_segment);
        if (!drawn.accepted) { out.error = drawn.error; return out; }
        serviced = apply(*saved, {}) && apply(drawn.effects, {});
    } else if ((q.target == 0x4d2c && q.argument == 0x13 && q.return_instruction == 0x8032)
        || (q.target == 0x4c89 && q.argument == 7 && q.return_instruction == 0x7fd9)) {
        std::optional<MillenniumDosF4EgaScreenSave> save;
        if (q.target == 0x4d2c) {
            save = save_millennium_dos_f4_ega_screen(game, memory, vga.checkpoint(),
                prior.game_segment, q.return_instruction, q.target, q.argument);
            if (!save->accepted) { out.error = save->error; return out; }
        }
        const auto drawn = draw_millennium_dos_research_panel_rectangle(game, memory, vga.checkpoint(),
            prior, driver, ds, video, video_segment, save ? &*save : nullptr);
        if (!drawn.accepted) { out.error = drawn.error; return out; }
        if (save) {
            const auto maps = vga.execute_ega_f4_screen_save(video, prior.generation);
            if (!maps.accepted) { out.error = maps.error; return out; }
            if (!apply(save->effects, {})) return out;
        }
        const auto ports = vga.execute_ega_research_panel_rectangle(video, prior.generation, save.has_value());
        if (!ports.accepted) { out.error = ports.error; return out; }
        serviced = apply(drawn.effects, {});
    } else if (q.target == 0x06a6 && q.argument == 0x1615 && q.return_instruction == 0x7fea
        && q.count == 14) {
        // $06a6 positions, selects foreground 15, emits fourteen spaces,
        // then restores the caller's position.
        const auto stream = memory.read_dos_owned_byte(prior.game_segment, 0x05c8);
        serviced = stream && *stream == 0 && position(q.argument) && color(15);
        for (unsigned i = 0; serviced && i < q.count; ++i) {
            serviced = glyph(' ', true);
        }
        if (serviced) serviced = position(q.argument);
    } else if (q.target == 0x5a9c && q.argument == 0 && q.return_instruction == 0x810b) {
        serviced = true;
        for (unsigned i = 0; i < 5; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x5a9c + i))
                != game[0x599c + i]) serviced = false;
        serviced = serviced && memory.read_dos_owned_byte(prior.game_segment, 0x5aa0) == 0xc3;
    } else if (q.target == 0x7c68 && q.return_instruction == 0x8055) {
        auto drawn = execute_millennium_dos_research_resource_check(game, bank, driver, memory, vga,
            prior.game_segment, bs, ds, q.source, q.argument, q.count, prior.generation, admitted);
        if (!drawn.accepted) { out.error = drawn.error; return out; }
        memory = std::move(*drawn.memory); vga = std::move(*drawn.vga);
        placements = std::move(drawn.placements); serviced = true;
        const auto shortage = memory.read_dos_owned_byte(prior.game_segment, 0x7c65);
        if (!shortage || *shortage > 1) return out;
        if (!*shortage) {
            const auto debit = debit_millennium_dos_research_resources(game, memory, prior.generation,
                prior.game_segment, q.target, q.return_instruction, q.argument);
            if (!debit.accepted || !apply(debit.effects, {})) {
                if (!debit.accepted) out.error = debit.error;
                return out;
            }
            auto animation = begin_millennium_dos_research_debit_animation(game, memory, prior.generation,
                prior.game_segment, debit);
            if (!animation.accepted) { out.error = animation.error; return out; }
            out.debit_animation = std::move(animation);
        }
    } else if (q.target == 0x073c
        && ((q.return_instruction == 0x8038 && q.argument == 0x0a17)
            || (q.return_instruction == 0x80bb && q.argument == 0x1815))) {
        serviced = position(q.argument);
    } else if (q.target == 0x05e9 && q.argument == 0x7c12
        && (q.return_instruction == 0x7ff0 || q.return_instruction == 0x80b1)) {
        const auto pos = word(prior.game_segment, 0x7c13);
        const auto c = memory.read_dos_owned_byte(prior.game_segment, 0x7c16);
        const auto op = memory.read_dos_owned_byte(prior.game_segment, 0x7c12);
        const auto fg = memory.read_dos_owned_byte(prior.game_segment, 0x7c15);
        const auto end = memory.read_dos_owned_byte(prior.game_segment, 0x7c17);
        serviced = pos && c && op == 0x16 && fg == 0x10 && end == 0
            && put(0x05c8, W::byte, 0) && position(*pos) && color(*c)
            && put(0x05ca, W::word, 0x7c18) && put(0x05cc, W::word, prior.game_segment);
    } else if ((q.target == 0x06f6 && q.return_instruction == 0x80b5 && (q.argument == 0 || q.argument == 10))
        || (q.target == 0x06e2 && q.return_instruction == 0x80c1)) {
        const auto flag = memory.read_dos_owned_byte(prior.game_segment, 0x06db);
        const auto old_stream = memory.read_dos_owned_byte(prior.game_segment, 0x05c8);
        if (!flag || *flag > 2 || !old_stream) return out;
        if (*old_stream != 0) return out;
        auto format = *flag;
        unsigned value = q.argument;
        const auto digit_glyph = [&](std::uint8_t ch) { return glyph(ch, true); };
        const auto digit = [&](unsigned divisor) {
            const auto n = value / divisor; value %= divisor;
            if (n) {
                format = 1;
                return put(0x06db, W::byte, 1) && digit_glyph(static_cast<std::uint8_t>('0' + n));
            }
            return format == 2 || digit_glyph(format ? '0' : ' ');
        };
        serviced = (q.target != 0x06e2 || (digit(10000) && digit(1000)))
            && digit(100) && digit(10) && put(0x06db, W::byte, 0)
            && digit_glyph(static_cast<std::uint8_t>('0' + value));
        // $06f6 starts at hundreds, $06e2 at ten-thousands.
        // The $06ec entry at thousands is only included in $06e2.
    } else if ((q.target == 0x0bd7 && q.return_instruction == 0x7fd0)
        || (q.target == 0x0bdf && q.return_instruction == 0x76e9)) {
        const unsigned start = q.target == 0x0bd7 ? 0x7fcdU : 0x8142U;
        const unsigned size = q.target == 0x0bd7 ? 6U : 8U;
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
        // Delegate the common cursor ABI, retaining only its real effects.
        // The panel's own caller/return remain in the coordinator checkpoint.
        auto cursor = host;
        cursor.map_navigation = true;
        cursor.next_instruction = q.target == 0x0bd7 ? 0x76dc : 0x76ec;
        cursor.next_target = q.target;
        cursor.cx = 0x7fb0;
        const auto drawn = draw_millennium_dos_status_cursor(game, cursor, memory, vga.checkpoint(), mouse);
        if (!drawn.accepted) { out.error = drawn.error; return out; }
        if (!drawn.effects.effects.empty() && vga.checkpoint().current_mode == 0x0e) {
            const auto ports = vga.execute_ega_status_cursor_ports(game, prior.generation);
            if (!ports.accepted) { out.error = ports.error; return out; }
        }
        serviced = apply(drawn.effects, {});
    }
    if (!serviced) return out;
    out.transition = advance_millennium_dos_research_panel_sequence(game, memory, prior, q);
    if (!out.transition.accepted) { out.error = out.transition.error; return out; }
    if (out.debit_animation && (out.transition.checkpoint.request.target != out.debit_animation->request.target
        || out.transition.checkpoint.request.argument != out.debit_animation->request.argument
        || out.transition.checkpoint.request.return_instruction != out.debit_animation->request.return_instruction)) {
        out.error = "Research debit animation request is detached"; return out;
    }
    out.accepted = true; out.error.clear(); out.vga = std::move(vga);
    out.placements = std::move(placements);
    return out;
}

} // namespace eon

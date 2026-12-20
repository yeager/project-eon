#pragma once

#include "engine/millennium_dos_resource_panel_render.hpp"
#include "engine/millennium_dos_resource_panel_return.hpp"

namespace eon {

// $820d calls cursor hide, then selects the owned ON/OFF bank stream at
// $821f. The stream includes two positioned fields and colour controls.
[[nodiscard]] inline MillenniumDosResourcePanelStep advance_millennium_dos_resource_status(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> gx, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t eg6, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosResourcePanelStep out;
    auto& r = out.sequence;
    r.error = "Resource status requires the owned $820d caller and source stream";
    if (!prior.map_resource_panel || !prior.map_navigation || prior.resource_phase != 3) return out;
    const auto plan = plan_millennium_dos_resource_panel(game, bank, gx, memory, prior);
    if (!plan.accepted) { r.error = plan.error; return out; }
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto flag = byte(prior.game_segment, plan.record + 0x2bU);
    const auto data = word(prior.game_segment, 0x0116);
    if (!flag || !data || !*data) return out;
    const std::uint16_t index = *flag ? 0xc5 : 0xc4;
    const std::uint16_t start = *flag ? 0x0c72 : 0x0c62;
    if (word(*data, index * 2U) != start || start + 16U > bank.size()) return out;
    for (unsigned i = 0; i < 16; ++i) if (byte(*data, start + i) != bank[start + i]) return out;
    for (unsigned i = 0; i < 0x26; ++i)
        if (byte(prior.game_segment, 0x820dU + i) != game[0x810dU + i]) return out;
    auto next = prior;
    r.effects = {"millennium-resource-status-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U, loc, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (!prior.resource_stage && prior.next_instruction == 0x820d && !prior.next_target) {
        next.resource_status_index = static_cast<std::uint8_t>(index);
        next.resource_status_drawn = next.resource_status_foreground = 0;
        next.resource_status_background.clear();
        next.resource_stage = 1; next.next_instruction = 0x821f; next.next_target = 0x0666; next.ax = index;
    } else if (prior.resource_stage == 1 && prior.next_instruction == 0x821f && prior.next_target == 0x0666
        && prior.ax == index && prior.resource_status_index == index) {
        put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05c8},
            MemoryTransferElementWidth::byte, 0);
        next.helper_segment = *data; next.helper_offset = start; next.resource_stage = 2;
        next.next_instruction = 0x069f; next.next_target = 0x05f7;
    } else if (prior.resource_stage == 2 && prior.next_instruction == 0x069f && prior.next_target == 0x05f7
        && prior.helper_segment == *data && prior.helper_offset >= start
        && prior.helper_offset < start + 16U && prior.resource_status_index == index) {
        const auto glyph = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga,
            prior.game_segment, *data, eg6, index, prior.helper_offset, false, false, 0, false, false, true);
        if (!glyph.accepted) { r.error = glyph.error; return out; }
        for (const auto& effect : glyph.effects.effects)
            put(effect.location, effect.width, static_cast<std::uint16_t>(effect.value));
        out.ports = glyph.ports;
        if (glyph.complete) {
            put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, glyph.next_offset);
            put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05cc},
                MemoryTransferElementWidth::word, *data);
            next.helper_offset = glyph.next_offset; next.resource_phase = 4; next.resource_stage = 0;
            next.next_instruction = 0x8222; next.next_target = 0; next.ax = 0x0109;
        } else {
            const auto offset = prior.helper_offset;
            const bool visible = *flag ? (offset >= 0x0c79 && offset <= 0x0c7b)
                                       : (offset >= 0x0c6f && offset <= 0x0c70);
            if (visible) {
                if (!prior.resource_status_drawn) {
                    const auto cursor = word(eg6, 0x20), foreground = word(eg6, 0x688);
                    if (!cursor || !foreground || *foreground < 0x608 || *foreground > 0x680
                        || (*foreground - 0x608U) % 8U) return out;
                    next.resource_status_foreground = static_cast<std::uint8_t>((*foreground - 0x608U) / 8U);
                    const unsigned size = *flag ? 3U : 2U;
                    for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < size * 2U; ++x) {
                        std::array<std::optional<std::uint8_t>, 4> planes;
                        for (unsigned p = 0; p < 4; ++p) planes[p] = memory.read_byte({
                            NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), *cursor + y * 80U + x});
                        for (const auto& plane : planes) if (!plane) return out;
                        for (unsigned bit = 0; bit < 8; ++bit) {
                            std::uint8_t pixel = 0;
                            for (unsigned p = 0; p < 4; ++p)
                                pixel |= static_cast<std::uint8_t>(((*planes[p] >> (7U - bit)) & 1U) << p);
                            next.resource_status_background.push_back(pixel);
                        }
                    }
                }
                ++next.resource_status_drawn;
            }
            next.helper_offset = glyph.next_offset;
        }
    } else return out;
    r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult prepare_millennium_dos_resource_sound(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Resource sound requires the owned $8222 caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_resource_panel || prior.resource_phase != 4
        || prior.next_instruction != 0x8222 || prior.next_target || prior.ax != 0x0109
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return r;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x8222U, 0x11U}, {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    const auto enabled = byte(0x0121);
    if (!enabled || byte(0x07d8) != 0 || !byte(0xd0c7) || !byte(0xd0c8)) return r;
    r.effects = {"millennium-resource-sound-save-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xd0c7},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x0109}}};
    r.checkpoint = prior; r.checkpoint.ax = *enabled ? 0x0109 : 0x13;
    r.checkpoint.next_instruction = *enabled ? 0x8228 : 0x0129;
    r.checkpoint.next_target = *enabled ? 0 : 0x91;
    r.accepted = true; r.error.clear(); return r;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_research_panel.hpp"

namespace eon {

// The second slot at $da20+$34. The $7c68 service must perform its
// actual glyph/resource checks before returning. The successful debit enters
// the separate animation at its first graphics request.
struct MillenniumDosResearchPanelBodyCall {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    std::uint16_t target = 0, argument = 0, return_instruction = 0;
    std::uint16_t source = 0, count = 0;
};

[[nodiscard]] inline MillenniumDosResearchPanelBodyCall advance_millennium_dos_research_panel_body(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::uint16_t returned_target, std::uint16_t instruction,
    std::uint16_t argument = 0) {
    MillenniumDosResearchPanelBodyCall out;
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x801fU, 0x12bU}, {0x7c68U, 0xaaU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto project = word(0x1302);
    const unsigned record = project && *project ? 0x281bU + *project : 0;
    const auto progress = byte(0x1306);
    // $802a skips the debit for any nonzero slot progress. $8056
    // tests only zero, and $80c8 compares the byte with 100.
    const bool active_progress = project && *project && progress && *progress
        && byte(record + 6U) == progress;
    const bool active_return = instruction == 0x801f || instruction == 0x809a || instruction == 0x80b1 || instruction == 0x80b5
        || instruction == 0x80bb || instruction == 0x80c1 || instruction == 0x8107
        || instruction == 0x810b || instruction == 0x8118 || instruction == 0x811f || instruction == 0x813d
        || instruction == 0x8142 || instruction == 0x76e9;
    if (word(0xda20) != 0x12cc || !project
        || (*project && ((*project - 1U) % 0x1cU || (*project - 1U) / 0x1cU >= 23))
        || (byte(0x1306) != 0 && !(instruction == 0x8055 && returned_target == 0x7c68
            && byte(0x7c65) == 0 && byte(0x1306) == 10) && !(active_progress && active_return))) return out;
    out.effects = {"millennium-research-panel-body-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    const auto call = [&](std::uint16_t target, std::uint16_t arg, std::uint16_t ret) {
        out.target = target; out.argument = arg; out.return_instruction = ret;
    };
    if (instruction == 0x801f && returned_target == 0x0666 && active_progress
        && word(record + 2U) == argument) {
        // $802a skips the debit for an existing project. $805a then
        // branches to the status drawing at $809a.
        put(0x7c13, W::word, 0x1715); put(0x7c16, W::byte, 0x0c);
        call(0x05e9, 0x7c12, 0x80b1);
    } else if (instruction == 0x801f && returned_target == 0x0666 && *project
        && byte(record + 6U) == 0 && byte(0x1306) == 0
        && word(record + 2U) == argument) {
        call(0x4d2c, 0x13, 0x8032);
    } else if (instruction == 0x801f && returned_target == 0x0666 && !*project && argument == 0xbf) {
        put(0x7c13, W::word, 0x1715); put(0x7c16, W::byte, 0x0c);
        call(0x05e9, 0x7c12, 0x80b1);
    } else if (instruction == 0x8032 && returned_target == 0x4d2c && argument == 0x13) {
        call(0x073c, 0x0a17, 0x8038);
    } else if (instruction == 0x8038 && returned_target == 0x073c && argument == 0x0a17) {
        call(0x0666, 0x100, 0x803e);
    } else if (instruction == 0x803e && returned_target == 0x0666 && argument == 0x100) {
        put(0x7c66, W::word, 0x0c0a); put(0x7c1e, W::byte, 0x0f);
        call(0x7c68, 0x0b17, 0x8055);
        out.source = static_cast<std::uint16_t>(record + 8U); out.count = 6;
    } else if (instruction == 0x8055 && returned_target == 0x7c68 && argument == 0x0b17) {
        const auto shortage = byte(0x7c65);
        if (shortage == 1) {
            put(0x1300, W::word, 0x0201);
            put(0x7c13, W::word, 0x1715); put(0x7c16, W::byte, 0x0c);
            call(0x05e9, 0x7c12, 0x80b1);
    } else if (shortage == 0 && *project && byte(record)
            && (*byte(record) == 0 || *byte(record) == 1 || *byte(record) == 3 || *byte(record) == 5)
        && active_progress) {
            // $807f enters $7f9b, whose first call is $0666/012c.
            call(0x0666, 0x12c, 0x7fa1);
        } else return {};
    } else if (instruction == 0x809a && !returned_target && !argument && active_progress) {
        put(0x7c13, W::word, 0x1715); put(0x7c16, W::byte, 0x0c);
        call(0x05e9, 0x7c12, 0x80b1);
    } else if (instruction == 0x80b1 && returned_target == 0x05e9 && argument == 0x7c12) {
        const auto progress = byte(0x1306);
        if (!progress) return {};
        call(0x06f6, *progress, 0x80b5);
    } else if (instruction == 0x80b5 && returned_target == 0x06f6) {
        call(0x073c, 0x1815, 0x80bb);
    } else if (instruction == 0x80bb && returned_target == 0x073c && argument == 0x1815) {
        const auto cost = word(0x1308);
        if (!cost) return {};
        call(0x06e2, *cost, 0x80c1);
    } else if (instruction == 0x80c1 && returned_target == 0x06e2 && word(0x1308) == argument) {
        auto slot = word(0x1300);
        if (!slot) return {};
        if (!(*slot & 0xffU)) {
            const auto workers = word(0x12dc);
            if (!workers) return {};
            if (*workers >= 7) {
                const auto progress = byte(0x1306);
                if (!progress || (*progress != 0 && !active_progress)) return {};
                put(0x1300, W::word, 0);
                call(0x0666, *progress ? 0x120 : 0x129, 0x8107);
                out.source = 0;
                out.accepted = true;
                return out;
            }
            put(0x1300, W::word, 0x0701); slot = 0x0701;
        }
        call(0x0666, 0x121, 0x8118);
    } else if (instruction == 0x8107 && returned_target == 0x0666
        && ((argument == 0x129 && byte(0x1306) == 0) || (argument == 0x120 && active_progress))
        && word(0x1300) == 0) {
        const auto selector = word(0x7bfa);
        if (!selector) return {};
        call(0x5a9c, *selector, 0x810b);
    // Nonzero selectors call $44a6 and the display driver. Their return
    // requires an owned sprite/display receipt, which this body does not model.
    } else if (instruction == 0x810b && returned_target == 0x5a9c && argument == 0 && word(0x7bfa) == argument
        && word(0x1300) == 0 && (byte(0x1306) == 0 || active_progress)) {
        const auto progress = byte(0x1306);
        if (progress && *progress && *progress < 100) call(0x5b1f, 0x6f, 0x813d);
        else call(0x0b76, 3, 0x8142);
    } else if (instruction == 0x813d && returned_target == 0x5b1f && argument == 0x6f
        && word(0x1300) == 0 && active_progress && byte(0x1306) < 100) {
        call(0x0b76, 3, 0x8142);
    } else if (instruction == 0x8118 && returned_target == 0x0666 && argument == 0x121) {
        const auto color = byte(0x1301);
        if (!color || *color > 0x7fU) return {};
        call(0x0666, static_cast<std::uint16_t>(0x121U + *color), 0x811f);
    } else if (instruction == 0x811f && returned_target == 0x0666
        && byte(0x1301) && argument == 0x121U + *byte(0x1301) && byte(0x1300) != 0) {
        call(0x0b76, 3, 0x8142);
    } else if (instruction == 0x8142 && returned_target == 0x0b76 && argument == 3) {
        put(0x75a9, W::byte, 0);
        call(0x0bdf, 0, 0x76e9);
    } else if (instruction == 0x76e9 && returned_target == 0x0bdf) {
        out.return_instruction = 0x76e9;
    } else return {};
    out.accepted = true;
    return out;
}

} // namespace eon

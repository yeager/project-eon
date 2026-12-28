#pragma once

#include "engine/millennium_dos_research_panel_outline.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"
#include "engine/millennium_dos_mcga_map_screen.hpp"
#include <map>

namespace eon {

// $4d2c saves the same linear aperture as $4b70 before it enters
// $4d33. The buffer must be owned and disjoint from the game segment.
[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch>
save_millennium_dos_mcga_research_panel_screen(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosResearchPanelCheckpoint& panel) {
    const auto& q = panel.request;
    if (q.target != 0x4d2c || q.argument != 0x13 || q.return_instruction != 0x8032
        || !millennium_dos_research_panel_receipt_matches(panel, q, memory)
        || memory.revision() != q.memory_revision || !vga.function_zero_complete
        || vga.current_mode != 0x13 || vga.original_bios_observed || vga.generation != panel.generation
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(panel.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x802fU, 6U}, {0x4d2cU, 10U},
             {0x0bd7U, 8U}, {0x4b70U, 0x4eU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return std::nullopt;
    const auto offset = word(0x010a), segment = word(0x010c);
    if (!offset || !segment || !*segment || *offset > 0x4200U || word(0x0107) != 0xa000
        || byte(0xda05) != 1 || byte(0x07d8) != 0) return std::nullopt;
    const auto physical = static_cast<std::uint32_t>(*segment) * 16U + *offset;
    const auto code = static_cast<std::uint32_t>(panel.game_segment) * 16U;
    if (physical + 0xbe00U > 0xa0000U || (physical < code + 0x10000U
        && physical + 0xbe00U > code)) return std::nullopt;
    return copy_millennium_dos_mcga_map_screen(memory, {panel.generation, *segment, *offset}, false);
}

// $4c89 takes row 7 directly to $91/7. $4d2c takes row 19
// after its screen save. The MCGA driver fills the linear aperture.
[[nodiscard]] inline MillenniumDosResearchPanelOutline draw_millennium_dos_mcga_research_panel_outline(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosResearchPanelCheckpoint& panel,
    std::span<const std::uint8_t> text, std::uint16_t ts,
    std::span<const std::uint8_t> video, std::uint16_t vs) {
    MillenniumDosResearchPanelOutline out;
    out.error = "MCGA research outline requires owned row, drivers and linear display";
    const auto& q = panel.request;
    const bool outline = q.target == 0x4c89 && q.argument == 7 && q.return_instruction == 0x7fd9;
    const bool panel_fill = q.target == 0x4d2c && q.argument == 0x13 && q.return_instruction == 0x8032;
    if ((!outline && !panel_fill)
        || !millennium_dos_research_panel_receipt_matches(panel, q, memory)
        || memory.revision() != q.memory_revision || !ts || !vs
        || !vga.function_zero_complete || vga.current_mode != 0x13 || vga.original_bios_observed
        || vga.generation != panel.generation || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || text.size() != 1024 || to_hex(sha256(text))
            != "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"
        || video.size() != 4366 || to_hex(sha256(video))
            != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = panel.game_segment;
    if (word(0, 0x24c) != 0 || word(0, 0x24e) != ts || word(0, 0x244) != 0 || word(0, 0x246) != vs
        || byte(cs, 0xda05) != 1 || byte(cs, 0x07d8) != 0 || word(cs, 0x0107) != 0xa000
        || word(vs, 0xa0) != 0 || word(vs, 0xa2) != 0xa000 || word(vs, 0xa4) != 0
        || word(vs, 0xa6) != 0 || word(vs, 0xa8) != 199 || word(vs, 0xaa) != 319) return out;
    const unsigned row_offset = outline ? 0x49d6U : 0x4a66U;
    for (const auto& [start, count] : {std::pair{0x7fd0U, 9U}, {0x4c89U, 0x48U},
             {0x4d2cU, 0x5aU}, {row_offset, 12U}, {0x04d8U, 0x17U}, {0x0498U, 0x20U},
             {0x06cfU, 0x0cU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x13U}, {0x30cU, 0x14U},
             {0x319U, 7U}, {0x572U, 0xc0U}, {0x815U, 0x0bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(vs, start + i) != video[start + i]) return out;
    const std::array<std::uint16_t, 6> row = outline
        ? std::array<std::uint16_t, 6>{48, 160, 93, 160, 0, 0}
        : std::array<std::uint16_t, 6>{62, 176, 76, 128, 0, 0};
    for (unsigned i = 0; i < row.size(); ++i)
        if (word(cs, row_offset + 2U * i) != row[i]) return out;
    if (panel_fill) {
        if (word(cs, 0x4b6e) != 40) return out;
        for (const auto& [start, count] : {std::pair{0x4cd1U,0x38U},{0x4d76U,0xa1U}})
            for (unsigned i=0;i<count;++i)
                if (byte(cs,start+i)!=game[start-0x100U+i]) return out;
    }
    const auto fill = byte(vs, 0xb4), state = byte(vs, 0xb0);
    if (!fill || !state) return out;
    const auto colour = step_millennium_dos_mcga_analysis_text(game, text, memory, vga, cs, ts, 5, 0);
    if (!colour.accepted) { out.error = colour.error; return out; }
    out.effects = {"mcga-research-outline-" + std::to_string(memory.revision()), true, {}};
    std::map<unsigned, std::uint8_t> video_bytes;
    const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        // Frame copies can overwrite the fill and earlier frame rows.
        // Admit the final byte once per video address.
        if (seg == 0xa000 && width == MemoryTransferElementWidth::byte) {
            video_bytes[at] = static_cast<std::uint8_t>(value);
            return;
        }
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (auto effect : colour.effects.effects) {
        effect.order = out.effects.effects.size() + 1U;
        out.effects.effects.push_back(effect);
    }
    using W = MemoryTransferElementWidth;
    put(cs, 0x4d7, W::byte, 0); put(vs, 0xaf, W::byte, 0);
    put(cs, 0xda02, W::byte, 15); put(cs, 0x11e, W::byte, 15);
    put(vs, 0x65b, W::byte, *state);
    for (unsigned y = row[0]; y < row[0] + row[2]; ++y)
        for (unsigned x = row[1]; x < row[1] + row[3]; ++x)
            put(0xa000, y * 320U + x, W::byte, *fill);
    // $4d76 copies the patterned frame after function 7 fills the
    // interior. $4cbc's $4c89 path returns directly after function 7.
    if (panel_fill) {
        const unsigned stride=*word(cs,0x4b6e);
        const unsigned origin=(row[0]-4U)*stride+row[1]-4U;
        const unsigned middle=(row[3]>>3U)*8U-2U;
        const auto pixel=[&](unsigned dest,unsigned source) {
            const auto v=byte(cs,source);
            if (!v) return false;
            put(0xa000,dest,W::byte,*v); return true;
        };
        const auto border=[&](unsigned dest,unsigned source) {
            for (unsigned x=0;x<4;++x) if (!pixel(dest+x,source+x)) return false;
            for (unsigned x=0;x<middle;++x) if (!pixel(dest+4U+x,source+4U+(x&1U))) return false;
            for (unsigned x=0;x<6;++x) if (!pixel(dest+4U+middle+x,source+6U+x)) return false;
            return true;
        };
        for (unsigned y=0;y<4;++y) if (!border(origin+y*stride,0x4cd9U+y*12U)) return {};
        for (unsigned y=0;y<row[2];++y) {
            const unsigned dest=origin+(y+4U)*stride;
            for (unsigned x=0;x<4;++x)
                if (!pixel(dest+x,0x4cd1U+x) || !pixel(dest+4U+middle+x,0x4cd5U+x)) return {};
        }
        for (unsigned y=0;y<4;++y)
            if (!border(origin+(row[2]+4U+y)*stride,0x4cd9U+(3U-y)*12U)) return {};
    }
    for (const auto& [at, value] : video_bytes)
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0xa000, at},
            W::byte, NativeRuntimeByteOrder::little_endian, value});
    out.next_instruction = outline ? 0x7fd9 : 0x8032;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon

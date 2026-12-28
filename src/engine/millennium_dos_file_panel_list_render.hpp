#pragma once

#include "engine/millennium_dos_file_panel_reference_slots.hpp"
#include "engine/millennium_dos_research_executor.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

struct MillenniumDosFilePanelListRender {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    // The RET at $ca37 is still pending.
    std::uint16_t instruction = 0xca37, si = 0xc652, dx = 0x0c04, cx = 0, ax = 0x189;
};

// Render the four reference-release rows using the forward-string Eon policy.
// All effects are staged. No original media or host files are written.
[[nodiscard]] inline MillenniumDosFilePanelListRender render_millennium_dos_reference_file_list(
    const MillenniumDosSaveSession& save, std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial_memory, const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::uint16_t bank_segment,
    std::uint16_t driver_segment, std::span<const AdmittedGameText> admitted,
    const std::array<std::optional<std::array<std::uint8_t, 4>>, 4>& slot_headers = {}) {
    MillenniumDosFilePanelListRender out;
    out.error = "File list requires the owned reference scan and EGA text state";
    const bool mcga=initial_vga.checkpoint().current_mode==0x13;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation
        || !millennium_dos_file_panel_owned_caller(initial_memory, prior.game_segment, game, prior.cx)
        || prior.next_instruction != 0xc9e8
        || prior.next_target || prior.si != 0xc640 || prior.ax != 2 || !bank_segment || !driver_segment
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || (mcga ? (driver.size()!=1024 || to_hex(sha256(driver))
            !="c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318")
            : (driver.size()!=2040 || to_hex(sha256(driver))
            !="063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"))
        || save.sha256() != "a9b3d77534d3d575012f9553bfed9520edf92a83af408c977e7f0fd226a470e7"
        || initial_vga.checkpoint().generation != prior.generation) return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial_memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xc9e8U, 0x50U}, {0x073cU, 0x42U},
             {0x06c3U, 0x18U}, {0x06e2U, 0x5aU}, {0x077eU, 0x3fU}, {0x05f1U, 0x91U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto bytes = save.serialized_bytes();
    for (unsigned i = 0; i < 16; ++i) {
        const auto& header = slot_headers[i / 4U];
        const auto expected = header ? (*header)[i % 4U]
            : i < 4 ? bytes[0x16U + i] : static_cast<std::uint8_t>((i % 4U) == 2 ? 2 : 0);
        if (byte(cs, 0xc642U + i) != expected) return out;
    }
    const auto flag = byte(cs, 0x06db);
    if (byte(cs, 0x05c8) != 0 || !flag || *flag > 2 || byte(cs, 0x0116) != (bank_segment & 0xffU)
        || byte(cs, 0x0117) != (bank_segment >> 8U)) return out;
    auto memory = initial_memory;
    auto vga = initial_vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    using W = MemoryTransferElementWidth;
    const auto apply = [&](const NativeRuntimeEffectBatch& effects, std::span<const MillenniumDosInt93EgaPortWrite> ports) {
        if (!ports.empty()) {
            const auto result = ports.size() == 66 ? vga.execute_ega_opaque_text_ports(driver, ports, prior.generation)
                : vga.execute_ega_f4_selected_text_ports(driver, ports, prior.generation);
            if (!result.accepted) { out.error = result.error; return false; }
        }
        if (!effects.effects.empty()) {
            const auto result = memory.apply(effects);
            if (!result.accepted) { out.error = result.error; return false; }
        }
        return true;
    };
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        NativeRuntimeEffectBatch effects{"file-list-state-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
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
    const auto glyph = [&](std::uint8_t c) {
        if (mcga) {
            const auto g=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga.checkpoint(),
                cs,driver_segment,1,c);
            if (!g.accepted) { out.error=g.error; return false; }
            return apply(g.effects,{});
        }
        const auto g = draw_millennium_dos_analysis_digit(game, driver, memory, vga.checkpoint(), cs, driver_segment, c, false, true);
        if (!g.accepted) { out.error = g.error; return false; }
        return apply(g.effects, g.ports);
    };
    const auto number = [&](unsigned value, bool five_digits) {
        auto format = memory.read_dos_owned_byte(cs, 0x06db);
        if (!format || *format > 2 || memory.read_dos_owned_byte(cs, 0x05c8) != 0) return false;
        const auto digit = [&](unsigned divisor) {
            const auto n = value / divisor; value %= divisor;
            if (n) {
                format = 1;
                return put(0x06db, W::byte, 1) && glyph(static_cast<std::uint8_t>('0' + n));
            }
            return *format == 2 || glyph(*format ? '0' : ' ');
        };
        return (!five_digits || (digit(10000) && digit(1000))) && digit(100) && digit(10)
            && put(0x06db, W::byte, 0) && glyph(static_cast<std::uint8_t>('0' + value));
    };
    const auto text = [&](std::uint16_t index) {
        const auto offset = word(bank_segment, static_cast<unsigned>(index) * 2U);
        if (!offset) return false;
        MillenniumDosResearchDrawPlan plan;
        plan.accepted = true;
        plan.operations.push_back({MillenniumDosResearchDrawKind::bank_text, index, *offset});
        const auto admission = admit_millennium_dos_research_text(game, bank, memory, cs, bank_segment, plan, admitted);
        if (!admission.accepted || admission.ranges.size() != 1) { out.error = admission.error; return false; }
        if (!put(0x05c8, W::byte, 0)) return false;
        unsigned p = *offset;
        while (p < bank.size() && p - *offset < 64U) {
            const auto c = memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(p));
            if (!c || *c != bank[p]) return false;
            if (!*c) return put(0x05ca, W::word, static_cast<std::uint16_t>(p + 1U)) && put(0x05cc, W::word, bank_segment);
            const auto& range = admission.ranges.front();
            if (range.offset == p && range.text) {
                const auto cursor = word(driver_segment, 0x20);
                const auto fg=mcga ? std::optional<std::uint16_t>{
                    memory.read_dos_owned_byte(driver_segment,0x24)} : word(driver_segment,0x688);
                const auto bg=mcga ? std::optional<std::uint16_t>{
                    memory.read_dos_owned_byte(driver_segment,0x25)} : word(driver_segment,0x68a);
                if (!cursor || !fg || !bg) return false;
                auto placement = mcga
                    ? capture_millennium_dos_mcga_research_text_placement(memory,*range.text,*cursor,
                        static_cast<std::uint8_t>(*fg),static_cast<std::uint8_t>(*bg))
                    : capture_millennium_dos_research_text_placement(memory,driver_segment,*range.text,*cursor,*fg,*bg);
                if (!placement) return false;
                placements.push_back(std::move(*placement));
            }
            if (mcga) {
                unsigned length=1;
                std::uint8_t ah=1;
                std::uint16_t argument=*c;
                if (*c==0x10 || *c==0x11 || *c==0x16) {
                    length=*c==0x16 ? 3U : 2U;
                    if (p+length>bank.size()) return false;
                    for(unsigned i=1;i<length;++i)
                        if(memory.read_dos_owned_byte(bank_segment,static_cast<std::uint16_t>(p+i))!=bank[p+i]) return false;
                    ah=*c==0x16 ? 3 : *c==0x10 ? 4 : 5;
                    argument=bank[p+1U];
                    if(length==3) argument|=static_cast<std::uint16_t>(bank[p+2U]<<8U);
                } else if (*c<0x20) return false;
                const auto step=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga.checkpoint(),
                    cs,driver_segment,ah,argument);
                if(!step.accepted || !apply(step.effects,{})) { out.error=step.error; return false; }
                p+=length;
                continue;
            }
            if (*c != 0x10 && *c < 0x20) return false;
            const auto step = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga.checkpoint(),
                cs, bank_segment, driver_segment, index, static_cast<std::uint16_t>(p),
                true, false, 0, false, false, true, true);
            if (!step.accepted || step.next_offset <= p || !apply(step.effects, step.ports)) { out.error = step.error; return false; }
            p = step.next_offset;
        }
        return false;
    };
    for (unsigned slot = 0; slot < 4; ++slot) {
        const auto at=static_cast<std::uint16_t>(0x0804U+slot*0x100U);
        if(mcga) {
            const auto position=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga.checkpoint(),
                cs,driver_segment,3,at);
            if(!position.accepted || !apply(position.effects,{})) { out.error=position.error; return out; }
            const auto color=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga.checkpoint(),
                cs,driver_segment,4,15);
            if(!color.accepted || !apply(color.effects,{})) { out.error=color.error; return out; }
        } else {
            const auto position=position_millennium_dos_f4_selected_text(game,driver,memory,cs,driver_segment,
                at,false,false,false,true);
            if(!position.accepted || !apply(position.effects,position.ports)) { out.error=position.error; return out; }
            const auto color=set_millennium_dos_analysis_color(game,driver,memory,cs,driver_segment,false,15);
            if(!color.accepted || !apply(color.effects,color.ports)) { out.error=color.error; return out; }
        }
        const auto entry = word(cs, 0xc642U + slot * 4U);
        const auto value = word(cs, 0xc644U + slot * 4U);
        if (!entry || !value) return out;
        if (!*entry) { if (!text(0x189)) return out; }
        else {
            const auto month = static_cast<std::uint8_t>(*entry >> 8U);
            if (month < 1 || month > 12 || !number(*entry & 0xffU, false) || !glyph(' ')
                || !text(static_cast<std::uint16_t>(0x1a2U + month)) || !number(*value, true)) return out;
        }
    }
    out.accepted = true; out.error.clear(); out.memory = std::move(memory);
    out.vga = std::move(vga); out.placements = std::move(placements); return out;
}

} // namespace eon

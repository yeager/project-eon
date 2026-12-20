#pragma once

#include "engine/millennium_dos_research_text_admission.hpp"
#include <cassert>
#include <tuple>

namespace eon::test {
inline void check_millennium_dos_file_panel_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank) {
    constexpr std::uint16_t bs = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-text-fixture", true, {}};
    for (unsigned i = 0; i < bank.size(); ++i)
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, bs, i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, bank[i]});
    assert(memory.apply(seed).accepted);
    std::vector<AdmittedGameText> tokens;
    for (const auto& d : game_text_definitions()) {
        if (!d.id.starts_with("millennium.dos.file-panel.")) continue;
        assert(verify_game_text_source(d, bank));
        tokens.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
            std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset, d.source_size,
            std::string(d.source_language)});
    }
    assert(tokens.size() == 23);
    std::vector<AdmittedGameText> control_log;
    for (const auto& d : game_text_definitions()) {
        if (!d.id.starts_with("millennium.dos.control-log.")) continue;
        assert(verify_game_text_source(d, bank));
        control_log.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
            std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset, d.source_size,
            std::string(d.source_language)});
    }
    assert(control_log.size() == 8);
    for (const auto& [index, count] : {std::pair{0x12aU, 1U}, {0x1a2U, 3U}}) {
        MillenniumDosResearchDrawPlan plan;
        plan.accepted = true;
        const auto offset = static_cast<std::uint16_t>(bank[index * 2U] | (bank[index * 2U + 1U] << 8U));
        plan.operations.push_back({MillenniumDosResearchDrawKind::bank_text, static_cast<std::uint16_t>(index), offset});
        const auto admission = admit_millennium_dos_research_text(game, bank, memory, 0x4000, bs, plan, control_log);
        assert(admission.accepted && admission.ranges.size() == count);
    }
    for (const auto month : {"jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"}) {
        const auto key = std::string("millennium.dos.file-panel.") + month;
        assert(std::ranges::count(tokens, key, &AdmittedGameText::id) == 1);
    }
    for (const auto& [index, offset, length, digest] : {
             std::tuple{0x189U, 0x2b3fU, 15U, "675efc18d6cd8c33f77f8ce299b22e0aaca3ce0852fb766a8c3b2b923a3a88b0"},
             {0x1a7U, 0x302bU, 4U, "43cfcc1e87612867998eeae0ff9e56d442adabff4a688572462ae71fa448077d"}}) {
        assert((bank[index * 2U] | (static_cast<unsigned>(bank[index * 2U + 1U]) << 8U)) == offset);
        assert(to_hex(sha256(bank.subspan(offset, length))) == digest);
        auto damaged = std::vector<std::uint8_t>(bank.begin(), bank.end());
        damaged[offset] ^= 1U;
        const auto key = index == 0x189 ? "millennium.dos.file-panel.invalid-file" : "millennium.dos.file-panel.may";
        const auto definitions = game_text_definitions();
        const auto it = std::ranges::find(definitions, key, &GameTextDefinition::id);
        assert(it != definitions.end() && verify_game_text_source(*it, bank));
        assert(!verify_game_text_source(*it, damaged));
    }
    for (const std::uint16_t index : {0x12e, 0x184, 0x185}) {
        MillenniumDosResearchDrawPlan plan;
        plan.accepted = true;
        const auto offset = static_cast<std::uint16_t>(bank[index * 2U] | (bank[index * 2U + 1U] << 8U));
        plan.operations.push_back({MillenniumDosResearchDrawKind::bank_text, index, offset});
        const auto admission = admit_millennium_dos_research_text(game, bank, memory, 0x4000, bs, plan, tokens);
        assert(admission.accepted && admission.ranges.size() == (index == 0x12e ? 5U : 1U));
        assert(!admit_millennium_dos_research_text(game, bank, memory, 0x4000, bs, plan, {}).accepted);
    }
}
} // namespace eon::test

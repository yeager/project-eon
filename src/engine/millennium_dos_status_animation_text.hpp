#pragma once

#include "engine/millennium_dos_research_presentation.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosStatusAnimationText {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
    std::optional<MillenniumDosF4LabelPresentation> presentation;
};

// $a3b6 is the RET following $0666. The saved $7bcb caller remains
// responsible for the subsequent return.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_status_animation_text(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status text return requires its owned caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.next_instruction != 0xa3b6 || prior.next_target || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto at : {0xa3b6U, 0xa367U})
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at))
            != game[at - 0x100U]) return out;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xa367;
    out.accepted = true; out.error.clear(); return out;
}

// $a3b3 calls $0666. Only the four fixed English streams $cb..$ce
// are admitted. The $a3b6 RET still belongs to the saved $7bcb caller.
[[nodiscard]] inline MillenniumDosStatusAnimationText render_millennium_dos_status_animation_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted) {
    MillenniumDosStatusAnimationText out;
    out.error = "Status animation text requires its owned $a3b3 caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.next_instruction != 0xa3b6 || prior.next_target != 0x0666
        || prior.status_callsite == MillenniumDosStatusCallsite::none || prior.ax < 0xcb || prior.ax > 0xce
        || prior.remaining || prior.stream_call_depth || !driver_segment || game.size() != 54391
        || bank.size() != 12494 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || initial_vga.checkpoint().generation != prior.generation) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xa3acU, 0x0bU}, {0x0666U, 0x1cU}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto lo = byte(cs, 0x116), hi = byte(cs, 0x117);
    if (!lo || !hi) return out;
    const auto segment = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const unsigned table = prior.ax * 2U;
    if (!segment || byte(segment, table) != bank[table] || byte(segment, table + 1U) != bank[table + 1U])
        return out;
    const auto start = static_cast<std::uint16_t>(bank[table] | (static_cast<unsigned>(bank[table + 1U]) << 8U));
    constexpr std::array<unsigned, 4> starts{0xccb, 0xce8, 0xd03, 0xd1e};
    constexpr std::array<unsigned, 4> ends{0xce7, 0xd02, 0xd1d, 0xd2e};
    if (start != starts[prior.ax - 0xcb]) return out;
    const unsigned end = ends[prior.ax - 0xcb];
    for (unsigned at = start; at <= end; ++at) if (byte(segment, at) != bank[at]) return out;
    constexpr std::array<unsigned, 7> offsets{0xcd2, 0xcde, 0xced, 0xcf9, 0xd08, 0xd14, 0xd25};
    constexpr std::array<std::string_view, 7> ids{"laser", "activated", "targets", "locked",
        "capacitor", "charged", "purge"};
    auto memory = initial;
    auto vga = initial_vga;
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        return memory.apply({"status-animation-text-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value}}}).accepted;
    };
    using W = MemoryTransferElementWidth;
    if (!put(0x05c8, W::byte, 0)) return out;
    auto stream = prior;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = segment; stream.helper_offset = start; stream.remaining = 1;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    for (unsigned budget = 0; budget < 64; ++budget) {
        const unsigned at = stream.helper_offset;
        if (at > end) return out;
        const auto op = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at));
        if (!op) return out;
        if (!*op) {
            if (at != end || !put(0x05ca, W::word, at + 1U) || !put(0x05cc, W::word, segment)) return out;
            auto view = millennium_dos_research_presentation(prior.generation, placements);
            if (!view || placements.empty()) return out;
            out.checkpoint = prior; out.checkpoint.next_instruction = 0xa3b6;
            out.checkpoint.next_target = 0;
            out.memory = std::move(memory); out.vga = std::move(vga); out.presentation = std::move(*view);
            out.accepted = true; out.error.clear(); return out;
        }
        for (unsigned i = 0; i < offsets.size(); ++i) if (at == offsets[i]) {
            const auto id = std::string("millennium.dos.status-animation.") + std::string(ids[i]);
            const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
                return t.id == id && t.source_leaf == "2200AD4.BIN" && t.source_language == "en"
                    && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                    && t.source_offset == at && t.source_size == 9
                    && t.original_text.size() == 9 && std::equal(t.original_text.begin(), t.original_text.end(), bank.begin() + at);
            });
            const auto definitions = game_text_definitions();
            const auto definition = std::ranges::find_if(definitions, [&](const GameTextDefinition& d) {
                return token != admitted.end() && d.game == Game::millennium && d.platform == Platform::dos
                    && d.id == token->id && d.source_leaf == token->source_leaf
                    && d.source_sha256 == token->source_sha256 && d.source_language == token->source_language
                    && d.source_offset == token->source_offset && d.source_size == token->source_size
                    && d.original_text == token->original_text && d.canonical_english == token->canonical_english;
            });
            if (token == admitted.end() || definition == definitions.end()) {
                out.error = "Status animation lacks localized text"; return out;
            }
            const auto word = [&](unsigned offset) -> std::optional<std::uint16_t> {
                const auto l = memory.read_dos_owned_byte(driver_segment, offset);
                const auto h = memory.read_dos_owned_byte(driver_segment, offset + 1U);
                if (!l || !h) return std::nullopt;
                return static_cast<std::uint16_t>(*l | (static_cast<unsigned>(*h) << 8U));
            };
            const auto cursor = word(0x20), fg = word(0x688), bg = word(0x68a);
            if (!cursor || !fg || !bg) return out;
            std::optional<MillenniumDosResearchTextPlacement> placement;
            if (vga.checkpoint().current_mode == 0x0e)
                placement = capture_millennium_dos_research_text_placement(memory, driver_segment, *token, *cursor, *fg, *bg);
            else if (vga.checkpoint().current_mode == 0x13 && *fg <= 15 && *bg <= 15)
                placement = capture_millennium_dos_mcga_research_text_placement(memory, *token, *cursor, *fg, *bg);
            if (!placement) return out;
            placements.push_back(std::move(*placement));
        }
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver,
            driver_segment, &vga.checkpoint());
        if (!step.accepted || step.checkpoint.helper_segment != segment
            || step.checkpoint.helper_offset <= at || step.checkpoint.helper_offset > end
            || step.checkpoint.stream_call_depth) { out.error = step.error; return out; }
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
        stream = step.checkpoint;
    }
    return out;
}

} // namespace eon

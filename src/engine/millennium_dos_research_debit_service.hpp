#pragma once

#include "engine/millennium_dos_research_debit_label.hpp"
#include "engine/millennium_dos_research_debit_status.hpp"
#include "engine/millennium_dos_f4_ega_screen_restore.hpp"
#include "engine/millennium_dos_mcga_map_screen.hpp"
#include "engine/millennium_dos_video_function_13_interrupt_session.hpp"

namespace eon {

struct MillenniumDosResearchDebitService {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    MillenniumDosResearchDebitAnimation animation;
};

// Publish all effects and the next request together. Retrace port observations
// come from the host display clock. The saved-screen fingerprint must have
// been captured when the preceding $4d2c save completed.
[[nodiscard]] inline MillenniumDosResearchDebitService
service_millennium_dos_research_debit_animation_request(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, std::span<const std::uint8_t> video,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    const MillenniumDosResearchDebitAnimation& animation, std::uint16_t bs, std::uint16_t ds,
    std::uint16_t vs, std::span<const AdmittedGameText> admitted,
    std::span<const MillenniumDosVideoFunction13PortRead> retrace_reads = {},
    MillenniumDosF4SavedScreen saved = {}, std::uint64_t saved_generation = 0,
    const std::string& saved_sha256 = {}) {
    MillenniumDosResearchDebitService out;
    out.error = "Research debit service requires its owned animation request";
    const auto& q = animation.request;
    if (!animation.accepted || !animation.game_segment || !q.generation || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || initial_vga.checkpoint().generation != q.generation
        || initial.revision() != q.memory_revision) return out;
    auto memory = initial;
    auto vga = initial_vga;
    const bool mcga = vga.checkpoint().current_mode == 0x13;
    const auto apply = [&](const NativeRuntimeEffectBatch& effects) {
        if (effects.effects.empty()) return true;
        const auto result = memory.apply(effects);
        if (!result.accepted) out.error = result.error;
        return result.accepted;
    };
    using P = MillenniumDosResearchDebitAnimationPhase;
    if (animation.phase == P::graphic) {
        auto label = execute_millennium_dos_research_debit_label(game, bank, driver, memory, vga,
            animation, bs, ds, admitted);
        if (!label.accepted) { out.error = label.error; return out; }
        memory = std::move(*label.memory); vga = std::move(*label.vga);
        out.placements = std::move(label.placements);
    } else if (animation.phase == P::retrace) {
        if (!vs || q.target != 0x0124 || q.argument != 0x13 || q.return_instruction != 0x7faa
            || video.size() != (mcga ? 4366U : 4632U) || to_hex(sha256(video))
                != (mcga ? "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa905daec114a4301fb228"
                    : "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a")
            || memory.read_dos_owned_byte(0, 0x0244) != 0
            || memory.read_dos_owned_byte(0, 0x0245) != 0
            || memory.read_dos_owned_byte(0, 0x0246) != (vs & 255U)
            || memory.read_dos_owned_byte(0, 0x0247) != (vs >> 8U)) return out;
        for (const auto& [start, count] : {std::pair{0U, 0x13U}, {0x0127U, 3U},
                 {mcga ? 0x0908U : 0x0d37U, mcga ? 10U : 13U}})
            for (unsigned i = 0; i < count; ++i)
                if (start + i >= video.size() || memory.read_dos_owned_byte(vs,
                    static_cast<std::uint16_t>(start + i)) != video[start + i]) return out;
        try {
            MillenniumDosVideoFunction13InterruptSession session(video,
                mcga ? MillenniumDosVideoDriverKind::mcga : MillenniumDosVideoDriverKind::ega640, vs);
            session.observe_interrupt_request({1, 0x0127, 0x0013, 0x0129, animation.game_segment, 0x0202});
            for (const auto& read : retrace_reads) session.observe_port_read(read);
            if (retrace_reads.empty()) return out;
            if (mcga) {
                const auto flag = memory.read_dos_owned_byte(vs, 0x1e5);
                if (!flag || *flag) return out;
                session.observe_mcga_postlude_byte({retrace_reads.back().sequence + 1U, 0x001a, vs, 0x01e5, *flag});
            }
            session.execute_iret(retrace_reads.back().sequence + (mcga ? 2U : 1U), mcga ? 0x0020 : 0x0012);
            if (!session.outcome()) return out;
        } catch (const std::exception& e) { out.error = e.what(); return out; }
    } else if (animation.phase == P::restore) {
        const auto cs = animation.game_segment;
        const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
        const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
            const auto lo = byte(at), hi = byte(at + 1U);
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        const auto& state = vga.checkpoint();
        constexpr unsigned required = 0x12aU;
        const auto& gc = state.ega_mode_graphics_controller_registers;
        if (q.target != 0x4bf7 || q.return_instruction != 0x7faf || saved_generation != q.generation
            || !saved.segment || saved.offset > 0x4200U || saved_sha256.empty()
            || !state.function_zero_complete || state.original_bios_observed
            || (!mcga && (state.current_mode != 0x0e
                || state.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
                || (state.ega_mode_graphics_controller_known_mask & required) != required
                || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff))
            || word(0x0107) != 0xa000 || word(0x010a) != saved.offset || word(0x010c) != saved.segment
            || byte(0xda05) != (mcga ? 1 : 4) || byte(0x07d8) != 0) return out;
        for (const auto& [start, count] : {std::pair{0x4bf7U, 0x70U}, {0x0bd7U, 8U}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(start + i) != game[start - 0x100U + i]) return out;
        std::vector<std::uint8_t> bytes;
        bytes.reserve(0xbe00);
        for (unsigned i = 0; i < 0xbe00U; ++i) {
            const auto value = memory.read_dos_owned_byte(saved.segment, static_cast<std::uint16_t>(saved.offset + i));
            if (!value) return out;
            bytes.push_back(*value);
        }
        if (to_hex(sha256(bytes)) != saved_sha256) return out;
        auto planes = mcga
            ? copy_millennium_dos_mcga_map_screen(memory, {q.generation, saved.segment, saved.offset}, true)
            : copy_millennium_dos_ega_saved_planes(memory, saved);
        if (!planes || !apply(*planes)) return out;
        if (!mcga) {
            const auto ports = vga.execute_ega_f4_screen_restore(video, q.generation);
            if (!ports.accepted) { out.error = ports.error; return out; }
        }
    } else if (animation.phase == P::status_update) {
        const auto status = update_millennium_dos_research_debit_status(game, memory, animation);
        if (!status.accepted || !apply(status.effects)) { out.error = status.error; return out; }
    } else return out;
    auto next = resume_millennium_dos_research_debit_animation(game, memory, animation, q);
    if (!next.accepted || !apply(next.effects)) { out.error = next.error; return out; }
    out.animation = std::move(next); out.memory = std::move(memory); out.vga = std::move(vga);
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_file_panel_forward_policy.hpp"
#include "data/release_manifest.hpp"
#include <algorithm>

namespace eon {

// This namespace contains only the authenticated release members. A missing
// member is absent here, without asserting anything about a DOS user's disk.
enum class MillenniumDosFilePanelSlotPolicy { eon_reference_release_only };

struct MillenniumDosFilePanelReferenceSlots {
    MillenniumDosFilePanelSlotPolicy policy = MillenniumDosFilePanelSlotPolicy::eon_reference_release_only;
    std::uint16_t instruction = 0xc9e8, si = 0xc640, di = 0xc652, ax = 2, cx = 0;
};

[[nodiscard]] inline std::optional<MillenniumDosFilePanelReferenceSlots>
scan_millennium_dos_reference_remaining_slots(const MillenniumDosSaveSession& save,
    NativeRuntimeMemory& memory, std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation
        || !millennium_dos_file_panel_owned_caller(memory, prior.game_segment, game, prior.cx)
        || prior.next_instruction != 0xc9bb
        || prior.next_target != 0x053a || prior.si != 0xc619 || prior.dx != 0xc619 || prior.remaining != 3
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || save.sha256() != "a9b3d77534d3d575012f9553bfed9520edf92a83af408c977e7f0fd226a470e7")
        return std::nullopt;
    const auto sets = direct_media_set_manifest();
    const auto set = std::find_if(sets.begin(), sets.end(), [](const auto& candidate) {
        return candidate.set_sha256 == "d938cd6a611a83897a745b257a371613b73a7dddffb2d336ec2167a192803783"
            && candidate.content_release_sha256 == "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    });
    if (set == sets.end()) return std::nullopt;
    const auto has_member = [&](std::string_view name, std::string_view hash = {}) {
        return std::any_of(set->members.begin(), set->members.end(), [&](const auto& member) {
            return member.name == name && (hash.empty() || member.sha256 == hash);
        });
    };
    if (!has_member("2200SAVE.I", save.sha256()) || has_member("2200SAVE.II")
        || has_member("2200SAVE.III") || has_member("2200SAVE.IV")) return std::nullopt;
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xc9b5U, 0x38U}, {0x053aU, 0x20U}, {0xc60cU, 0x34U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return std::nullopt;
    const auto bytes = save.serialized_bytes();
    for (unsigned i = 0; i < 4; ++i)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc642U + i)) != bytes[0x16U + i])
            return std::nullopt;
    for (unsigned at = 0xc646; at < 0xc652; ++at)
        if (!memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at))) return std::nullopt;
    auto staged = memory;
    for (unsigned slot = 2; slot <= 4; ++slot) {
        const MillenniumDosFilePanelScanRequest request{0xc9bb, 0x053a,
            static_cast<std::uint16_t>(0xc60cU + (slot - 1U) * 13U),
            static_cast<std::uint16_t>(5U - slot), static_cast<std::uint8_t>(slot)};
        // DOS error 2 means file not found in the Eon reference namespace.
        const auto failure = complete_millennium_dos_file_panel_scan_open(staged, cs, game, request, 2, true);
        if (!failure || failure->instruction != 0xc9d9) return std::nullopt;
        NativeRuntimeEffectBatch effects{"millennium-reference-slot-" + std::to_string(staged.revision()), true, {}};
        // $c9c1 takes the carry branch. CX was set to zero at $c9be.
        // $c9dc stores CX, and the forward-policy $c9e1 stores AX.
        for (unsigned i = 0; i < 4; ++i)
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, 0xc642U + (slot - 1U) * 4U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(i == 2 ? 2 : 0)});
        if (!staged.apply(effects).accepted) return std::nullopt;
    }
    memory = std::move(staged);
    return MillenniumDosFilePanelReferenceSlots{};
}

} // namespace eon

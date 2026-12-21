#pragma once

#include "engine/deuteros_amiga_research_status_after_none_eon.hpp"

namespace eon {
// Preserve the selected $9c table entry and its bounded stream from the
// title workspace before it is reused. No original media is written.
[[nodiscard]] inline bool transfer_deuteros_research_after_none_marker(
    std::uint64_t generation, bool english, const NativeRuntimeMemory& source,
    NativeRuntimeMemory& destination) {
    using namespace deuteros_action_button_detail;
    if (!generation) return false;
    const std::uint32_t resident = english ? 0x1cfbaU : 0x1d0aeU;
    if (read(destination, 0x1c5ba, 2) == resident - 0x1c482U
        && matches(destination, resident, english ? 37U : 39U, english
            ? "5c053a837e6047ea4ff0d364360993e0c837f156f8252514c9819e9fa32a4378"
            : "ff77f3bab6c35877244ae7b754ccdff6817201da7457b825e94dad103b9d68c4")) return true;
    if ((english && read(source, 0x1c5da, 2) != 0x0c33)
        || (!english && read(source, 0x29698, 2) != 0x0d22)) return false;
    const auto word = source.read_linear_range(english ? 0x1c5baU : 0x29678U, 2);
    if (!word) return false;
    const auto target = static_cast<std::uint32_t>(0x1c482 + static_cast<std::int16_t>(((*word)[0] << 8U) | (*word)[1]));
    if (target != (english ? 0x1cfbaU : 0x1d0aeU)) return false;
    const auto stream = source.read_linear_range(english ? target : 0x29540U + target - 0x1c482U, english ? 37U : 39U);
    const auto hash = english ? "5c053a837e6047ea4ff0d364360993e0c837f156f8252514c9819e9fa32a4378"
        : "ff77f3bab6c35877244ae7b754ccdff6817201da7457b825e94dad103b9d68c4";
    if (!stream || to_hex(sha256(*stream)) != hash) return false;
    if (destination.read_linear_range(0x1c5ba, 2) == word
        && destination.read_linear_range(target, stream->size()) == stream) return true;
    NativeRuntimeEffectBatch batch{"deuteros-research-after-none-marker-source-" + std::to_string(generation), true, {}};
    const auto copy = [&batch](std::uint32_t address, const auto& bytes) {
        for (std::size_t i = 0; i < bytes.size(); ++i)
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, bytes[i]});
    };
    copy(0x1c5ba, *word);
    copy(target, *stream);
    return destination.apply(batch).accepted;
}

struct DeuterosResearchAfterNoneMarkerEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t stream = 0, next_glyph = 0, cursor = 0, foreground = 0;
};

// $25374 invokes the indexed $9c stream. Admit its initial position and
// foreground controls, stopping before any localized glyph is presented.
[[nodiscard]] inline DeuterosResearchAfterNoneMarkerEon advance_deuteros_research_after_none_marker(
    const DeuterosResearchAfterNoneEon& previous, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchAfterNoneMarkerEon result;
    result.error = "Deuteros Research after-None marker lacks its owned caller or stream";
    if (!previous.accepted || previous.path != DeuterosResearchAfterNonePath::status_marker
        || previous.stop_before_address != 0x25374 || !previous.generation
        || previous.generation != graphics.generation || !previous.selection_sequence
        || previous.status_pointer != 0x19dfc || read(memory, 0x19d24, 4) != 0x19dfc
        || read(memory, 0x19dfe, 1) != 2 || read(memory, 0x19e01, 1) != 2
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x25374, 0x10, "df6a819a5c9cfa469b4077cb71c7a299028a08419b523c1b570699d281334f8c")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e"))
        return result;
    const auto language = read(memory, 0x1c5da, 2), word = read(memory, 0x1c5ba, 2);
    if (!language || (*language != 0x0c33 && *language != 0x0d22) || !word) return result;
    const bool german = *language == 0x0d22;
    const auto target = static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*word);
    if (target != (german ? 0x1d0ae : 0x1cfba)
        || !matches(memory, static_cast<std::uint32_t>(target), german ? 39U : 37U, german
            ? "ff77f3bab6c35877244ae7b754ccdff6817201da7457b825e94dad103b9d68c4"
            : "5c053a837e6047ea4ff0d364360993e0c837f156f8252514c9819e9fa32a4378"))
        return result;
    const auto stream = memory.read_linear_range(static_cast<std::uint32_t>(target), 6);
    if (!stream || (*stream)[0] != 0x16 || (*stream)[3] != 0x10 || (*stream)[5] < 0x20) return result;
    const auto offset = std::min<std::uint32_t>((*stream)[2], 0x30U) * 0xa0U + (*stream)[1];
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset) return result;
    const auto foreground = 0x1f8ecU + ((*stream)[4] & 15U) * 8U;
    const auto applied = memory.apply({"deuteros-research-after-none-marker-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, cursor},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, foreground}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.stream = static_cast<std::uint32_t>(target); result.next_glyph = result.stream + 5U;
    result.cursor = cursor; result.foreground = foreground;
    result.accepted = true; result.error.clear();
    return result;
}
} // namespace eon

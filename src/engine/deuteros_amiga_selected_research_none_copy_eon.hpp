#pragma once

#include "engine/deuteros_amiga_research_status_none_eon.hpp"

namespace eon {

// Stage just the selected German table word and its terminated string
// while the title's selected-language read buffer is still owned.
[[nodiscard]] inline bool transfer_deuteros_research_none_german(
    std::uint64_t generation, const NativeRuntimeMemory& source, NativeRuntimeMemory& destination) {
    using namespace deuteros_action_button_detail;
    if (!generation) return false;
    const auto prior_word = destination.read_linear_range(0x1c516, 2);
    const auto prior_text = destination.read_linear_range(0x1caf3, 6);
    constexpr auto word_hash = "428769051e811d9f578575d53a0bb0185133679238067b2dea29fc4639f2483a";
    constexpr auto text_hash = "b3e03e4d213aa524b60f8e06e58afbc8b8fde8f04e9e1b56eaac845824f8fa43";
    constexpr auto old_word_hash = "7c4a7f1fd03c555eb1007497554349dc4c27c6aa904d776011532437536af5ce";
    constexpr auto old_text_hash = "20b3c8866b82ccfda5c800398de6024c70b2826bcb1e87f5823ffcd78429c4e5";
    // A re-entry may reuse the already verified destination after the
    // language workspace has been repurposed by the running game.
    if (prior_word && prior_text && to_hex(sha256(*prior_word)) == word_hash
        && to_hex(sha256(*prior_text)) == text_hash) return true;
    if (read(source, 0x1c5da, 2) != 0x0d22) return false;
    const auto word = source.read_linear_range(0x295d4, 2);
    const auto text = source.read_linear_range(0x29bb1, 6);
    if (!word || !text || !prior_word || !prior_text || to_hex(sha256(*word)) != word_hash
        || to_hex(sha256(*text)) != text_hash) return false;
    const auto old_word = to_hex(sha256(*prior_word)), old_text = to_hex(sha256(*prior_text));
    if ((old_word != old_word_hash && old_word != word_hash)
        || (old_text != old_text_hash && old_text != text_hash)) return false;
    if (old_word == word_hash && old_text == text_hash) return true;
    NativeRuntimeEffectBatch batch{"deuteros-research-none-german-" + std::to_string(generation), true, {}};
    const auto copy = [&batch](std::uint32_t at, const auto& bytes) {
        for (std::size_t i = 0; i < bytes.size(); ++i)
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, at + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, bytes[i]});
    };
    copy(0x1c516, *word);
    copy(0x1caf3, *text);
    return destination.apply(batch).accepted;
}

} // namespace eon

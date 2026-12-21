#pragma once

#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "engine/deuteros_atari_state0_game_entry.hpp"

namespace eon {

struct DeuterosAtariState0InitialDispatch {
    std::uint64_t generation = 0;
    std::uint16_t selection = 0;
    std::uint32_t logical_offset = 0;
    bool second_read = false;
    std::uint32_t stop_before_address = 0;
};

// After the interrupt service completes, the saved D0 selects a raw
// source offset. The source first reads $200 bytes to $179a2 and may
// read them again to $273a2. The caller owns the interrupt status word.
[[nodiscard]] inline std::optional<DeuterosAtariState0InitialDispatch>
advance_deuteros_atari_state0_initial_dispatch(
    const std::span<const std::uint8_t> loaded, const std::span<const std::uint8_t> disk,
    const DeuterosAtariState0GameEntry& entry, const DeuterosAtariState0InterruptTrap& interrupt,
    const bool interrupts_completed, const std::uint16_t input_status) {
    if (!entry.generation || entry.generation != interrupt.generation || !interrupts_completed
        || interrupt.interrupt_callback != 0x13758 || interrupt.stop_before_address != 0x13732
        || entry.saved_d0_word > 4 || loaded.size() != 0x4800 || disk.size() != 737280
        || to_hex(sha256(disk)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(loaded.subspan(0x5b0, 20))) != "2048bb07ac4ac7c3cf0fdc8bdea2f521e220a3e17e13dcc14dc9135599b2c845"
        || to_hex(sha256(loaded.subspan(0x828, 0x66))) != "0b90045367bdac30e8bff19df996f09da1c23fe112c8446c2d87d709cc29d8cb")
        return std::nullopt;
    const auto at = static_cast<std::size_t>(0x5b0 + entry.saved_d0_word * 4U);
    const auto offset = (static_cast<std::uint32_t>(loaded[at]) << 24U)
        | (static_cast<std::uint32_t>(loaded[at + 1]) << 16U)
        | (static_cast<std::uint32_t>(loaded[at + 2]) << 8U) | loaded[at + 3];
    const auto bytes = read_deuteros_atari_physical_raw_range(disk, offset, 0x200);
    if (!bytes) return std::nullopt;
    const bool nonzero = (*bytes)[0] || (*bytes)[1] || (*bytes)[2] || (*bytes)[3];
    // The source's table offsets all have a zero low byte. The polling
    // loop at $13a80 waits for bit 1 of the interrupt status to clear.
    if (nonzero && (offset & 0xffU)) return std::nullopt;
    return DeuterosAtariState0InitialDispatch{entry.generation, entry.saved_d0_word,
        offset, nonzero, (input_status & 2U) ? 0x13a80U : 0x138eaU};
}

struct DeuterosAtariState0InputPoll {
    std::uint64_t generation = 0;
    std::uint16_t input_status = 0;
    bool first_latch = false;
    std::uint32_t stop_before_address = 0;
};

// The caller must own completion of the sprite, display setup and
// animation services before supplying the interrupt status at $13914.
[[nodiscard]] inline std::optional<DeuterosAtariState0InputPoll>
advance_deuteros_atari_state0_first_input(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialDispatch& dispatch, const std::uint64_t generation,
    const bool display_services_completed, const std::uint16_t input_status,
    const bool busy, const std::uint16_t pending_input) {
    if (!generation || generation != dispatch.generation || !display_services_completed
        || dispatch.stop_before_address != 0x138ea || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(loaded.subspan(0x714, 0x36))) !=
            "0a39b47f7e8911e99a3d6661cfce45e7d72c0130163398c23e6a27c295f02695")
        return std::nullopt;
    const bool latch = (input_status & 2U) != 0;
    const auto stop = !busy && latch && !(pending_input & 1U) ? 0x13944U : 0x1394aU;
    return DeuterosAtariState0InputPoll{generation, input_status, latch, stop};
}

} // namespace eon

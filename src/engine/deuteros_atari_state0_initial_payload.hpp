#pragma once

#include "engine/deuteros_atari_state0_initial_dispatch.hpp"

namespace eon {

struct DeuterosAtariState0InitialPayload {
    std::uint64_t generation = 0;
    std::uint32_t logical_offset = 0;
    std::uint32_t requested_bytes = 0;
    std::vector<std::uint8_t> scratch_read;
    std::vector<std::uint8_t> payload_read;
};

// $13a42 reads a $200-byte header to $179a2. The raw reader
// transfers two sectors for that request. At $13a60 the first
// longword becomes the length of the second read to $273a2.
// Retain the sector padding actually written by the raw reader.
[[nodiscard]] inline std::optional<DeuterosAtariState0InitialPayload>
read_deuteros_atari_state0_initial_payload(
    const std::span<const std::uint8_t> loaded, const std::span<const std::uint8_t> disk,
    const DeuterosAtariState0InitialDispatch& dispatch) {
    if (!dispatch.generation || dispatch.selection > 4 || loaded.size() != 0x4800
        || disk.size() != DeuterosAtariDisk::standard_size
        || to_hex(sha256(disk)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2")
        return std::nullopt;
    const auto at = static_cast<std::size_t>(0x5b0 + dispatch.selection * 4U);
    const auto offset = (static_cast<std::uint32_t>(loaded[at]) << 24U)
        | (static_cast<std::uint32_t>(loaded[at + 1]) << 16U)
        | (static_cast<std::uint32_t>(loaded[at + 2]) << 8U) | loaded[at + 3];
    if (offset != dispatch.logical_offset) return std::nullopt;
    auto scratch = read_deuteros_atari_physical_raw_range(disk, offset, 0x400);
    if (!scratch) return std::nullopt;
    const auto length = (static_cast<std::uint32_t>((*scratch)[0]) << 24U)
        | (static_cast<std::uint32_t>((*scratch)[1]) << 16U)
        | (static_cast<std::uint32_t>((*scratch)[2]) << 8U) | (*scratch)[3];
    if ((length != 0) != dispatch.second_read || length > 0x80000U - 0x273a2U)
        return std::nullopt;
    std::vector<std::uint8_t> payload;
    if (length) {
        constexpr std::size_t side = 0x1200, sector = 0x200;
        const auto full = static_cast<std::size_t>(length) / side;
        const auto tail = static_cast<std::size_t>(length) % side;
        const auto transfer = full * side + (tail ? (tail / sector + 1) * sector : 0);
        auto read = read_deuteros_atari_physical_raw_range(disk, offset, transfer);
        if (!read) return std::nullopt;
        payload = std::move(*read);
    }
    return DeuterosAtariState0InitialPayload{dispatch.generation, offset, length,
        std::move(*scratch), std::move(payload)};
}

} // namespace eon

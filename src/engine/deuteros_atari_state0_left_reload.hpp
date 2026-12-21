#pragma once

#include "engine/deuteros_atari_post_wait_dispatch.hpp"
#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "engine/deuteros_atari_state0_initial_palette.hpp"
#include <algorithm>

namespace eon {

// $13a96 sets the current selection to 1, then $139c8 advances to
// $13bda. A successful $133d2 boot signature check selects loader entry 5.
// The failed signature path displays a message and is outside this service.
struct AtariState0LeftSelection {
    std::uint64_t generation;
    std::uint32_t branch, loader_selection, boot_signature;
};

[[nodiscard]] inline std::optional<AtariState0LeftSelection> select_atari_state0_left(
    std::span<const std::uint8_t> game, const DeuterosAtariState0InitialPayload& payload,
    const AtariPostWaitDispatch& dispatch, std::uint16_t clock, unsigned selection,
    bool gate, std::span<const std::uint8_t> disk) {
    if (!payload.generation || payload.logical_offset != 0x16800
        || payload.payload_read.size() < 42
        || payload.payload_read[38] || payload.payload_read[39]
        || payload.payload_read[40] || payload.payload_read[41] || selection || gate
        || dispatch.address != 0x13a96 || (clock & 1U)
        || (dispatch.latch & ~0x101U) || !(dispatch.latch & 0x100U)
        || (dispatch.latch & 1U) || game.size() != 0x4800
        || to_hex(sha256(game)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || disk.size() != DeuterosAtariDisk::standard_size
        || to_hex(sha256(disk)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
        return std::nullopt;
    const auto boot = read_deuteros_atari_physical_raw_range(disk, 0, 0x400);
    if (!boot || to_hex(sha256(*boot)) !=
        "bb1c4c31710bfa64ebfd4dcdc4cea44719407fc6dc99c3d1ee1dc17569b36813")
        return std::nullopt;
    const auto signature = (static_cast<std::uint32_t>((*boot)[0x3fc]) << 24U)
        | (static_cast<std::uint32_t>((*boot)[0x3fd]) << 16U)
        | (static_cast<std::uint32_t>((*boot)[0x3fe]) << 8U) | (*boot)[0x3ff];
    if (signature != 0x4452f018) return std::nullopt;
    return AtariState0LeftSelection{payload.generation, 0x13a96, 5, signature};
}

struct AtariState0LeftReload {
    std::uint64_t generation;
    std::uint32_t stop_before_address, incoming_d0;
    std::size_t floppy_reads, intermediate_copy_bytes;
    std::vector<std::uint8_t> intro_memory;
};

// $1ec0 dispatches selector 5 to $1f52. Its first read, intermediate
// copy and second read differ from selector 1's single contiguous read.
// The second read overwrites the intermediate destination. Return before
// executing $b000, with the source's D0 selector preserved.
[[nodiscard]] inline std::optional<AtariState0LeftReload> reload_atari_state0_left(
    std::span<const std::uint8_t> disk, const AtariState0LeftSelection& selection,
    std::uint32_t screen_25f0, std::uint32_t screen_25f4) {
    if (!selection.generation || selection.branch != 0x13a96 || selection.loader_selection != 5
        || selection.boot_signature != 0x4452f018 || screen_25f0 != 0xb000
        || screen_25f4 != 0x71100 || disk.size() != DeuterosAtariDisk::standard_size
        || to_hex(sha256(disk)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
        return std::nullopt;
    const auto loader = read_deuteros_atari_physical_raw_range(disk, 0x2400, 0x1200);
    const auto first = read_deuteros_atari_physical_raw_range(disk, 0x55800, 0xb400);
    const auto second = read_deuteros_atari_physical_raw_range(disk, 0x60c00, 0x4c800);
    if (!loader || !first || !second
        || to_hex(sha256(*loader)) != "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7"
        || to_hex(sha256(*first)) != "1c42e16455e63f5085253d65ead2e209a086cb07f084760010e6466899f9d391"
        || to_hex(sha256(*second)) != "52f447140cf8405119cd0420def9c9a991074f0ebd68df43028bc3e7f61473ad")
        return std::nullopt;
    constexpr std::size_t copy_offset = 0x57a00 - 0xb000, copy_size = 0x9392;
    std::vector<std::uint8_t> memory(0x57c00);
    std::copy(first->begin(), first->end(), memory.begin());
    std::copy_n(memory.begin() + 6, copy_size, memory.begin() + copy_offset);
    std::copy(second->begin(), second->end(), memory.begin() + 0xb400);
    if (to_hex(sha256(memory)) != "b061fc3353dd9636ebed54a8cf82610cb96497e349dc4b54fac8c01883559ed7")
        return std::nullopt;
    return AtariState0LeftReload{selection.generation, 0xb000, 5, 78, copy_size, std::move(memory)};
}

} // namespace eon

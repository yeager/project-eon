#pragma once

#include "engine/deuteros_atari_intro_selector2.hpp"

namespace eon {
struct AtariIntroSelector2Loader {
    std::uint64_t generation;
    std::uint32_t stop_before, incoming_d0, table_entry;
    std::vector<std::uint8_t> game;
};

// $1e00..$1e24 supplies the loader stack. $1ec4 saves $25fc,
// $1edc requires an owned XBIOS 26 return, and $1ee2 selects the
// already-established $71100 screen branch. The other screen branch
// calls $2600/$2f22 and is outside this projection.
[[nodiscard]] inline std::optional<AtariIntroSelector2Loader> project_atari_intro_selector2_loader(
    const AtariIntroSelector2Receipt& receipt,
    std::span<const std::uint8_t> disk1, std::span<const std::uint8_t> disk2,
    std::uint32_t screen_25f4, bool supexec_stack_returned) {
    if (!receipt.generation() || receipt.selector()!=2 || receipt.source_address()!=0x271f8
        || receipt.copy_destination()!=0x57a00 || receipt.saved_b006().size()!=0x9392
        || screen_25f4!=0x71100 || !supexec_stack_returned
        || disk1.size()!=DeuterosAtariDisk::standard_size
        || disk2.size()!=DeuterosAtariDisk::standard_size
        || to_hex(sha256(disk1))!="aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
        || to_hex(sha256(disk2))!="5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193")
        return std::nullopt;
    const auto loader = disk1.subspan(0x4800, 0x1200);
    if (to_hex(sha256(loader))!="2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7"
        || to_hex(sha256(loader.subspan(0xc4,0x5a)))!="d62d3c7cd2c46da645ec9977a051a2fb53dcaa830d4b4637f05dfa6d9ea5bdb1"
        || to_hex(sha256(loader.subspan(0xac,24)))!="9c9dc2b762a542d3ba8f1a2be1e7abdbd6ae91ef4e5d9ff58c77893afe4d2b4f")
        return std::nullopt;
    const auto longword = [](std::span<const std::uint8_t> b, std::size_t p) {
        return (static_cast<std::uint32_t>(b[p])<<24U)
            | (static_cast<std::uint32_t>(b[p+1])<<16U)
            | (static_cast<std::uint32_t>(b[p+2])<<8U) | b[p+3];
    };
    // $1ef8..$1f06 indexes the table with 2. $1f50 branches to
    // $1f1a, which supplies D1=$13200, D0=$4800 and D2=4.
    const auto entry = longword(loader, 0xac + receipt.selector() * 4);
    if (entry != 0x1f50 || longword(loader, 0x11c) != 0x13200
        || longword(loader, 0x122) != 0x4800 || longword(loader, 0x128) != 4)
        return std::nullopt;
    auto game = read_deuteros_atari_physical_raw_range(disk2, 0x4800, 0x4800);
    if (!game || to_hex(sha256(*game))!="78b1755e6bdd25de58c969a1a471d6247f55181565ef111d496bb8bb1bf9714c"
        || longword(*game, 2) != 0x1387e) return std::nullopt;
    return AtariIntroSelector2Loader{receipt.generation(), 0x13200, 2, entry, std::move(*game)};
}
} // namespace eon

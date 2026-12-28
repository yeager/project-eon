#pragma once

#include "data/sha256.hpp"
#include "engine/deuteros_amiga_earth_zoom_pixels_eon.hpp"

#include <array>
#include <stdexcept>
#include <vector>

namespace eon::test {

// The two result hashes were checked against the bounded $2f88e 68000
// routine with the pinned ADF and the deterministic initial buffers below.
inline void check_deuteros_amiga_earth_zoom_pixels(std::span<const std::uint8_t> disk) {
    if (disk.size() != 0xdc000 || to_hex(sha256(disk)) !=
        "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38")
        throw std::runtime_error("Earth zoom test requires its pinned ADF");
    const auto source = [&](std::size_t address, std::size_t size, std::string_view hash) {
        const auto bytes = disk.subspan(address + 0x5b000U, size);
        if (to_hex(sha256(bytes)) != hash) throw std::runtime_error("Earth zoom sprite source differs");
        return bytes;
    };
    const std::array<std::span<const std::uint8_t>, 3> sprites{
        source(0x75582, 6303, "0e996dcf5a3f8f2aa3e1de00b51eb9f832d7fa8c9995f2ae4bd66d4bc339e071"),
        source(0x44f10, 2272, "5f6b3702ac56c7992142db83dec8366aacaa704c615b7e254af843f9e94dfc50"),
        source(0x43940, 1152, "4dddf0c6780f091edd65387aa3818ac8c5ccc54a537124d0c65d68198f450ff1")};
    constexpr std::array<std::string_view, 3> scratch_hashes{
        "a433afc2cc872bc320175e15b638bd2021cb08feb9d1082a515c9b8eb1466ead",
        "549618611664f995df21b868adcebc0c6fe781b6a89abe1e6f8ecca35aa31ebc",
        "fb8eb381dea4d1fdf80d5feb13b55d594bca5f22e03058f51944d03a3e3ec4dc"};
    constexpr std::array<std::string_view, 3> display_hashes{
        "be576db50353378ddd69d6a08f5ae1785c74103df5b5fe5e0f8b23833956584b",
        "a5bfe4854be56952086e98b95bb181112bd199dc8c1d324c7afff374e043ab74",
        "f7a07859b85b9269d47c292401311f3f2dffccc635ee1503c5e1322232cc19f4"};
    std::uint32_t state = 0x73c2a419;
    const auto pattern = [&state] {
        std::vector<std::uint8_t> bytes(0x7d00);
        for (auto& byte : bytes) {
            state ^= state << 13U; state ^= state >> 17U; state ^= state << 5U;
            byte = static_cast<std::uint8_t>(state);
        }
        return bytes;
    };
    for (unsigned seed = 0; seed < scratch_hashes.size(); ++seed) {
        state = 0x73c2a419U + seed;
        auto scratch = pattern(), display = pattern();
        if (!deuteros_amiga_earth_zoom_detail::reconstruct(scratch, display, sprites)
            || to_hex(sha256(scratch)) != scratch_hashes[seed]
            || to_hex(sha256(display)) != display_hashes[seed])
            throw std::runtime_error("Earth zoom pixels differ from the source routine");
    }
    auto scratch = pattern(), display = pattern();
    auto truncated = sprites;
    truncated[1] = truncated[1].first(4);
    if (deuteros_amiga_earth_zoom_detail::reconstruct(scratch, display, truncated))
        throw std::runtime_error("Earth zoom accepted a truncated sprite");
}

} // namespace eon::test

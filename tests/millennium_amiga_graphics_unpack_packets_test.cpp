#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_graphics_unpack_packets.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace {
void require(bool condition) {
    if (!condition) throw std::runtime_error("Millennium Amiga graphics packets regression");
}
}

int main(int argc, char** argv) {
    require(argc == 2);
    const auto archive = eon::ZipArchive::open_verified(
        std::filesystem::path(argv[1]) / "Millennium 2.2 (1989)(Software Studios)[cr Defjam - CCS - Spreadpoint].zip",
        "ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd");
    const auto image = archive.extract_asset_by_sha256(
        "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c");
    require(image.has_value());
    const eon::AmigaAdf disk(*image);
    const auto stage = disk.bytes(0x6e000, 0x24200);
    const auto prefix = eon::millennium_amiga_graphics_unpack_prefix(
        stage, 0x41994, 0x42694, 0x10000, 0x50, 0xc8);
    require(prefix.has_value());
    const auto packets = eon::millennium_amiga_graphics_unpack_packets(
        stage, *prefix, 0x10000, 0x17d00);
    require(packets && packets->destination == 0x10000
        && packets->a4_after == 0x426af && packets->a5_after == 0x10020
        && packets->d6_after == 4 && packets->d7_after == 200
        && packets->d5_after == 4 && packets->d2_after == 0
        && packets->next_instruction == 0x419b4);
    require(std::all_of(packets->bytes.begin(), packets->bytes.begin()+8,
        [&](auto byte) { return byte == stage[0x1695]; }));
    require(std::equal(packets->bytes.begin()+8, packets->bytes.end(), stage.begin()+0x1697));
    auto detached = *prefix;
    detached.a4++;
    require(!eon::millennium_amiga_graphics_unpack_packets(stage, detached, 0x10000, 0x17d00));
    require(!eon::millennium_amiga_graphics_unpack_packets(stage, *prefix, 0x10000, 0x1001f));
    auto altered = std::vector<std::uint8_t>(stage.begin(), stage.end());
    altered[0x1697] ^= 1;
    require(!eon::millennium_amiga_graphics_unpack_packets(altered, *prefix, 0x10000, 0x17d00));
}

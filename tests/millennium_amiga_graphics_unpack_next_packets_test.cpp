#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_graphics_unpack_next_packets.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace {
void require(bool condition) {
    if (!condition) throw std::runtime_error("Millennium Amiga next graphics packets regression");
}
}

int main(int argc, char** argv) {
    require(argc == 2);
    const auto archive=eon::ZipArchive::open_verified(
        std::filesystem::path(argv[1]) / "Millennium 2.2 (1989)(Software Studios)[cr Defjam - CCS - Spreadpoint].zip",
        "ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd");
    const auto image=archive.extract_asset_by_sha256(
        "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c");
    require(image.has_value());
    const eon::AmigaAdf disk(*image);
    const auto stage=disk.bytes(0x6e000,0x24200);
    const auto prefix=eon::millennium_amiga_graphics_unpack_prefix(
        stage,0x41994,0x42694,0x10000,0x50,0xc8);
    require(prefix.has_value());
    const auto first=eon::millennium_amiga_graphics_unpack_packets(stage,*prefix,0x10000,0x17d00);
    require(first.has_value());
    const auto next=eon::millennium_amiga_graphics_unpack_next_packets(stage,*first,0x10000,0x10000,0x17d00);
    require(next && next->destination==0x10020 && next->a4_after==0x426c2
        && next->a5_after==0x10040 && next->a6_after==0x10028
        && next->d6_after==8 && next->d7_after==199 && next->d5_after==4
        && next->d2_after==0 && next->next_instruction==0x419b4);
    require(std::all_of(next->bytes.begin(),next->bytes.begin()+16,
        [&](auto byte){return byte==stage[0x16b0];}));
    require(std::equal(next->bytes.begin()+16,next->bytes.end(),stage.begin()+0x16b2));
    auto detached=*first;
    detached.a4_after++;
    require(!eon::millennium_amiga_graphics_unpack_next_packets(stage,detached,0x10000,0x10000,0x17d00));
    require(!eon::millennium_amiga_graphics_unpack_next_packets(stage,*first,0x10002,0x10000,0x17d00));
    auto altered=std::vector<std::uint8_t>(stage.begin(),stage.end());
    altered[0x16b2]^=1;
    require(!eon::millennium_amiga_graphics_unpack_next_packets(altered,*first,0x10000,0x10000,0x17d00));
}

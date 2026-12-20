#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_graphics_unpack_row_packet.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace {
void require(bool condition) {
    if (!condition) throw std::runtime_error("Millennium Amiga row graphics packet regression");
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
    const auto next=eon::millennium_amiga_graphics_unpack_next_packets(
        stage,*first,0x10000,0x10000,0x17d00);
    require(next.has_value());
    const auto words=eon::millennium_amiga_graphics_unpack_word_packets(stage,*next,0x10000,0x17d00);
    require(words.has_value());
    const auto row=eon::millennium_amiga_graphics_unpack_row_packet(stage,*words,0x10000,0x17d00);
    require(row && row->destination==0x10048 && row->a4_after==0x426cc
        && row->a5_after==0x10058 && row->a6_after==0x10050
        && row->d6_after==16 && row->d7_after==198 && row->d5_after==4
        && row->d2_after==0 && row->next_instruction==0x419b4);
    require(std::all_of(row->bytes.begin(),row->bytes.end(),
        [&](auto byte){return byte==stage[0x16cb];}));
    auto detached=*words;
    detached.a5_after++;
    require(!eon::millennium_amiga_graphics_unpack_row_packet(stage,detached,0x10000,0x17d00));
    detached=*words;
    detached.bytes[0]^=1;
    require(!eon::millennium_amiga_graphics_unpack_row_packet(stage,detached,0x10000,0x17d00));
    require(!eon::millennium_amiga_graphics_unpack_row_packet(stage,*words,0x10000,0x10057));
    auto altered=std::vector<std::uint8_t>(stage.begin(),stage.end());
    altered[0x16cb]^=1;
    require(!eon::millennium_amiga_graphics_unpack_row_packet(altered,*words,0x10000,0x17d00));
}

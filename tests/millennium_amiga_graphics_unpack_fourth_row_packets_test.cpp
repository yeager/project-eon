#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_graphics_unpack_fourth_row_packets.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga fourth row packets regression at "+std::to_string(line));
}
#define require(condition) require_impl((condition),__LINE__)
}

int main(int argc,char** argv) {
    require(argc==2);
    const auto archive=eon::ZipArchive::open_verified(
        std::filesystem::path(argv[1]) / "Millennium 2.2 (1989)(Software Studios)[cr Defjam - CCS - Spreadpoint].zip",
        "ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd");
    const auto image=archive.extract_asset_by_sha256(
        "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c");
    require(image.has_value());
    const eon::AmigaAdf disk(*image);
    const auto stage=disk.bytes(0x6e000,0x24200);
    const auto prefix=eon::millennium_amiga_graphics_unpack_prefix(stage,0x41994,0x42694,0x10000,0x50,0xc8);
    require(prefix.has_value());
    const auto first=eon::millennium_amiga_graphics_unpack_packets(stage,*prefix,0x10000,0x17d00);
    require(first.has_value());
    const auto next=eon::millennium_amiga_graphics_unpack_next_packets(stage,*first,0x10000,0x10000,0x17d00);
    require(next.has_value());
    const auto words=eon::millennium_amiga_graphics_unpack_word_packets(stage,*next,0x10000,0x17d00);
    require(words.has_value());
    const auto row=eon::millennium_amiga_graphics_unpack_row_packet(stage,*words,0x10000,0x17d00);
    require(row.has_value());
    const auto literal=eon::millennium_amiga_graphics_unpack_literal_packet(stage,*row,0x10000,0x17d00);
    require(literal.has_value());
    const auto second=eon::millennium_amiga_graphics_unpack_second_row_packet(stage,*literal,0x10000,0x17d00);
    require(second.has_value());
    const auto third=eon::millennium_amiga_graphics_unpack_third_row_packets(stage,*second,0x10000,0x17d00);
    require(third.has_value());
    const auto fourth=eon::millennium_amiga_graphics_unpack_fourth_row_packets(stage,*third,0x10000,0x17d00);
    require(fourth && fourth->destination==0x10098 && fourth->a4_after==0x42716
        && fourth->a5_after==0x100c0 && fourth->a6_after==0x100a0
        && fourth->d6_after==4 && fourth->d7_after==196 && fourth->d5_after==4
        && fourth->d2_after==0 && fourth->next_instruction==0x419b4);
    require(std::all_of(fourth->bytes.begin(),fourth->bytes.begin()+16,
        [&](auto byte){return byte==stage[0x16fe];}));
    require(std::all_of(fourth->bytes.begin()+16,fourth->bytes.begin()+20,
        [&](auto byte){return byte==stage[0x1700];}));
    require(std::equal(fourth->bytes.begin()+20,fourth->bytes.end(),stage.begin()+0x1702));
    auto detached=*third;
    detached.a6_after++;
    require(!eon::millennium_amiga_graphics_unpack_fourth_row_packets(stage,detached,0x10000,0x17d00));
    detached=*third;
    detached.bytes[0]^=1;
    require(!eon::millennium_amiga_graphics_unpack_fourth_row_packets(stage,detached,0x10000,0x17d00));
    require(!eon::millennium_amiga_graphics_unpack_fourth_row_packets(stage,*third,0x10000,0x100bf));
    auto altered=std::vector<std::uint8_t>(stage.begin(),stage.end());
    altered[0x1702]^=1;
    require(!eon::millennium_amiga_graphics_unpack_fourth_row_packets(altered,*third,0x10000,0x17d00));
}

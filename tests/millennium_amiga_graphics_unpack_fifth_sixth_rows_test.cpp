#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_graphics_unpack_fifth_sixth_rows.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga fifth/sixth rows regression at "+std::to_string(line));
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
    require(fourth.has_value());
    const auto rows=eon::millennium_amiga_graphics_unpack_fifth_sixth_rows(stage,*fourth,0x10000,0x17d00);
    require(rows && rows->destination==0x100c0 && rows->a4_after==0x4274c
        && rows->a5_after==0x10110 && rows->a6_after==0x100f0
        && rows->d6_after==4 && rows->d7_after==194 && rows->d5_after==4
        && rows->d2_after==0 && rows->next_instruction==0x419b4);
    for (std::size_t row_index=0;row_index<2;++row_index) {
        const auto src=0x1716+27*row_index;
        const auto dst=40*row_index;
        require(std::all_of(rows->bytes.begin()+dst,rows->bytes.begin()+dst+16,
            [&](auto byte){return byte==stage[src+1];}));
        require(std::equal(rows->bytes.begin()+dst+16,rows->bytes.begin()+dst+40,stage.begin()+src+3));
    }
    auto detached=*fourth;
    detached.a6_after++;
    require(!eon::millennium_amiga_graphics_unpack_fifth_sixth_rows(stage,detached,0x10000,0x17d00));
    detached=*fourth;
    detached.bytes[0]^=1;
    require(!eon::millennium_amiga_graphics_unpack_fifth_sixth_rows(stage,detached,0x10000,0x17d00));
    require(!eon::millennium_amiga_graphics_unpack_fifth_sixth_rows(stage,*fourth,0x10000,0x1010f));
    auto altered=std::vector<std::uint8_t>(stage.begin(),stage.end());
    altered[0x1734]^=1;
    require(!eon::millennium_amiga_graphics_unpack_fifth_sixth_rows(altered,*fourth,0x10000,0x17d00));
}

#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_graphics_unpack_word_packets.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace {
void require(bool condition) {
    if (!condition) throw std::runtime_error("Millennium Amiga word graphics packets regression");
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
    require(words && words->destination==0x10040 && words->a4_after==0x426ca
        && words->a5_after==0x10048 && words->a6_after==0x10028
        && words->d6_after==4 && words->d7_after==199 && words->d5_after==4
        && words->d2_after==0 && words->next_instruction==0x419b4);
    require(words->bytes[0]==stage[0x16c4] && words->bytes[1]==stage[0x16c3]
        && words->bytes[2]==stage[0x16c4] && words->bytes[3]==stage[0x16c3]);
    require(std::equal(words->bytes.begin()+4,words->bytes.end(),stage.begin()+0x16c6));
    auto detached=*next;
    detached.a6_after++;
    require(!eon::millennium_amiga_graphics_unpack_word_packets(stage,detached,0x10000,0x17d00));
    detached=*next;
    detached.bytes[0]^=1;
    require(!eon::millennium_amiga_graphics_unpack_word_packets(stage,detached,0x10000,0x17d00));
    require(!eon::millennium_amiga_graphics_unpack_word_packets(stage,*next,0x10000,0x10047));
    auto altered=std::vector<std::uint8_t>(stage.begin(),stage.end());
    altered[0x16c3]^=1;
    require(!eon::millennium_amiga_graphics_unpack_word_packets(altered,*next,0x10000,0x17d00));
}

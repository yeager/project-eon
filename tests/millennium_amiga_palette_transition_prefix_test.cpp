#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_palette_transition_prefix.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga palette prefix regression at "+std::to_string(line));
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
    const auto prefix=eon::millennium_amiga_palette_transition_prefix(
        stage,0x41acc,0x41f50,0x41f70,0x650fc,0x42592,0x676000);
    require(prefix && prefix->call==0x42408 && prefix->return_address==0x4240c
        && prefix->graphics_vector==-0xc0 && prefix->a0==0x418a4 && prefix->a1==0x42370
        && prefix->a4==0x42370 && prefix->a5==0x42390 && prefix->a6==0x676000
        && prefix->saved_a3_address==0x650f8 && prefix->saved_a3==0x41f50
        && prefix->d5_word==0xffff && prefix->d6_word==0xffff && prefix->d7_word==14);
    require(prefix->rgb4[0]==0 && prefix->rgb4[1]==0);
    require(!eon::millennium_amiga_palette_transition_prefix(stage,0x41acc,0x41f50,0x41f70,0x650fc,0x42594,0x676000));
    require(!eon::millennium_amiga_palette_transition_prefix(stage,0x41acc,0x41f50,0x41f70,0x650fc,0x42592,0));
    auto altered=std::vector<std::uint8_t>(stage.begin(),stage.end());
    altered[0xf70]^=1;
    require(!eon::millennium_amiga_palette_transition_prefix(altered,0x41acc,0x41f50,0x41f70,0x650fc,0x42592,0x676000));
}

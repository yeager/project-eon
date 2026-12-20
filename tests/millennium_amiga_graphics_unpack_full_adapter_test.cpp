#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_graphics_unpack_full_adapter.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga full unpack regression at "+std::to_string(line));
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
    const auto decoded=eon::millennium_amiga_graphics_unpack_decode(stage,0x10000,0x17d00,205);
    require(decoded && decoded->writes.size()==205);
    std::vector<std::uint8_t> prefix;
    for (const auto& word:decoded->writes) {
        prefix.push_back(static_cast<std::uint8_t>(word.value>>8U));
        prefix.push_back(static_cast<std::uint8_t>(word.value));
    }
    const auto full=eon::millennium_amiga_graphics_unpack_full(stage,0x10000,0x17d00,prefix,410);
    require(full && full->already_written_words==205 && full->decoded.writes.size()==15795
        && full->decoded.writes.front().address==0x1019a
        && full->decoded.writes.back().address==0x17cfe && full->decoded.finished);
    prefix[0]^=1;
    require(!eon::millennium_amiga_graphics_unpack_full(stage,0x10000,0x17d00,prefix,410));
    prefix[0]^=1;
    require(!eon::millennium_amiga_graphics_unpack_full(stage,0x10000,0x17d00,prefix,408));
    require(!eon::millennium_amiga_graphics_unpack_full(stage,0x10000,0x17cff,prefix,410));
    auto altered=std::vector<std::uint8_t>(stage.begin(),stage.end());
    altered[0x174f]^=1;
    require(!eon::millennium_amiga_graphics_unpack_full(altered,0x10000,0x17d00,prefix,410));
}

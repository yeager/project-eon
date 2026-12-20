#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_boot_illegal_handler.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga ILLEGAL regression at "+std::to_string(line));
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
    const eon::MillenniumAmigaBootStageEntry entry{0x410bc,0x80000,0x41000,0x7ff7c};
    const auto snapshot=eon::millennium_amiga_boot_stage_snapshot(stage,entry,true);
    require(snapshot.has_value());
    const auto install=eon::millennium_amiga_boot_vector_install(stage,*snapshot,std::nullopt,true);
    require(install.has_value());
    std::array<std::optional<std::uint32_t>,8> words{};
    const auto handler=eon::millennium_amiga_boot_illegal_handler(stage,*install,words,0x7ff78,true);
    require(handler && handler->frame==0x7ff72 && handler->saved_pc==0x410de
        && handler->snapshot==0x4108a && handler->next_vector==0x41172
        && handler->next_illegal==0x410fc && !handler->restored_vector);
    for (const auto& word:handler->data) require(!word);
    require(!eon::millennium_amiga_boot_illegal_handler(stage,*install,words,0x7ff78,false));
    require(!eon::millennium_amiga_boot_illegal_handler(stage,*install,words,0x7ff76,true));
    words[2]=0x12345678;
    require(!eon::millennium_amiga_boot_illegal_handler(stage,*install,words,0x7ff78,true));
    auto known=*install;
    known.old_vector=words[2];
    const auto restored=eon::millennium_amiga_boot_illegal_handler(stage,known,words,0x7ff78,true);
    require(restored && restored->restored_vector==0x12345678 && restored->data[2]==0x12345678);
    auto changed=std::vector<std::uint8_t>(stage.begin(),stage.end());
    changed[0xee]^=1;
    require(!eon::millennium_amiga_boot_illegal_handler(changed,known,words,0x7ff78,true));
}

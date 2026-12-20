#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_boot_vector_install.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga boot vector regression at "+std::to_string(line));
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
    const auto unknown=eon::millennium_amiga_boot_vector_install(stage,*snapshot,std::nullopt,true);
    require(unknown && unknown->vector_address==0x10 && unknown->installed_vector==0x410e0
        && unknown->stack_slot==0x7ff78 && unknown->illegal_instruction==0x410de
        && unknown->handler==0x410e0 && !unknown->old_vector);
    const auto known=eon::millennium_amiga_boot_vector_install(stage,*snapshot,0x12345678,true);
    require(known && known->old_vector==0x12345678);
    require(!eon::millennium_amiga_boot_vector_install(stage,*snapshot,std::nullopt,false));
    auto invalid=*snapshot;
    invalid.values[9]=0;
    require(!eon::millennium_amiga_boot_vector_install(stage,invalid,std::nullopt,true));
    auto changed=std::vector<std::uint8_t>(stage.begin(),stage.end());
    changed[0xd4]^=1;
    require(!eon::millennium_amiga_boot_vector_install(changed,*snapshot,std::nullopt,true));
}

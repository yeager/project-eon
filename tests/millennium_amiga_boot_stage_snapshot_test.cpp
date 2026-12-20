#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_boot_stage_snapshot.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga boot snapshot regression at "+std::to_string(line));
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
    require(snapshot && snapshot->destination==0x4104a && snapshot->stack_save==0x7ff78
        && snapshot->next_instruction==0x410ce && snapshot->a6==0x4108a);
    require(snapshot->known[0] && snapshot->values[0]==0
        && snapshot->known[9] && snapshot->values[9]==0x80000
        && snapshot->known[11] && snapshot->values[11]==0x41000
        && snapshot->known[15] && snapshot->values[15]==0x7ff78);
    for (std::size_t i=0;i<16;++i)
        require(snapshot->known[i]==(i==0 || i==9 || i==11 || i==15));
    require(!eon::millennium_amiga_boot_stage_snapshot(stage,entry,false));
    auto invalid=entry;
    ++invalid.sp;
    require(!eon::millennium_amiga_boot_stage_snapshot(stage,invalid,true));
    auto changed=std::vector<std::uint8_t>(stage.begin(),stage.end());
    changed[0xc2]^=1;
    require(!eon::millennium_amiga_boot_stage_snapshot(changed,entry,true));
}

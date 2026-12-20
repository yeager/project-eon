#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_boot_read.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga boot read regression at "+std::to_string(line));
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
    const auto copied=disk.bytes(0x432,0x3ce);
    const auto stage=disk.bytes(0x6e000,0x24200);
    const auto prefix=eon::millennium_amiga_boot_setup_prefix(copied,0x6629e,0x80000,true);
    require(prefix.has_value());
    const auto motor=eon::millennium_amiga_boot_motor_return(copied,*prefix,true,true);
    require(motor.has_value());
    const auto plan=eon::millennium_amiga_boot_read_plan(copied,*motor,stage,1,1,true,true);
    require(plan && plan->command==0x8002 && plan->request==0x80000
        && plan->disk_generation==1 && plan->next_call==0x6614c);
    std::uint32_t count=0;
    for (const auto& chunk:plan->chunks) {
        require(chunk.destination==0x41000+count && chunk.disk_offset==0x6e000+count);
        require(chunk.length==(count==26*0x1600 ? 0x600 : 0x1600));
        count+=chunk.length;
    }
    require(count==0x24200);
    require(!eon::millennium_amiga_boot_read_plan(copied,*motor,stage,1,2,true,true));
    require(!eon::millennium_amiga_boot_read_plan(copied,*motor,stage,0,0,true,true));
    require(!eon::millennium_amiga_boot_read_plan(copied,*motor,stage,1,1,false,true));
    require(!eon::millennium_amiga_boot_read_plan(copied,*motor,stage,1,1,true,false));
    auto corrupted=std::vector<std::uint8_t>(stage.begin(),stage.end());
    corrupted.back()^=1;
    require(!eon::millennium_amiga_boot_read_plan(copied,*motor,corrupted,1,1,true,true));
}

#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_boot_motor_return.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga boot motor regression at "+std::to_string(line));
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
    const auto prefix=eon::millennium_amiga_boot_setup_prefix(copied,0x6629e,0x80000,true);
    require(prefix.has_value());
    const auto result=eon::millennium_amiga_boot_motor_return(copied,*prefix,true,true);
    require(result && result->virtual_motor_on && result->request==0x80000
        && result->next_call==0x662ca && result->return_address==0x662d0
        && result->destination==0x41000 && result->length==0x24200
        && result->disk_offset==0x6e000);
    require(!eon::millennium_amiga_boot_motor_return(copied,*prefix,false,true));
    require(!eon::millennium_amiga_boot_motor_return(copied,*prefix,true,false));
    auto invalid=*prefix;
    ++invalid.request;
    require(!eon::millennium_amiga_boot_motor_return(copied,invalid,true,true));
    auto modified=std::vector<std::uint8_t>(copied.begin(),copied.end());
    modified[0x110]^=1;
    require(!eon::millennium_amiga_boot_motor_return(modified,*prefix,true,true));
    modified[0x110]^=1;
    modified[0x282]^=1;
    require(!eon::millennium_amiga_boot_motor_return(modified,*prefix,true,true));
}

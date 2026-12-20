#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_boot_stack.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga boot stack regression at "+std::to_string(line));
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
    const auto boot=disk.bytes(0x400,0x400), copied=disk.bytes(0x432,0x3ce);
    const eon::MillenniumAmigaBootMotorOff off{0x80000,0x662d2,true};
    const auto result=eon::millennium_amiga_boot_stack_transfer(boot,copied,off,0x7ff80,true,true);
    require(result && result->initial_sp==0x7ff80 && result->saved_sp_address==0x7ff00
        && result->temporary_sp==0x7fe00 && result->return_slot==0x7ff7c
        && result->return_address==0x662e6 && result->target==0x41000
        && result->request==0x80000);
    require(!eon::millennium_amiga_boot_stack_transfer(boot,copied,off,0x7ff80,false,true));
    require(!eon::millennium_amiga_boot_stack_transfer(boot,copied,off,0x7ff80,true,false));
    require(!eon::millennium_amiga_boot_stack_transfer(boot,copied,off,0x7ff00,true,true));
    require(!eon::millennium_amiga_boot_stack_transfer(boot,copied,off,0x7ff81,true,true));
    auto changed=std::vector<std::uint8_t>(boot.begin(),boot.end());
    changed[0x1e]^=1;
    require(!eon::millennium_amiga_boot_stack_transfer(changed,copied,off,0x7ff80,true,true));
}

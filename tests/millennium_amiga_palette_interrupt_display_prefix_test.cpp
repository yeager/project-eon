#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_palette_interrupt_display_prefix.hpp"

#include <filesystem>
#include <stdexcept>

int main(int argc,char** argv) {
    if (argc!=2) throw std::runtime_error("Expected media directory");
    const auto archive=eon::ZipArchive::open_verified(
        std::filesystem::path(argv[1]) / "Millennium 2.2 (1989)(Software Studios)[cr Defjam - CCS - Spreadpoint].zip",
        "ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd");
    const auto image=archive.extract_asset_by_sha256(
        "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c");
    if (!image) throw std::runtime_error("Missing verified media");
    const eon::AmigaAdf disk(*image);
    const auto stage=disk.bytes(0x6e000,0x24200);
    const auto run=[&](unsigned enabled,unsigned divider,unsigned countdown,unsigned increment,unsigned accumulator) {
        return eon::millennium_amiga_palette_interrupt_display_prefix(stage,0x49416,0x41eec,
            enabled,divider,countdown,increment,accumulator);
    };
    const auto disabled=run(0,0,6,0,0);
    const auto reloaded=run(255,1,1,0,0);
    const auto carry=run(255,0,0,255,1);
    const auto no_carry=run(255,0,0,0,0);
    if (!disabled || disabled->next_instruction!=0x49562 || disabled->counter_written
        || !reloaded || !reloaded->counter_written || reloaded->counter_after!=6
        || reloaded->accumulator_written || !carry || !carry->accumulator_written
        || carry->accumulator_after!=0
        || reloaded->next_instruction!=0x49562 || !carry || carry->next_target!=0x49562
        || !no_carry || no_carry->next_target!=0x495ae
        || eon::millennium_amiga_palette_interrupt_display_prefix(
            stage,0x49416,0x41eec,255,0,0,0,0,1)->next_target!=0x49592
        || eon::millennium_amiga_palette_interrupt_display_prefix(stage,0x49416,0,255,0,0,0,0))
        throw std::runtime_error("Palette interrupt display prefix mismatch");
}

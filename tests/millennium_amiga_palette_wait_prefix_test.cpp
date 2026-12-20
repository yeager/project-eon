#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_palette_wait_recheck.hpp"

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
    const auto prefix=eon::millennium_amiga_palette_wait_prefix(stage,0x42432,0x42592,0xffffffff);
    if (!prefix || prefix->wait_call!=0x42598 || prefix->wait_return!=0x4259e
        || prefix->counter_address!=0x41edc || prefix->d0!=0x168
        || prefix->d1!=0xffffffff || prefix->d2!=0xffffffff || prefix->next_instruction!=0x424e6
        || eon::millennium_amiga_palette_wait_prefix(stage,0x42432,0x42594,0))
        throw std::runtime_error("Palette wait prefix mismatch");
    const auto interrupt=eon::millennium_amiga_palette_wait_interrupt(stage,*prefix,0xffffffff,true);
    if (!interrupt || interrupt->counter_before!=0xffffffff || interrupt->counter_after!=0
        || interrupt->pending_call!=0x41ee6 || interrupt->call_return!=0x41eec
        || eon::millennium_amiga_palette_wait_interrupt(stage,*prefix,0xffffffff,false)
        || eon::millennium_amiga_palette_wait_interrupt(stage,*prefix,0,true))
        throw std::runtime_error("Palette wait interrupt mismatch");
    // This is an explicit test-side return policy, not an observed interrupt.
    const auto recheck=eon::millennium_amiga_palette_wait_recheck(
        stage,*prefix,*interrupt,0,true);
    auto detached=*interrupt;
    ++detached.call_return;
    if (!recheck || !recheck->counter_changed || !recheck->dbra_taken
        || recheck->d0!=0x167 || recheck->d1!=0xffffffff || recheck->d2!=0
        || recheck->next_instruction!=0x424e0
        || eon::millennium_amiga_palette_wait_recheck(stage,*prefix,*interrupt,0,false)
        || eon::millennium_amiga_palette_wait_recheck(stage,*prefix,*interrupt,1,true)
        || eon::millennium_amiga_palette_wait_recheck(stage,*prefix,detached,0,true))
        throw std::runtime_error("Palette wait recheck mismatch");
}

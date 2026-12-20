#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_palette_final_call.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga palette return regression at "+std::to_string(line));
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
    const auto first=eon::millennium_amiga_palette_transition_prefix(
        stage,0x41acc,0x41f50,0x41f70,0x650fc,0x42592,0x676000);
    require(first.has_value());
    const auto second=eon::millennium_amiga_palette_service_return(
        stage,*first,first->working_bytes,first->rgb4,true);
    require(second && second->call==0x42408 && second->return_address==0x4240c
        && second->a0==0x418a4 && second->a1==0x42370 && second->a4==0x42370
        && second->a5==0x42390 && second->a6==0x676000
        && second->d0_word==16 && second->d4_word==0 && second->d5_word==0xffff
        && second->d6_word==0xffff && second->d7_word==13);
    // Independent byte-oriented reference hashes for the second and final
    // passes, including carries into the existing big-endian palette words.
    const auto palette_hash=[](const auto& words) {
        std::array<std::uint8_t,32> bytes{};
        for (std::size_t i=0;i<words.size();++i) {
            bytes[2*i]=static_cast<std::uint8_t>(words[i]>>8U);
            bytes[2*i+1]=static_cast<std::uint8_t>(words[i]);
        }
        return eon::to_hex(eon::sha256(bytes));
    };
    require(eon::to_hex(eon::sha256(second->working_bytes))=="306c92c210d9440e3de5211a02854d609c5340800648dc28751ff10737bbaffe");
    require(palette_hash(second->rgb4)=="781d27b37db66577cc73b3c2dbfaa2c89c1dee7f40ccae2a6dcc4effe8daf63e");
    const auto final=eon::millennium_amiga_palette_final_call(
        stage,*first,*second,second->working_bytes,second->rgb4,true);
    require(final && final->completed_loop_calls==15 && final->call==0x4242e
        && final->return_address==0x42432 && final->a1==0x41f50 && final->d7_word==0xffff);
    require(eon::to_hex(eon::sha256(final->working_bytes))=="abc82bd5a46d2fe177367a5badd15bb0efc9e2dc812dc9625eb871ead226151e");
    require(palette_hash(final->rgb4)=="2fa35dd4a6a6a68554b36186e1db27d0c2a693078d0696f82c27020721c6f8fe");
    require(!eon::millennium_amiga_palette_final_call(
        stage,*first,*second,second->working_bytes,second->rgb4,false));
    require(!eon::millennium_amiga_palette_service_return(
        stage,*first,first->working_bytes,first->rgb4,false));
    auto changed=first->working_bytes;
    changed[0]^=1;
    require(!eon::millennium_amiga_palette_service_return(stage,*first,changed,first->rgb4,true));
    auto palette=first->rgb4;
    palette[0]^=1;
    require(!eon::millennium_amiga_palette_service_return(stage,*first,first->working_bytes,palette,true));
}

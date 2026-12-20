#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_graphics_unpack_decoder.hpp"
#include "engine/millennium_amiga_graphics_unpack_long_repeat.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

namespace {
void require_impl(bool condition,int line) {
    if (!condition) throw std::runtime_error("Millennium Amiga bounded decoder regression at "+std::to_string(line));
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
    const auto prefix=eon::millennium_amiga_graphics_unpack_prefix(stage,0x41994,0x42694,0x10000,0x50,0xc8);
    require(prefix.has_value());
    const auto first=eon::millennium_amiga_graphics_unpack_packets(stage,*prefix,0x10000,0x17d00);
    require(first.has_value());
    const auto next=eon::millennium_amiga_graphics_unpack_next_packets(stage,*first,0x10000,0x10000,0x17d00);
    require(next.has_value());
    const auto words=eon::millennium_amiga_graphics_unpack_word_packets(stage,*next,0x10000,0x17d00);
    require(words.has_value());
    const auto row=eon::millennium_amiga_graphics_unpack_row_packet(stage,*words,0x10000,0x17d00);
    require(row.has_value());
    const auto literal=eon::millennium_amiga_graphics_unpack_literal_packet(stage,*row,0x10000,0x17d00);
    require(literal.has_value());
    const auto second=eon::millennium_amiga_graphics_unpack_second_row_packet(stage,*literal,0x10000,0x17d00);
    require(second.has_value());
    const auto third=eon::millennium_amiga_graphics_unpack_third_row_packets(stage,*second,0x10000,0x17d00);
    require(third.has_value());
    const auto fourth=eon::millennium_amiga_graphics_unpack_fourth_row_packets(stage,*third,0x10000,0x17d00);
    require(fourth.has_value());
    const auto rows=eon::millennium_amiga_graphics_unpack_fifth_sixth_rows(stage,*fourth,0x10000,0x17d00);
    require(rows.has_value());
    const auto repeat=eon::millennium_amiga_graphics_unpack_long_repeat(stage,*rows,0x10000,0x17d00);
    require(repeat.has_value());

    const auto verify=[&](std::uint32_t count,std::uint32_t destination,const auto& expected) {
        const auto decoded=eon::millennium_amiga_graphics_unpack_decode(stage,0x10000,0x17d00,count);
        require(decoded && decoded->writes.size()==count);
        for (std::size_t i=0;i<expected.size();++i) {
            const auto offset=destination-0x10000+i;
            const auto& word=decoded->writes[offset/2];
            require(word.address==0x10000+offset/2*2);
            if (static_cast<std::uint8_t>(word.value>>(offset%2 ? 0 : 8))!=expected[i])
                throw std::runtime_error("Byte mismatch at count "+std::to_string(count)
                    +" offset "+std::to_string(offset));
        }
        return *decoded;
    };
    verify(16,first->destination,first->bytes);
    verify(32,next->destination,next->bytes);
    verify(36,words->destination,words->bytes);
    verify(44,row->destination,row->bytes);
    verify(56,literal->destination,literal->bytes);
    verify(64,second->destination,second->bytes);
    verify(76,third->destination,third->bytes);
    verify(96,fourth->destination,fourth->bytes);
    auto six=verify(136,rows->destination,rows->bytes);
    require(six.a4==rows->a4_after && six.a5==rows->a5_after && six.a6==rows->a6_after
        && six.d6==rows->d6_after && six.d7==rows->d7_after && six.d5==rows->d5_after
        && six.d2==rows->d2_after && !six.command_pending);
    auto long_run=verify(205,repeat->destination,repeat->bytes);
    require(long_run.a4==repeat->a4_after && long_run.a5==repeat->a5_after
        && long_run.a6==repeat->a6_after && long_run.d6==repeat->d6_after
        && long_run.d7==repeat->d7_after && long_run.d2==0 && !long_run.command_pending);
    // The next command is two literal words. The real stream is hash-bound.
    const auto next_literal=eon::millennium_amiga_graphics_unpack_decode(stage,0x10000,0x17d00,206);
    require(next_literal && next_literal->command_pending && next_literal->d2==1
        && next_literal->a4==0x42753 && next_literal->next_instruction==0x419c0);
    const auto full=eon::millennium_amiga_graphics_unpack_decode(stage,0x10000,0x17d00,16000);
    require(full && full->finished && full->writes.size()==16000
        && full->next_instruction==0x41acc && full->d5==0 && full->d7==0
        && full->d6==0 && full->a6==0x17cd8 && full->a5==0x17d00
        && full->a4==0x44c09 && full->d2==2 && full->command_pending);
    std::vector<std::uint8_t> output;
    output.reserve(full->writes.size()*2);
    for (std::size_t i=0;i<full->writes.size();++i) {
        const auto& word=full->writes[i];
        require(word.address==0x10000+i*2);
        output.push_back(static_cast<std::uint8_t>(word.value>>8U));
        output.push_back(static_cast<std::uint8_t>(word.value));
    }
    require(eon::to_hex(eon::sha256(output))==
        "3813630f431f5082ef4df7ecf033fec09797f1ae17a2b7c6dcec4e8ff2e26530");
    require(!eon::millennium_amiga_graphics_unpack_decode(stage,0x10000,0x17cff,1));
    require(!eon::millennium_amiga_graphics_unpack_decode(stage,0x41000,0x48d00,1));
    require(!eon::millennium_amiga_graphics_unpack_decode(stage,0x10000,0x17d00,16001));
    auto altered=std::vector<std::uint8_t>(stage.begin(),stage.end());
    altered[0x174f]^=1;
    require(!eon::millennium_amiga_graphics_unpack_decode(altered,0x10000,0x17d00,206));
}

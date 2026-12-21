#pragma once

#include "engine/deuteros_atari_startup_second_resource.hpp"

namespace eon {

struct AtariStartupSpriteDrawReceipt {
    std::uint32_t stop_before_address;
    std::size_t blits, written_bytes;
};

// Independently projects the first $18cfe draw pass. The caller must also
// model the intervening $18f6e graphics services before
// claiming live execution reached this pass.
class AtariStartupSpriteDrawProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupSpriteDrawReceipt> project(AtariReloadRam& ram) {
        return project_impl(ram,false);
    }

    // $171d6 repeats $18cfe after the first score pass.
    [[nodiscard]] static std::optional<AtariStartupSpriteDrawReceipt> project_repeat(AtariReloadRam& ram) {
        return project_impl(ram,true);
    }

private:
    [[nodiscard]] static std::optional<AtariStartupSpriteDrawReceipt> project_impl(
        AtariReloadRam& ram,bool repeat) {
        if (!ram.second_resource_projected_ || ram.callback_pending_
            || (repeat ? (!ram.startup_score_projected_ || !ram.sprite_draw_projected_
                || ram.startup_sprite_repeat_projected_
                || !matches(ram,0x171d6,6,"2a23d83fc1ca16c3444b04f59854f0dc991511910920240f0dce2341189c522c")
                || !ram.read(0xb01a,4) || ram.long_at(0xb01a)!=0xb008)
                : ram.sprite_draw_projected_)
            || !matches(ram,0x1716e,10,"001b755d1361d53925fbfd962c99e01cd79ad127cdaea1d34ffdaf8a3f6334ca")
            || !matches(ram,0xb008,2,"0c85b39d1274655a177d66ec7ccffed81b45d06c4105d61207f36ff51c542499")
            || !matches(ram,0x18888,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !matches(ram,0x11646,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !matches(ram,0x18b6a,0x20,"972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
            || !matches(ram,0x18cfe,0x4a,"2cfd293d3b3304beea087731a1c106f37d986a50f36574217c1194fc4856c464")
            || !matches(ram,0x18f6e,0x58,"253c9f52d2af49efe2646885749d24d76c14b885bc4f3e7947131fad2c4d203e")
            || !matches(ram,0x2ca14,0x110,"e4450b3c9b8f980a9a1b712e2951528048b3bc781eae8a5620fd29f440f4d4ee")
            || !matches(ram,0x2d052,4,"ab399877f8e8c99dc72876599a963437387b5445a197d0b28e61f34072636678")
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100
            || ram.word(0xb008)!=0x71 || ram.word(0x18888)!=0)
            return std::nullopt;
        constexpr std::array<const char*,8> hashes{
            "a5d3c8ce976f25a2eb4d4324a28963d6b59c5490959b3f0ceea6dd6f861c364f",
            "2692d91c27b1d409a4448fbd91949e26dfc639c19541199beb4662ffdafda26b",
            "a29b60c59bff4930a7157725a50d57d499631982e84c481163dc6a8ca15032f1",
            "abf64cce7db32b17986c7dda91340e6fa9e9f9a8d0c8557831d673534594dbcb",
            "96636601029b2a25c73dce21faad6e9987a6d5d4ef7aa2b67d4ad85408324efc",
            "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a",
            "80671d880e162559c3c05515c1a24ade7b75808ad4c808a68242799f3dbef967",
            "ebec9556a4a92c8b29d2729c489ef9d47d4d9e8b8a7739164b600686ec4bdc9e"
        };
        struct Write { std::uint32_t address; std::uint8_t value; };
        std::array<Write,1536> writes{};
        std::array<std::uint8_t,32000> touched{};
        std::size_t n=0;
        const auto screen=ram.long_at(0x16e40);
        const auto bank=0x2d2c6U+ram.long_at(0x2d052);
        const auto mask=ram.word(0xb008);
        for (unsigned i=0;i<8;++i) {
            const auto table=0x18b6aU+i*4U;
            const unsigned tile=(mask>>i)&1U ? ram.word(table) : 0x48U+i;
            const unsigned position=ram.word(table+2);
            const auto source=bank+4+(tile/9)*0x700+(tile%9)*12;
            std::array<std::uint8_t,192> packed{};
            for (unsigned row=0;row<16;++row) {
                const auto bytes=ram.read(source+row*112,12);
                if (!bytes) return std::nullopt;
                std::copy(bytes->begin(),bytes->end(),packed.begin()+row*12);
            }
            if (to_hex(sha256(packed))!=hashes[i]) return std::nullopt;
            const auto high=position>>8U;
            const auto destination=screen+(high & 0x7eU)*4+(high & 1U)+(position & 0xffU)*160;
            for (unsigned row=0;row<16;++row) {
                auto at=destination+row*160;
                for (unsigned col=0;col<3;++col) {
                    for (unsigned plane=0;plane<4;++plane) {
                        const auto address=at+plane*2;
                        if (address<screen || address>=screen+32000
                            || touched[address-screen] || n>=writes.size()) return std::nullopt;
                        touched[address-screen]=1;
                        writes[n++]={address,packed[row*12+col*4+plane]};
                    }
                    ++at;
                    if (!(at & 1U)) at+=6;
                }
            }
        }
        if (n!=writes.size()) return std::nullopt;
        // $1716e and the part of $18f6e supplying $18cfe's input.
        if (!repeat) {
            ram.longword(0x2c056,screen);
            ram.word_at(0xb006,0); ram.longword(0xb052,0xb050);
            ram.longword(0xb01a,0xb008); ram.longword(0xb036,0xb024);
            ram.word_at(0xb126,ram.word(0x11646)); ram.longword(0xb04c,0xb03a);
        }
        for (const auto& write:writes) ram.store(write.address,std::span(&write.value,1));
        if (repeat) ram.startup_sprite_repeat_projected_=true;
        else ram.sprite_draw_projected_=true;
        return AtariStartupSpriteDrawReceipt{repeat ? 0x171dcU : 0x18d46U,8,n};
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram, std::uint32_t address,
        std::size_t count, const char* hash) {
        const auto bytes=ram.read(address,count);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon

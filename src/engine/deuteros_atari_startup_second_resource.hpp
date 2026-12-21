#pragma once

#include "engine/deuteros_atari_startup_first_resource.hpp"

namespace eon {

struct AtariSecondResourceReceipt {
    std::uint32_t return_pc, source_address, destination_address;
    std::size_t written_bytes;
};

// The $4e call at $171c8 follows the first resource. The direct planar
// writes do not read the previous screen contents.
class AtariStartupSecondResourceProjection {
public:
    [[nodiscard]] static std::optional<AtariSecondResourceReceipt> project(AtariReloadRam& ram) {
        if (!ram.first_resource_projected_ || ram.second_resource_projected_ || ram.callback_pending_
            || !matches(ram,0x2c664,0xe,"eb03cae3776228da5a9a3634556882f00dc927d0fe8ace768d7389c16b2f6f95")
            || !matches(ram,0x2d27e,4,"acf20393858e975c2b8e9674523830117781a9c0b12ae6b40469418a95be9cf1")
            || !matches(ram,0x63c3e,0xe9,"ce49354c992b9bfd0ef442d249f9431e125e9c0fa05b653e2352609bd39897a4")
            || !matches(ram,0x2cb88,0x36c,"10aa2dcbaaa33c9c8bdc1a6cfe996c55cc96822edb8f82147c0babd9e0993ba9")
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100
            || !ram.read(0x2c046,8)) return std::nullopt;
        const auto index=ram.word(0x2c664), x=ram.word(0x2c666), y=ram.word(0x2c668);
        const auto explicit_base=ram.long_at(0x2c66a);
        const auto extent=ram.word(0x2c66e), stride=ram.word(0x2c670);
        if (index!=0xc2 || x!=15 || y || explicit_base || extent!=0x1f3e || stride!=160)
            return std::nullopt;
        const auto source=0x2d2c6U+ram.long_at(0x2d27e);
        if (source!=0x63c3e || ram.word(source)!=20 || ram.word(source+2)!=0x8010)
            return std::nullopt;
        const auto destination=ram.long_at(0x16e40)+y*stride+x*8U;
        constexpr unsigned groups=5, rows=16, planes=4;
        constexpr std::size_t size=groups*rows*planes*2;
        const auto decoded=AtariStartupPlanarRle::decode<size>(*ram.read(source,0xe9));
        if (!decoded || destination+(planes-1)*2+(rows-1)*stride+(groups-1)*8+2 > 0x78e00)
            return std::nullopt;
        ram.word_at(0x2c046,20); ram.word_at(0x2c048,0x8010);
        ram.word_at(0x2c04a,groups); ram.word_at(0x2c04c,rows);
        for (unsigned plane=0;plane<planes;++plane)
            for (unsigned row=0;row<rows;++row)
                for (unsigned col=0;col<groups;++col) {
                    const auto i=((plane*rows+row)*groups+col)*2;
                    const std::array<std::uint8_t,2> pair{(*decoded)[i],(*decoded)[i+1]};
                    ram.store(destination+plane*2+row*stride+col*8,pair);
                }
        ram.second_resource_projected_=true;
        return AtariSecondResourceReceipt{0x171ce,source,destination,size};
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram, std::uint32_t address,
        std::size_t count, const char* hash) {
        const auto bytes=ram.read(address,count);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon

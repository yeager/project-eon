#pragma once

#include "engine/deuteros_atari_startup_setpalette.hpp"

namespace eon {

// Independently projects the direct planar writes of resource $1e.
// The caller must separately establish the preceding graphics and palette services
// and the return from XBIOS 6 before claiming live execution reached it.
struct AtariStartupResource1eReceipt {
    std::uint32_t return_pc, source_address, destination_address;
    std::size_t written_bytes;
};

class AtariStartupResource1eProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupResource1eReceipt> project(AtariReloadRam& ram) {
        if (!ram.startup_setpalette_serviced_ || ram.startup_resource_1e_projected_
            || ram.callback_pending_
            || !matches(ram,0x2c3c4,0xe,"b36583aef08766c234c18db4ef90f44639a4782d2d14e7a1fa29bf85c5c15da7")
            || !matches(ram,0x2cfd6,4,"36a68288dabc1e78cfd000054f1e9875113ed395ef726ca902a94781751a47d0")
            || !matches(ram,0x422bc,0x4395,"2f268a19381b35c3f7e9b62659ff9c82a193921c8a74063fff9eff220aefa8a5")
            || !matches(ram,0x2cb88,0x36c,"10aa2dcbaaa33c9c8bdc1a6cfe996c55cc96822edb8f82147c0babd9e0993ba9")
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100)
            return std::nullopt;
        const auto index=ram.word(0x2c3c4), x=ram.word(0x2c3c6), y=ram.word(0x2c3c8);
        const auto explicit_base=ram.long_at(0x2c3ca);
        const auto extent=ram.word(0x2c3ce), stride=ram.word(0x2c3d0);
        if (index!=0x18 || x!=3 || y!=16 || explicit_base || extent!=0x1f3e || stride!=160
            || 0x2d2c6U+ram.long_at(0x2cfd6)!=0x422bc
            || ram.word(0x422bc)!=68 || ram.word(0x422be)!=0x80a8)
            return std::nullopt;
        constexpr unsigned groups=17, rows=168, planes=4;
        constexpr std::size_t size=groups*rows*planes*2;
        const auto destination=ram.long_at(0x16e40)+y*stride+x*8U;
        const auto decoded=AtariStartupPlanarRle::decode<size>(*ram.read(0x422bc,0x4395));
        if (!decoded || destination+(planes-1)*2+(rows-1)*stride+(groups-1)*8+2 > 0x78e00)
            return std::nullopt;
        ram.word_at(0x2c046,68); ram.word_at(0x2c048,0x80a8);
        ram.word_at(0x2c04a,groups); ram.word_at(0x2c04c,rows);
        for (unsigned plane=0;plane<planes;++plane)
            for (unsigned row=0;row<rows;++row)
                for (unsigned col=0;col<groups;++col) {
                    const auto i=((plane*rows+row)*groups+col)*2;
                    const std::array<std::uint8_t,2> pair{(*decoded)[i],(*decoded)[i+1]};
                    ram.store(destination+plane*2+row*stride+col*8,pair);
                }
        ram.startup_resource_1e_projected_=true;
        return AtariStartupResource1eReceipt{0x18e6e,0x422bc,destination,size};
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram, std::uint32_t address,
        std::size_t count, const char* hash) {
        const auto bytes=ram.read(address,count);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon

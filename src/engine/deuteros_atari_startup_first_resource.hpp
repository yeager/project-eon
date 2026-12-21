#pragma once

#include "engine/deuteros_atari_startup_entry.hpp"
#include "engine/deuteros_atari_startup_planar_rle.hpp"

namespace eon {

struct AtariFirstResourceReceipt {
    std::uint32_t return_pc, source_address, destination_address;
    std::size_t written_bytes;
};

// The first $4d resource call at $171be uses the planar RLE path
// $2cb88->$2cc08->$2cd04. Only bytes directly written by that path
// become owned. Other screen bytes depend on unprojected startup services.
class AtariStartupFirstResourceProjection {
public:
    [[nodiscard]] static std::optional<AtariFirstResourceReceipt> project(
        AtariReloadRam& ram, const AtariReloadMenuMachine& machine) {
        const auto config = machine.ram.read_byte(0xff8001);
        if (!ram.startup_entry_projected_ || ram.first_resource_projected_ || ram.callback_pending_
            || machine.screen_25f0 != 0xb000 || machine.screen_25f4 != 0x71100
            || machine.workspace_25dc != 0xc8000 || machine.selection_25d8 != ram.selection_
            || machine.resolution || !config || *config < 5
            || !machine.ram.contains(0x71100,32000)
            || !matches(ram,0x16e4e,0x20,"67838fc6d0cc64bd93e199539fe3bc7f6e23ed556d39807945c9a11d7b31120b")
            || !matches(ram,0x2c656,0xe,"ea1d60cdca2068afd8a9f1ed00401cbdbbba7f8df44bd504c99c61da0d17d3be")
            || !matches(ram,0x2d27a,4,"08512d1c9cc7d8b5d700c917e2b750cddc6816bd7946ef45cc44c486ec2919ff")
            || !matches(ram,0x2cb88,0x36c,"10aa2dcbaaa33c9c8bdc1a6cfe996c55cc96822edb8f82147c0babd9e0993ba9")
            || !matches(ram,0x63a74,0x1c9,"9d94908e3c3025754ef4c789ffee11082b33100f66ee0000fac964a5e4570ea6"))
            return std::nullopt;

        // Resolve the source descriptor and relative resource pointer.
        const auto index = ram.word(0x2c656);
        const auto x = ram.word(0x2c658), y = ram.word(0x2c65a);
        const auto explicit_base = ram.long_at(0x2c65c);
        const auto extent = ram.word(0x2c660), stride = ram.word(0x2c662);
        if (index != 0xc1 || x != 3 || y != 184 || explicit_base
            || extent != 0x1f3e || stride != 160) return std::nullopt;
        const auto source = 0x2d2c6U + ram.long_at(0x2d27a);
        if (source != 0x63a74 || ram.word(source) != 68 || ram.word(source+2) != 0x8010)
            return std::nullopt;
        const auto destination = machine.screen_25f4 + y*stride + x*8U;
        constexpr unsigned groups=17, rows=16, planes=4;
        constexpr std::size_t size=groups*rows*planes*2;
        const auto encoded = *ram.read(source,0x1c9);
        const auto decoded = AtariStartupPlanarRle::decode<size>(encoded);
        if (!decoded) return std::nullopt;
        // Validate the complete output before committing any writes.
        if (destination < machine.screen_25f4
            || destination + (planes-1)*2 + (rows-1)*stride + (groups-1)*8+2
                > machine.screen_25f4+32000) return std::nullopt;
        ram.longword(0x16e40,machine.screen_25f4);
        ram.longword(0x16e3c,machine.screen_25f4);
        ram.word_at(0x2c046,68); ram.word_at(0x2c048,0x8010);
        ram.word_at(0x2c04a,groups); ram.word_at(0x2c04c,rows);
        for (unsigned plane=0;plane<planes;++plane)
            for (unsigned row=0;row<rows;++row)
                for (unsigned col=0;col<groups;++col) {
                    const auto i=((plane*rows+row)*groups+col)*2;
                    const std::array<std::uint8_t,2> pair{(*decoded)[i],(*decoded)[i+1]};
                    ram.store(destination+plane*2+row*stride+col*8,pair);
                }
        ram.first_resource_projected_=true;
        return AtariFirstResourceReceipt{0x171c4,source,destination,size};
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram, std::uint32_t address,
        std::size_t count, const char* hash) {
        const auto bytes=ram.read(address,count);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon

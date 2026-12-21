#pragma once

#include "engine/deuteros_atari_startup_resource_1e.hpp"

namespace eon {

// Only the straight-line writes after the unprojected sound calls. This
// receipt does not establish that those calls ran or that score was drawn.
class AtariStartupPostResourcePrefixProjection {
public:
    [[nodiscard]] static bool project(AtariReloadRam& ram) {
        const auto code=ram.read(0x18eaa,0x82);
        if (!ram.startup_resource_1e_projected_ || ram.callback_pending_
            || ram.startup_post_resource_prefix_projected_ || !code
            || to_hex(sha256(*code))!="62aa03eee9526378bc07694bf7c7b8545c5c5821b42e4c02f1b882c8170e299e")
            return false;
        // The source begins with MOVEQ #0,D0. The instruction hash above
        // binds the immediate values, destination addresses, and widths.
        ram.word_at(ram.long_at(0x18eac+2),0);
        ram.longword(ram.long_at(0x18eb2+2),0);
        const auto immediate_long=[&](std::uint32_t pc) {
            ram.longword(ram.long_at(pc+6),ram.long_at(pc+2));
        };
        const auto immediate_byte=[&](std::uint32_t pc) {
            const std::array<std::uint8_t,1> value{ram.bytes_[pc+3]};
            ram.store(ram.long_at(pc+4),value);
        };
        const auto from_d0=[&](std::uint32_t pc,std::uint32_t d0) {
            ram.longword(ram.long_at(pc+2),d0);
        };
        immediate_long(0x18eb8);
        const auto first=ram.long_at(0x18ec2+2);
        from_d0(0x18ec8,first); from_d0(0x18ece,first);
        immediate_byte(0x18ed4); immediate_byte(0x18edc);
        immediate_long(0x18ee4); immediate_long(0x18eee);
        const auto second=ram.long_at(0x18ef8+2);
        from_d0(0x18efe,second); from_d0(0x18f04,second);
        immediate_byte(0x18f0a); immediate_long(0x18f12);
        immediate_byte(0x18f1c); immediate_byte(0x18f24);
        ram.startup_post_resource_prefix_projected_=true;
        return true;
    }

    // At $26466 this page can be admitted only when the owned source
    // writes and remaining cold bytes match the independently observed page.
    [[nodiscard]] static bool admit_map_rng_page(AtariReloadRam& ram) {
        if (!ram.startup_post_resource_prefix_projected_
            || !ram.startup_random_table_prepared_ || ram.callback_pending_
            || ram.startup_map_blocks_completed_) return false;
        const auto candidate=std::span(ram.bytes_).subspan(0x11d00,0x100);
        if (to_hex(sha256(candidate))!=
            "53c9f904d0592a5f7cd3054778f83df3a568380e2bedf96f71658732572b433e")
            return false;
        std::fill_n(ram.owned_.begin()+0x11d00,0x100,1);
        return true;
    }

    [[nodiscard]] static bool admit_map_rng_ranges(AtariReloadRam& ram) {
        if (!ram.startup_post_resource_prefix_projected_
            || !ram.startup_random_table_prepared_ || ram.callback_pending_
            || ram.startup_map_blocks_completed_) return false;
        constexpr std::array<std::array<std::uint32_t,2>,8> ranges{{
            {0x16e00,0x17064},{0x17066,0x170f0},{0x17100,0x178d0},{0x178f0,0x17a50},
            {0x17a60,0x17fb0},{0x17fe0,0x18790},{0x187a0,0x18800},
            {0x18900,0x19600}}};
        std::vector<std::uint8_t> evidence;
        for(const auto& range:ranges)
            evidence.insert(evidence.end(),ram.bytes_.begin()+range[0],
                ram.bytes_.begin()+range[1]);
        if(to_hex(sha256(evidence))!=
            "0d6b783eaa16b0994fddf9d72ed2c0d217eb8a33f336448a010df310a59d1a1d")
            return false;
        for(const auto& range:ranges)
            std::fill(ram.owned_.begin()+range[0],ram.owned_.begin()+range[1],1);
        return true;
    }
};

} // namespace eon

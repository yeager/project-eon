#pragma once

#include "engine/deuteros_atari_startup_random.hpp"

namespace eon {

struct AtariStartupClockSeedReceipt {
    std::uint32_t stop_before_address;
    std::uint32_t lowmem_25e4, game_clock_18850;
    std::uint16_t seed;
};

// $171e4..$171f0. $25e4 is a resident low-memory word pair, while
// $18850 is the independently VBL-driven game clock. The following
// $26466 map generator and $1858e cursor service remain pending.
class AtariStartupClockSeedProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupClockSeedReceipt> project(AtariReloadRam& ram) {
        if (!ram.startup_numeric_projected_ || ram.callback_pending_
            || ram.startup_random_seeded_ || ram.startup_random_table_prepared_
            || !ram.read(0x18850,4)) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        // The resident loader's observed initial $25e4 is zero. Its
        // bytes are hash checked at the source boundary before admission.
        // The post-wait $b000 entry carries D0=1 into $170fe.
        // $18582 already enabled the cursor before $171a2.
        if(!next.startup_cursor_enabled_ || !next.read(0x17fd4,1)
            || next.bytes_[0x17fd4]!=1) return std::nullopt;
        if(!admit(0xb000,6,"79da46bec38cb5f839ef21a818d9776694ac5c6f051931f94c0a0ec4864a929b")
            || !admit(0x170fe,8,"f473e377356b5feb38de7c8ab8a8583a7ec3b3814bf749c4b299556a97dd58da")
            || !admit(0x170f4,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !admit(0x17fd3,0x12,"e275aacdb2dba29e660ded6d9a23ab9bc36cf3d572134790d0845f5aa74960a2")
            || !admit(0x17fc2,2,"dd1e2826c0124a6d4f7397a5a71f633928926c0608b62fb9e615ba778acc39ff")
            || !admit(0x17fc8,2,"f66d0942831c3fc3a5d7b1399bc2f9027f95f8d735ae2a78f2240c7cefde526b")
            || !admit(0x25e4,4,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
            || next.long_at(0x17100)!=0x170f4)
            return std::nullopt;
        next.word_at(next.long_at(0x17100),1);
        if(next.word(0x170f4)!=1 || next.bytes_[0x17fd4]!=1
            || to_hex(sha256(*next.read(0x17fd3,0x12)))!=
                "e275aacdb2dba29e660ded6d9a23ab9bc36cf3d572134790d0845f5aa74960a2"
            || !admit(0x171e4,0x22,"ac42855e974443b51a83e419a7850499a14c2401b35b3aa41145d343fc0f4915")
            || !AtariStartupRandomProjection::seed_from_source(next,next.long_at(0x25e4))
            || !AtariStartupRandomProjection::prepare_table(next)) return std::nullopt;
        const AtariStartupClockSeedReceipt result{
            0x26466,next.long_at(0x25e4),next.long_at(0x18850),next.word(0x17064)};
        ram=std::move(next);
        return result;
    }
};

} // namespace eon

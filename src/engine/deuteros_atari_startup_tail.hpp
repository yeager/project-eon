#pragma once

#include "engine/deuteros_atari_startup_post_resource_prefix.hpp"

namespace eon {

// $18f2c..$18f50 completes the startup setup and selects the second
// score draw. The score routine and the following $1ad3c remain separate.
class AtariStartupTailProjection {
public:
    [[nodiscard]] static bool project(AtariReloadRam& ram) {
        if (!ram.startup_post_resource_prefix_projected_
            || !ram.startup_sound_counter_projected_ || ram.callback_pending_
            || ram.startup_tail_projected_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x18f2c,0x2c,"9be4aadb29f247ec06dbbcfef37f5329d39f9ffff6b86d441d77a8e2a6ea8afa")
            || !admit(0x18b64,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !next.read(0x18b66,1) || next.bytes_[0x18b66]!=0
            || !next.read(0xb7f6,1) || next.bytes_[0xb7f6]!=0) return false;
        next.word_at(next.long_at(0x18f30),next.word(0x18f2e));
        const std::array<std::uint8_t,1> flag{next.bytes_[0x18f3f]};
        next.store(0xb7f6,flag);
        next.longword(0x1a412,next.long_at(0x18f36));
        next.startup_tail_projected_=true;
        ram=std::move(next);
        return true;
    }
};

} // namespace eon

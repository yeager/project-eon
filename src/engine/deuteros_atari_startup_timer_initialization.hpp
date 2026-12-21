#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"

namespace eon {

// The timer writes in $18ab6 precede $171a2 in the source call order
// ($1717e -> $170c6 -> $170d8). This models only those writes. Other
// preamble services, including the intervening sound call, remain separate.
class AtariStartupTimerInitialization {
public:
    [[nodiscard]] static bool project(AtariReloadRam& ram) {
        if(!ram.startup_cursor_enabled_ || ram.startup_timer_initialized_
            || ram.startup_entry_projected_ || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if(!admit(0x1717e,6,"c79a43515834f4b4ff7e67fb9d05cbdc7132295a3b284e0a7cdb7f8f5b5c9e46")
            || !admit(0x170c6,0x1a,"8b0f763f730fe0385b550c78b37c3356f26726556929e159f9e75d32c69d9517")
            || !admit(0x18ab6,0x26,"fde3995891a26801b54eae4b0fe7426a0cda684980d6fb354cd165779b0796f1")
            || !admit(0x18842,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7"))
            return false;
        // Immediate operands and the source word are read from the verified
        // image, rather than replacing them with host timing constants.
        next.word_at(0x18890,next.word(0x18ab8));
        next.word_at(0x1884a,next.word(0x18ac0));
        next.longword(0x1884c,next.long_at(0x18ac8));
        next.word_at(0x18848,next.word(0x18842));
        next.startup_timer_initialized_=true;
        ram=std::move(next);
        return true;
    }
};

} // namespace eon

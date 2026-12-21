#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"
#include "engine/deuteros_atari_vbl_timer_score.hpp"

namespace eon {

struct AtariReloadVblNextReceipt {
    std::uint32_t stop_before_address;
    std::size_t timer_write_count;
};

// First startup VBL only. The three preceding calls return without writes
// on this branch. The callback remains pending at the sound call $18a26.
// No foreground code or RTE is admitted by this receipt.
class AtariReloadVblNextServices {
public:
    [[nodiscard]] static std::optional<AtariReloadVblNextReceipt> project(AtariReloadRam& ram) {
        if(!ram.callback_pending_ || !ram.startup_vbl_initial_services_
            || ram.startup_vbl_next_services_ || !ram.startup_timer_initialized_) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        // $18952 calls the trampoline at $64e52, which jumps to the
        // resident RTS at $64de8. The next two calls return on their
        // observed flag branches. Admit only these exact source ranges.
        if(!admit(0x18952,0x10,"ae438327f2255a91164a1bc534a7fcd9c37a7915e4537c5cab3e21ca28fbd8d1")
            || !admit(0x64e52,6,"c28cce0e544208522483890a853b5ee7046e7c585418985adc43c9baa9b28737")
            || !admit(0x64de8,2,"1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
            || !admit(0x18b04,10,"2d48ec372a04d2649b1d1dd146a43dde86704e53253a51a23d05ddab73e97484")
            || !admit(0x1859c,10,"ba6f77dbadc36de2a3e336f0aa3804658ced6d933d878064cd0beb324b317d8f")
            || !admit(0x18894,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !admit(0x18892,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !admit(0x170f6,4,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
            || !admit(0xb788,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !admit(0x1885d,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !admit(0x1aea6,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !admit(0x18962,0xb4,"0c4400826d80c1a0a0410a56d46c5cea845bcf15298f3097ef44d5b9382a91b8")
            || !admit(0x18a16,0x16,"fd41a4ae36c84694c817dcaa032f930125cc1eafc7aed27f9d1da662216d6a4f"))
            return std::nullopt;
        if(!next.read(0x17fd4,1) || next.bytes_[0x17fd4]!=1
            || !next.read(0x18844,4)
            || !next.read(0x18848,2) || next.word(0x18848)!=0
            || !next.read(0x1884a,2) || next.word(0x1884a)!=0xf690
            || !next.read(0x1884c,4) || next.long_at(0x1884c)!=1)
            return std::nullopt;
        // $18b04 sees zero; $1859c sees an enabled cursor. The timer
        // projection checks ownership for every read and returns a journal.
        const auto timer=AtariVblTimerScoreProjection::project(0x18962,next.bytes_,next.owned_);
        if(!timer || timer->stop_before_address!=0x18a16) return std::nullopt;
        for(const auto w:timer->writes) {
            const std::array<std::uint8_t,1> value{w.value};
            next.store(w.address,value);
        }
        // $18a16 compares the mode against 15. This verified zero-mode
        // branch skips $2a496 and reaches the unmodeled $2a296 sound call.
        if(next.word(0x1aea6)==15) return std::nullopt;
        next.startup_vbl_next_services_=true;
        ram=std::move(next);
        return AtariReloadVblNextReceipt{0x18a26,timer->writes.size()};
    }
};

} // namespace eon

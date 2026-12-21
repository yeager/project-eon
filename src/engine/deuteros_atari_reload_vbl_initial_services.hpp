#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"
#include "engine/deuteros_atari_vbl_cursor_erase.hpp"
#include "engine/deuteros_atari_vbl_sprite_dispatch.hpp"

namespace eon {

struct AtariReloadVblInitialReceipt {
    AtariVblPrefixReceipt prefix;
    std::uint32_t stop_before_address;
};

// First delivered startup interrupt only. The caller supplies the
// foreground checkpoint and retains its resume PC. This service leaves
// callback_pending_ set until the remaining callback is implemented.
class AtariReloadVblInitialServices {
public:
    [[nodiscard]] static std::optional<AtariReloadVblInitialReceipt> deliver(
        AtariReloadRam& ram) {
        if(!ram.startup_string_pass_projected_ || ram.startup_first_text_projected_
            || ram.callback_pending_) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        // The source first callback has the cursor enabled and the
        // sprite counter still at its resident initial value.
        if(!next.read(0x17fd4,1) || next.bytes_[0x17fd4]!=1
            || !admit(0x188f4,6,"b918f45646dee99ba71f78058cfc7aa8f6b28c2737c697e508e2052db14ad642")
            || !admit(0x185da,0x26,"a105053ad51c76d995d28bb71cc5dd98d3fd4cf32092d401573d8bc377c26591")
            || !admit(0x188fa,0x58,"8d2fc5c28d2a3dfb8fb8b54fce3e06f3283c1d5285828ffe98aa06e8cf160813")
            || !admit(0x18886,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d"))
            return std::nullopt;
        const auto prefix=AtariReloadVblPrefix::deliver(next);
        if(!prefix || prefix->next_pc!=0x188f4) return std::nullopt;
        const auto cursor=AtariVblCursorEraseProjection::project(0x185da,next.bytes_,next.owned_);
        if(!cursor || cursor->stop_before_address!=0x185e2 || !cursor->writes.empty())
            return std::nullopt;
        const auto sprite=AtariVblSpriteDispatchProjection::project(0x188fa,next.bytes_,next.owned_);
        if(!sprite || sprite->sprite || sprite->counter_18886!=1
            || sprite->stop_before_address!=0x18952) return std::nullopt;
        const std::array<std::uint8_t,1> counter{sprite->counter_18886};
        next.store(0x18886,counter);
        next.startup_vbl_initial_services_=true;
        ram=std::move(next);
        return AtariReloadVblInitialReceipt{*prefix,0x18952};
    }
};

} // namespace eon

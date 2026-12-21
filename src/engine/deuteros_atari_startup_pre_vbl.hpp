#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"

namespace eon {

struct AtariStartupCursorEnableReceipt { std::uint32_t return_pc; };
struct AtariStartupPreVblReceipt { std::uint32_t stop_before_address; std::uint32_t d0; };

// $17158 calls $18582 before the screen/text prelude and $171a2.
// The verified startup branch has no drawn cursor to restore.
class AtariStartupCursorEnableProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupCursorEnableReceipt> project(AtariReloadRam& ram) {
        if(!ram.graphics_projected_ || ram.callback_pending_ || ram.startup_cursor_enabled_
            || ram.startup_entry_projected_ || ram.startup_text_prelude_projected_) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        // The original trace reaches $18582 with both flags clear.
        // A drawn cursor requires the separate restore service.
        if(!admit(0x17158,6,"7dafc5bcf4433da3bca918c019534a8c9f2910972d291ffb8ad37c23b2bd886a")
            || !admit(0x18582,0xc,"f13391e70e04ca18bc450e9315fa00b5f11702e79b384225de5e72c527a74ecf")
            || !admit(0x185e4,8,"f2582da00a58f505da1e5d4c67368e52d95a788a0507fb8139a1fcb768b6825e")
            || !admit(0x185fe,2,"1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
            || !admit(0x17fd3,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || next.long_at(0x1715a)!=0x18582 || next.long_at(0x18586)!=0x17fd4
            || next.long_at(0x185e6)!=0x17fd3) return std::nullopt;
        const std::array<std::uint8_t,1> enabled{1};
        next.store(0x17fd4,enabled);
        next.startup_cursor_enabled_=true;
        ram=std::move(next);
        return AtariStartupCursorEnableReceipt{0x1715e};
    }

    // MOVEQ #0,D0 precedes the $18f6e call. This receipt stops before
    // the call, where a source VBL may interrupt the foreground.
    [[nodiscard]] static std::optional<AtariStartupPreVblReceipt> before_vbl(const AtariReloadRam& ram) {
        if(!ram.startup_cursor_enabled_ || !ram.second_resource_projected_ || ram.callback_pending_
            || !ram.read(0x17fd3,2) || ram.bytes_[0x17fd3]!=0 || ram.bytes_[0x17fd4]!=1
            || to_hex(sha256(std::span(ram.bytes_).subspan(0x171ce,8)))!=
                "625b04b51ce4159502b7622721c15585023952703afe47054890c7f8d0d0711a")
            return std::nullopt;
        return AtariStartupPreVblReceipt{0x171d0,0};
    }
};

} // namespace eon

#pragma once

#include "engine/deuteros_atari_startup_map_to_cursor.hpp"
#include "engine/deuteros_atari_vbl_timer_score.hpp"
#include "engine/deuteros_atari_startup_numeric.hpp"

namespace eon {

// The first sidebar action enters a modal selection loop. This receipt stops
// at the button waits; the subsequent selection and simulation are separate.
class AtariStartupSidebarModalProjection {
public:
    // The modal wait continues to receive the VBL timer interrupt.
    [[nodiscard]] static bool timer_tick(AtariReloadRam& ram) {
        if (ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (next.read(a,n)) return true;
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        constexpr const char* z1="6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d";
        constexpr const char* z2="96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7";
        if (!admit(0x18962,0xb4,"0c4400826d80c1a0a0410a56d46c5cea845bcf15298f3097ef44d5b9382a91b8")
            || !admit(0x18892,1,z1) || !admit(0xb788,2,z2)
            || !admit(0xb78a,4,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
            || !admit(0x1888e,2,z2) || !admit(0x1885e,1,z1)
            || !admit(0xb792,100,"30bc96aab67785cfcdfe19f9ea3e6010afbdff4f1a3e4b19e4e437e4a2511b41"))
            return false;
        // $18898 advances this clock before the timer callback. The
        // production RNG reads it separately from $170f6.
        if (!next.read(0x18850,4)) return false;
        next.longword(0x18850,next.long_at(0x18850)+4U);
        const auto timer=AtariVblTimerScoreProjection::project(0x18962,next.bytes_,next.owned_);
        if (!timer) return false;
        for (const auto& w:timer->writes) next.store(w.address,std::span(&w.value,1));
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool service_second_time_step(AtariReloadRam& ram) {
        if (!value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || !value(ram,0x13f30,1,1) || !value(ram,0x1b450,1,1)
            || !value(ram,0x2807a,2,8) || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !admit(0x11d54,0x100,"62f4563f5ca717f91e29e86b4502b4fd1ad6f7446f079bd96b189a9143312460")
            || !admit(0x14398,32,"e72f6f004b666643f7dae2c05c73861becbf8a91bfc501a1f7c533d3f5db8efa")
            || !value(next,0x11d6e,2,0xff) || !value(next,0x11d6d,1,1)
            || !value(next,0x11d81,1,0x80) || !value(next,0x11d83,1,0x80))
            return false;
        // $1b2f4 selects the random branch for eight zero counters.
        // The upper eight bits of $11d6e are clear, so those slots skip.
        for (unsigned i=0;i<8;++i) {
            const auto at=0x11d70U+2U*i;
            if (!value(next,at,2,0)) return false;
            const auto random=AtariStartupRandomProjection::step(next,0);
            if (!random) return false;
            const auto multiplier=next.word(0x14398U+2U*i)&0xffU;
            const auto counter=static_cast<std::uint16_t>(
                ((random->d0&0x7fffU)*multiplier)|0x8032U);
            next.word_at(at,counter);
        }
        const std::array<std::uint8_t,1> zero{0};
        next.store(0x11d81,zero); next.store(0x11d83,zero);
        const std::array<std::uint8_t,1> two{2}; next.store(0x13f30,two);
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool service_third_time_step(AtariReloadRam& ram) {
        if (!value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || !value(ram,0x13f30,1,2) || !value(ram,0x1b450,1,1)
            || !value(ram,0x2807a,2,8) || !value(ram,0x11d81,1,0)
            || !value(ram,0x11d83,1,0) || !ram.read(0x11d54,0x100)
            || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !admit(0x1b754,0x2fc,"f7677d8f893989e022bfd270783e9cd4dd8dc66becb3f6e99287fcd3b5d6d5e8")
            || !admit(0x1be1a,0x1a4,"7bd19af33d27d7bab0eb2f5bcc58647d67bd20ad639ddde9a447837cc3e5b3f8")
            || !admit(0xb810,98*0xf6,"e5ea10f810e4012f16cce65d5ebca86b3abc962d996acb77bc2c14968b43e415")
            || !admit(0x12376,98*0x18,"f81c4fa3aa1ad49efe00502d9d9a92330a660f1b0325d9184f23bf478e96e22e"))
            return false;
        // Only the eight initialized words differ from the cold production
        // record. Check the remaining bytes before accepting that record.
        auto record=std::vector<std::uint8_t>(next.bytes_.begin()+0x11d54,next.bytes_.begin()+0x11e54);
        for (unsigned i=0;i<8;++i)
            if (!(next.word(0x11d70+2*i)&0x8000U)) return false;
        std::fill_n(record.begin()+0x1c,16,0);
        if (to_hex(sha256(record))!="5b58543dc534872a606f6bb128e191f2978cf615abd5b65a7645ee5142db670b"
            || !value(next,0x11d6e,2,0xff) || !value(next,0x11d6d,1,1)) return false;
        const std::array<std::uint8_t,1> half{0x80},three{3},zero{0};
        next.store(0x11d81,half); next.store(0x11d83,half);
        next.store(0x13f30,three);
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool service_fourth_time_step(AtariReloadRam& ram) {
        if (!value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || !value(ram,0x13f30,1,3) || !value(ram,0x1b450,1,1)
            || !value(ram,0x2807a,2,8) || !value(ram,0x11d81,1,0x80)
            || !value(ram,0x11d83,1,0x80) || !ram.read(0x11d54,0x100)
            || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !admit(0x14398,32,"e72f6f004b666643f7dae2c05c73861becbf8a91bfc501a1f7c533d3f5db8efa")
            || !admit(0xb810,98*0xf6,"e5ea10f810e4012f16cce65d5ebca86b3abc962d996acb77bc2c14968b43e415")
            || !admit(0x12376,98*0x18,"f81c4fa3aa1ad49efe00502d9d9a92330a660f1b0325d9184f23bf478e96e22e"))
            return false;
        auto record=std::vector<std::uint8_t>(next.bytes_.begin()+0x11d54,next.bytes_.begin()+0x11e54);
        std::fill_n(record.begin()+0x1c,16,0);
        if (to_hex(sha256(record))!="62f4563f5ca717f91e29e86b4502b4fd1ad6f7446f079bd96b189a9143312460"
            || !value(next,0x11d6e,2,0xff) || !value(next,0x11d6d,1,1)) return false;
        // $1b312..$1b344 subtracts the source coefficient and adds it
        // to the corresponding production sum. Underflow needs another
        // RNG branch and remains outside this receipt.
        for (unsigned i=0;i<8;++i) {
            const auto at=0x11d70U+2U*i, sum=0x11d86U+2U*i;
            const auto counter=next.word(at);
            const auto coefficient=next.word(0x14398U+2U*i)>>8U;
            if (!(counter&0x8000U) || (counter&0x7fffU)<coefficient
                || next.word(sum)!=0) return false;
            next.word_at(at,((counter&0x7fffU)-coefficient)|0x8000U);
            next.word_at(sum,coefficient);
        }
        const std::array<std::uint8_t,1> zero{0},four{4};
        next.store(0x11d81,zero); next.store(0x11d83,zero); next.store(0x13f30,four);
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool service_following_time_step(AtariReloadRam& ram) {
        if (!ram.read(0x13f30,1) || !ram.bytes_[0x13f30]
            || !value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || !value(ram,0x1b450,1,1) || !value(ram,0x2807a,2,8)
            || !ram.read(0x1885e,1) || ram.bytes_[0x1885e]>1
            || !ram.read(0x11d54,0x100) || ram.callback_pending_) return false;
        const auto phase=ram.bytes_[0x13f30];
        if (!ram.read(0x11d81,1) || (ram.bytes_[0x11d81]!=0 && ram.bytes_[0x11d81]!=0x80))
            return false;
        const bool carry=ram.bytes_[0x11d81]==0x80;
        if (!value(ram,0x11d83,1,carry ? 0x80 : 0)) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !admit(0x14398,32,"e72f6f004b666643f7dae2c05c73861becbf8a91bfc501a1f7c533d3f5db8efa")
            || !admit(0xb810,98*0xf6,"e5ea10f810e4012f16cce65d5ebca86b3abc962d996acb77bc2c14968b43e415")
            || !admit(0x12376,98*0x18,"f81c4fa3aa1ad49efe00502d9d9a92330a660f1b0325d9184f23bf478e96e22e"))
            return false;
        auto record=std::vector<std::uint8_t>(next.bytes_.begin()+0x11d54,next.bytes_.begin()+0x11e54);
        std::fill_n(record.begin()+0x1c,16,0);
        std::fill_n(record.begin()+0x32,16,0);
        if (to_hex(sha256(record))!=(carry
                ? "62f4563f5ca717f91e29e86b4502b4fd1ad6f7446f079bd96b189a9143312460"
                : "5b58543dc534872a606f6bb128e191f2978cf615abd5b65a7645ee5142db670b")
            || !value(next,0x11d6e,2,0xff) || !value(next,0x11d6d,1,1)) return false;
        for (unsigned i=0;i<8;++i) {
            const auto at=0x11d70U+2U*i, sum=0x11d86U+2U*i;
            const auto counter=next.word(at);
            const auto source=next.word(0x14398U+2U*i);
            const unsigned coefficient=source>>8U, multiplier=source&0xffU;
            if (next.word(sum)>50000) return false;
            if (!carry) continue;
            if (counter&0x8000U) {
                const unsigned remaining=counter&0x7fffU;
                if (remaining>=coefficient) {
                    next.word_at(at,(remaining-coefficient)|0x8000U);
                    next.word_at(sum,std::min<unsigned>(50000,next.word(sum)+coefficient));
                } else {
                    // $1b2da initializes an unmarked counter and skips
                    // the sum on underflow. The RNG table read must be owned.
                    const auto random=AtariStartupRandomProjection::step(next,coefficient);
                    if (!random) return false;
                    next.word_at(at,(random->d0&7U)*multiplier);
                }
            } else if (counter>1) {
                next.word_at(at,counter-1U);
            } else {
                // $1b2f4 reinitializes the marked counter.
                const auto random=AtariStartupRandomProjection::step(next,0);
                if (!random) return false;
                next.word_at(at,((random->d0&0x7fffU)*multiplier)|0x8032U);
            }
        }
        const std::array<std::uint8_t,1> fraction{static_cast<std::uint8_t>(carry ? 0 : 0x80)},
            step{static_cast<std::uint8_t>(phase==255 ? 1 : phase+1)},zero{0};
        next.store(0x11d81,fraction); next.store(0x11d83,fraction); next.store(0x13f30,step);
        if (next.bytes_[0x1885e]) {
            // $1b8de clears the seconds event and skips all 170 zero
            // descriptors. A populated descriptor needs its own service.
            if (!admit(0x1b8de,0x6c,"a17633605d407ea17823e645910d684137bda79f6f99d6b5c80b4a4b8b76b3f4")
                || !admit(0x117c2,170*8,"e5fa86d863f367b89108b44b23ea6b051f772ee32636442cc4dc9f5de35c44d7"))
                return false;
            next.store(0x1885e,zero);
        }
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }

    // The first timer expiry runs $1be1a with an initially inactive world.
    // Later simulation states remain a separate evidence boundary.
    [[nodiscard]] static bool service_first_time_step(AtariReloadRam& ram) {
        if (!value(ram,0x1885d,1,1) || !value(ram,0xb7f6,1,1)
            || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1be1a,0x1a4,"7bd19af33d27d7bab0eb2f5bcc58647d67bd20ad639ddde9a447837cc3e5b3f8")
            || !admit(0x1aff8,0x132,"fa4193ab6eaaf4b7ba0654f1da1d5fa00d73323a98637002b1f4b3a34abc6509")
            || !admit(0x1b240,0x164,"c3ceb9e8db1d7b61888abc067771e08f28b9fd1f8e9bc9c91fae20d1dead5099")
            || !admit(0x1b754,0x2fc,"f7677d8f893989e022bfd270783e9cd4dd8dc66becb3f6e99287fcd3b5d6d5e8")
            || !admit(0x1ad26,0x48,"35bcace61ca76f8633642fb2bf1bc5aa70bed57a128764ab5ad3e583def3f47a")
            || !admit(0xb810,98*0xf6,"e5ea10f810e4012f16cce65d5ebca86b3abc962d996acb77bc2c14968b43e415")
            || !admit(0x12376,98*0x18,"f81c4fa3aa1ad49efe00502d9d9a92330a660f1b0325d9184f23bf478e96e22e")
            || !admit(0x11d54,0x100,"5b58543dc534872a606f6bb128e191f2978cf615abd5b65a7645ee5142db670b"))
            return false;
        constexpr const char* z1="6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d";
        constexpr const char* z2="96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7";
        constexpr const char* z4="df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119";
        for (const auto a:{0x14397U,0x14372U,0x14354U,0x14378U,0x1437eU,
                0x142d0U,0x142d2U,0x142d4U,0x142d6U,0x142d7U,0x14370U,0x1885eU,
                0x13f30U,0x1b450U}) {
            if ((!next.read(a,1) && !admit(a,1,z1)) || !value(next,a,1,0)) return false;
        }
        if ((!next.read(0x1aea6,2) && !admit(0x1aea6,2,z2)) || !value(next,0x1aea6,2,0)
            || (!next.read(0x2807a,4) && !admit(0x2807a,4,z4))
            || !value(next,0x2807a,4,0)) return false;
        // The two fractional production bytes do not carry on this step.
        const std::array<std::uint8_t,1> half{0x80},one{1},zero{0};
        next.store(0x11d81,half); next.store(0x11d83,half);
        next.store(0x1b450,one); next.store(0x13f30,one);
        next.word_at(0x2807a,8);
        if (!AtariStartupNumericProjection::refresh(next)) return false;
        next.store(0x1885d,zero);
        ram=std::move(next);
        return true;
    }
    [[nodiscard]] static bool enter(AtariReloadRam& ram) {
        if (!ram.startup_foreground_services_projected_ || !ram.startup_foreground_idle_poll_projected_
            || !ram.startup_cursor_projected_ || ram.callback_pending_
            || !value(ram,0x1a3f6,4,26) || !value(ram,0x1a402,2,1)
            || !value(ram,0x17fce,2,1) || !value(ram,0x18888,2,7)
            || !value(ram,0x1885d,1,0) || !value(ram,0x14396,1,0)
            || !value(ram,0x1a422,1,0) || !value(ram,0x2a498,2,4)
            || !value(ram,0x17fd3,1,1) || !value(ram,0x17fd4,1,0)
            || !value(ram,0x2c056,4,0x71100)
            || !ram.read(0x17fc2,2) || !ram.read(0x17fc8,2)
            || ram.word(0x17fc2)>=33 || ram.word(0x17fc8)<16 || ram.word(0x17fc8)>=32)
            return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x1c0d0,0xc4,"c8c307e439b104d5a287ad1386d7e7e6e5138aead0f28de3ed55692c1fa2260e")
            || !admit(0x18e10,0x34,"f48c20665aa7f667391fe4526a321ec404d0a216cf9a1045283756ed32bbe39c")
            || !admit(0x18adc,0x1e,"959f0cd98e327c0074930c7d9a8026f5b4cb9dc88e839186991f30a0eacd3075")
            || !admit(0x1be1a,0x10,"22fa15d3a094b9a5afd1aa5d1e2ec6f63a7afc19bedde83fb843a8d722522d65")
            || !admit(0x18b6a,0x20,"972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
            || !admit(0x2ca14,0x68,"783695901b19841b0d8e816d1a2119a9e5475bc27d39dd74f2fdca3e13030bdf")
            || !admit(0x2caf0,0x34,"41aa87ddc4b2652c9d219c70882285878f9d2e77bc52f9cccacabf8e79190bd4")
            || !admit(0x2d052,4,"ab399877f8e8c99dc72876599a963437387b5445a197d0b28e61f34072636678")
            || !admit(0x52472,0x200,"a18db1593b037641377c690477cae64465d33cbe7375ef56ffd0d1e29729557a")
            || !admit(0x18582,0x18,"689f812e5eff42a18f96c0c14c105e0706386c4e93de1642d940fd8a8451fb36")
            || !next.read(0x183f8,256) || !next.read(0x18604,4)
            || !next.read(0x18848,2) || !next.read(0x1c0ce,2)) return false;
        if (!sound_17(next)) return false;
        const auto old=next.long_at(0x18604);
        if (old<0x71100 || old>0x78e00-15*160-16) return false;
        // $18582 disables the cursor and restores its saved 16-row area.
        for (unsigned r=0;r<16;++r)
            next.store(old+r*160,std::span(next.bytes_).subspan(0x183f8+r*16,16));
        const std::array<std::uint8_t,1> zero{0},one{1};
        next.store(0x17fd3,zero); next.store(0x17fd4,one);
        next.startup_cursor_projected_=false;
        next.word_at(0x1a41e,next.word(0x17fc2)+15);
        next.word_at(0x1a420,next.word(0x17fc8));
        next.word_at(0x18894,0); next.longword(0x1a406,0);
        next.store(0x1a422,zero); next.store(0x18b69,zero);
        next.word_at(0x1c0ce,7);
        // $18e10 clears selection 7 using the source tile at (0,64).
        for (unsigned r=0;r<16;++r) for (unsigned col=0;col<3;++col)
            for (unsigned plane=0;plane<4;++plane) {
                const auto dst=0x71100U+(64+r)*160+(col/2)*8+(col&1U)+plane*2;
                const auto src=0x52472U+r*112+col*4+plane;
                next.store(dst,std::span(next.bytes_).subspan(src,1));
            }
        next.word_at(0x18888,1);
        next.word_at(0x18842,next.word(0x18848));
        next.word_at(0x18848,0x38); next.word_at(0x1884a,0x3c);
        next.longword(0x1884c,0x64); next.word_at(0x2807c,0);
        ram=std::move(next);
        return true;
    }

    // $1c10c waits for the first left-button release. $1be1a returns
    // immediately while $1885d is clear, and $1c110 polls for the next press.
    [[nodiscard]] static bool release(AtariReloadRam& ram) {
        if (!value(ram,0x17fce,2,0) || !value(ram,0x18888,2,1)
            || !value(ram,0x1885d,1,0) || ram.callback_pending_) return false;
        ram.word_at(0x2807c,0);
        return true;
    }

    [[nodiscard]] static bool next_press(AtariReloadRam& ram) {
        if (!value(ram,0x17fce,2,1) || !value(ram,0x18888,2,1)
            || !value(ram,0x1885d,1,0) || ram.callback_pending_) return false;
        ram.word_at(0x2807c,0);
        return true;
    }

    [[nodiscard]] static bool position(AtariReloadRam& ram,unsigned x,unsigned y) {
        if (x>638 || y<7 || y>191 || ram.callback_pending_) return false;
        ram.word_at(0x17fc2,x); ram.word_at(0x17fc8,y);
        return true;
    }

    // $1c12a restores the previous selection and cursor before transferring
    // to $18342. The transfer's mouse and foreground services remain pending.
    [[nodiscard]] static bool confirm_prefix(AtariReloadRam& ram) {
        if (!value(ram,0x18888,2,1) || !value(ram,0x1c0ce,2,7)
            || !value(ram,0x17fce,2,1) || !value(ram,0x17fd3,1,0)
            || !value(ram,0x17fd4,1,1) || !ram.read(0x17fc8,2)
            || ram.word(0x17fc8)<7 || ram.word(0x17fc8)>191
            || ram.callback_pending_) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x18ab6,0x28,"d071ea84dfcd4f70f77d5db4e0a25ae184ba70ed6a5d8c22cb8761bbe9cfe43d")
            || !admit(0x4fa72,0x200,"5f0d4d006f06e430a5c3a60fbe396f24123e14625f37a46b7dc25a11d969552e"))
            return false;
        // $18e10 clears selection 1 with the tile at (0,16).
        for (unsigned r=0;r<16;++r) for (unsigned col=0;col<3;++col)
            for (unsigned plane=0;plane<4;++plane) {
                const auto dst=0x71100U+(16+r)*160+(col/2)*8+(col&1U)+plane*2;
                const auto src=0x4fa72U+r*112+col*4+plane;
                next.store(dst,std::span(next.bytes_).subspan(src,1));
            }
        next.word_at(0x18888,7); next.word_at(0x17fc2,74);
        next.word_at(0x18890,0); next.word_at(0x1884a,0xf690);
        next.longword(0x1884c,1); next.word_at(0x18848,next.word(0x18842));
        AtariStartupCursorState cursor{74,static_cast<std::uint16_t>(next.word(0x17fc8)),0x18502,0,1};
        if (!AtariStartupCursorProjection::project(next,cursor)) return false;
        const std::array<std::uint8_t,2> flags{cursor.drawn,0};
        next.store(0x17fd3,flags);
        ram=std::move(next);
        return true;
    }

    // The enabled Production cell dispatches table entry 9 to $1d25c.
    // The click first runs $2a49c and restores the cursor. Only the
    // observed idle sound driver and saved cursor are admitted.
    [[nodiscard]] static bool dispatch_production(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !value(ram,0x17fce,2,1)
            || !value(ram,0x1a3f6,4,13) || !value(ram,0x1a402,2,9)
            || !value(ram,0x1a422,1,0) || !value(ram,0x2a498,2,1)
            || !value(ram,0x14396,1,0) || !value(ram,0x298a6,1,0)
            || !value(ram,0x29f12,4,0x2a866) || !value(ram,0x29f94,1,0)
            || !ram.read(0x298a8,2) || !value(ram,0x17fd3,1,1)
            || !ram.read(0x18604,4) || !ram.read(0x183f8,256)) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x2a49c,0x26,"abebd9243a44801130fe8b40ed906582b9ca1a4033b44a87503b9867cc87629a")
            || !admit(0x29fe2,0x194,"173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740")
            || !admit(0x2a9a6,16,"92bfa20651e5fde115c3b274b2daee6661f8ea703246899746e54eb679347b77")
            || !admit(0x2b1b2,36,"84c35d16d515e3673a2d06f0ecf35891b941149f308408e6ebeef4e34a767947")
            || !admit(0x2b180,52,"359745e6d4a8209cd545e65e328f212a4916248a67c61e5b10cddeb9ca35c5c8")
            || !admit(0x18582,0x18,"689f812e5eff42a18f96c0c14c105e0706386c4e93de1642d940fd8a8451fb36")
            || !admit(0x1a4bc,0x3c,"fcff65ba600707a99009dba6d1e7d3868ce40f332baa550c9cf7f59f82e483da")
            || !admit(0x19438,4,"d6139b082a142ede1a1de0ff9655bd49bbae7fcf8479fe547f96e6126b21a147")
            || !admit(0x1d25c,0x12,"ec412257b542d4f3365250874698a20d41b93127a5b0102ea3e56531b730df09")
            || next.long_at(0x19438)!=0x1d25c || next.word(0x2a9a6)!=0xffff
            || next.word(0x2a9b2)!=0x94c || next.word(0x2a9b4)!=0x91a) return false;
        // $29fe2 leaves the first four channels unchanged and copies
        // the two final control streams. It does not synthesize audio here.
        next.word_at(0x298a8,next.word(0x298a8)&0xfbU);
        for (unsigned ch=4;ch<6;++ch) {
            const unsigned source=ch==4 ? 0x2b1b2 : 0x2b180;
            const unsigned destination=0x298d2U+ch*0xa0U;
            const unsigned size=ch==4 ? 34 : 50;
            next.store(destination,std::span(next.bytes_).subspan(source+2,size));
            next.longword(0x298b2U+ch*4U,destination);
        }
        const auto old=next.long_at(0x18604);
        if (old<0x71100 || old>0x78e00-15*160-16) return false;
        for (unsigned r=0;r<16;++r)
            next.store(old+r*160,std::span(next.bytes_).subspan(0x183f8+r*16,16));
        const std::array<std::uint8_t,2> flags{0,1};
        next.store(0x17fd3,flags);
        next.startup_cursor_projected_=false;
        next.word_at(0x1d208,0);
        ram=std::move(next);
        return true;
    }

    // $18342 with direction zero leaves the in-range cursor unchanged.
    // The callback returns to the caller at $1a4f8.
    [[nodiscard]] static bool stationary_mouse(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !value(ram,0x17fce,2,1) || !ram.read(0x17fc2,2)
            || !ram.read(0x17fc8,2) || ram.word(0x17fc2)!=74
            || ram.word(0x17fc8)<7 || ram.word(0x17fc8)>191) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x18342,0x9a,"e6d80b3f87b9af013957c4fee9792983df2641c0c7be958b42e179b6e5cf2aaf")
            || !admit(0x182fe,2,"96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7")
            || !admit(0x17fc4,4,"707a79c644f654b3f559c09c12b5f1d6b627c40edc538a8c8f84f71067112b63")
            || !admit(0x17fca,4,"fcc5a3242a95cfc719e5277a2c16f61d1b592bc938ab829c6f8b8b8062251744")
            || !admit(0x17fdc,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !admit(0x17fe4,4,"ebcf1446c367781a0b2cf2d62fea693c95bff86f1c866392f6e933f1c5b4f757"))
            return false;
        // The zero direction-table entry and nonzero $17fd0 leave
        // coordinates and the left-button word unchanged.
        if (!value(next,0x17fe4,1,0xff) || !value(next,0x17fe6,2,2)
            || !value(next,0x17fdc,1,0) || !next.read(0x17fd0,2)
            || next.word(0x182fe)!=0 || next.word(0x17fd0)==0
            || next.word(0x17fc6)!=640 || next.word(0x17fcc)!=199) return false;
        ram=std::move(next);
        return true;
    }

    // $1a4f8 evaluates the unchanged position and calls $18bfc. For the
    // observed Earth state, $18c28 writes a name and a city label,
    // then $1a506 waits for release. No simulation step is inferred here.
    [[nodiscard]] static std::optional<std::vector<AtariStartupTextByteWrite>>
    earth_status(AtariReloadRam& ram) {
        if (ram.callback_pending_ || ram.selection_<1 || ram.selection_>3
            || !value(ram,0x13e86,1,1) || !value(ram,0x17fce,2,1)
            || !value(ram,0x17fc2,2,74) || !ram.read(0x17fc8,2)
            || ram.word(0x17fc8)<7 || ram.word(0x17fc8)>191) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        // The observed initial values are zero. Admit untouched source bytes
        // only when the ownership map has no value for the corresponding word.
        constexpr const char* zero4="df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119";
        constexpr const char* zero2="96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7";
        // The first status visit starts with an empty descriptor. A later
        // visit retains the descriptor written by this same source routine.
        for (const auto a:{0x13e88U,0x13e8cU,0x11d48U})
            if (!next.read(a,4) && !admit(a,4,zero4)) return std::nullopt;
        const bool empty=value(next,0x13e88,4,0) && value(next,0x13e8c,4,0);
        const bool previous=value(next,0x13e88,4,0x80000000U) && value(next,0x13e8c,4,0xf1);
        if ((!empty && !previous) || !value(next,0x11d48,4,0)) return std::nullopt;
        if ((!next.read(0x11d1a,2) && !admit(0x11d1a,2,zero2))
            || !value(next,0x11d1a,2,0)) return std::nullopt;
        constexpr std::uint32_t status[]={0x150fa,0x151d3,0x151dd};
        constexpr const char* status_hash[]={
            "6cb22947841f7537b41626a25b658edeabe09b6b45f93d979618e26fde0703ca",
            "228a149717d15b9c5268e6e406df40be0b33afd01b110c277605e4012ab73365",
            "5b97db183b2dfa51fcd962bd163999992245cd82fbaa7f94a179042c7f1e8e0b"};
        constexpr const char* compressed_hash[]={
            "8308a5bb1dac3bffdaa5a9e6e016ee3f2d654c7acbdc7c272e8f831dc1f14414",
            "053a6811b92df04a513739c790cc5f966b8df1680d922a55189844981d5a966b",
            "d076d306efad567d0baa0a10255540060de10aca0185aaf40d122e82dd764bf8"};
        constexpr const char* suffix_hash[]={
            "28dbc2bd2883ea22ccc8fddbb1d4bc78f8354230f395c862911eb0fd579b3787",
            "24e081b794a6ad3c5fbdeecce8c8960e2951e70c38e2cf25276099b3fcbfb4ad",
            "73826acaee502a6055e33bf627d8655480852dfe98198bac26328f2afb31eaaf"};
        constexpr std::uint32_t city[]={0x1569f,0x1578e,0x157c5};
        constexpr const char* city_hash[]={
            "3f3679ccda1cc3bf0d12c878aa3493d3b5dffdfe2367b94de8a7b078f404a492",
            "74560f207fddc6711b190181c17a6483147c501dd3fe9ac3c3341ed897018d86",
            "e6133aa193063a86652004819c61e8b99baa8659b9ee36738e23b9ff7c293180"};
        const auto i=next.selection_-1;
        if (!admit(0x18bfc,0xe4,"e12aca96891e0b38379be5d61b52d272b081e6e53f0d6c8e024fc3e4e6575df1")
            || !admit(0x1a4f8,0x20,"8c8fe7c7d0f702620e4ca4440f971795ff9ef1b2a4449dfeafb5700526a460e5")
            || !admit(status[i],0x80,status_hash[i])
            || !admit(0x16a24,0x80,compressed_hash[i])
            || !admit(0x1481b,0x80,suffix_hash[i])
            || !admit(city[i],0x80,city_hash[i])) return std::nullopt;
        next.longword(0x13e88,0x80000000); next.longword(0x13e8c,0xf1);
        std::vector<AtariStartupTextByteWrite> writes;
        for (unsigned step=0;step<4;++step) {
            const auto text=step==1
                ? AtariStartupTextCommandProjection::compressed(next.bytes_,next.owned_,0,next.selection_)
                : AtariStartupTextCommandProjection::string(next.bytes_,next.owned_,
                    step==0 ? 0xac : step==2 ? 2 : 0xf1,next.selection_);
            if (!text) return std::nullopt;
            for (const auto& w:text->writes) {
                next.store(w.address,std::span(&w.value,1));
                writes.push_back(w);
            }
            next.longword(0x178dc,text->cursor); next.longword(0x178e0,text->line_start);
            next.longword(0x178d4,text->foreground); next.longword(0x178d8,text->background);
            const std::array<std::uint8_t,1> zero{0}; next.store(0x178f4,zero);
        }
        ram=std::move(next);
        return writes;
    }

    // $16e78 waits for both buttons. In the observed left-release path
    // $1858e leaves the already drawn cursor in place and $1a55e evaluates
    // the inactive sidebar entry before returning to the foreground loop.
    [[nodiscard]] static bool release_earth_status(AtariReloadRam& ram) {
        if (ram.callback_pending_ || !value(ram,0x17fce,2,1)
            || !value(ram,0x17fc2,2,74) || !value(ram,0x17fc8,2,96)
            || !value(ram,0x17fd3,1,1) || !value(ram,0x17fd4,1,0)
            || !value(ram,0x1a3f6,4,26)) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x16e78,0xe,"e1fa9f96332437bf74f76f9d28bb740a5509b4f7e44dc6210c181c15c4ba4344")
            || !admit(0x1a51a,0x44,"985ba5880247d943fa02d4d93da147666f53f7347842c22295581ad07033dea8"))
            return false;
        next.word_at(0x17fce,0);
        next.startup_foreground_services_projected_=false;
        next.startup_foreground_idle_poll_projected_=false;
        if (!AtariStartupMapToCursorProjection::project_foreground_idle_services(next)) return false;
        ram=std::move(next);
        return true;
    }

private:
    static bool value(const AtariReloadRam& ram,std::uint32_t a,unsigned n,std::uint32_t expected) {
        if (!ram.read(a,n)) return false;
        const auto actual=n==1 ? ram.bytes_[a] : n==2 ? ram.word(a) : ram.long_at(a);
        return actual==expected;
    }

    // $2a49c with $2a498=4 requests sound $17. Only the two channel
    // descriptors of its negative header are projected here.
    static bool sound_17(AtariReloadRam& ram) {
        if (!value(ram,0x298a6,1,0) || !value(ram,0x298a8,2,0xf0)
            || !value(ram,0x29f12,4,0x2a866) || !value(ram,0x29f94,1,0)) return false;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if (a>ram.bytes_.size() || n>ram.bytes_.size()-a
                || to_hex(sha256(std::span(ram.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(ram.owned_.begin()+a,n,1);
            return true;
        };
        if (!admit(0x2a49c,0x28,"629024781335cfa6d0496d3f65a5b8265921b544beedb79c7e62c5876778f30c")
            || !admit(0x29fe2,0x194,"173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740")
            || !admit(0x2a9d6,16,"4eccf414a4f0ebe4c0dee0d05b2c16ea500551f3165c77c29f8b5a7d668544ea")
            || !admit(0x2b1f6,36,"7a97d61006e4bb2321b62f096ff4f2f9d1920857fc8cbec12c170a3a850d5cac")
            || !admit(0x2b180,36,"afa2bc99a982d7d287ea2538df16ec59a05bc6cad63234778ca5c93464065f31"))
            return false;
        for (unsigned ch=4;ch<6;++ch) {
            const auto source=ch==4 ? 0x2b1f8U : 0x2b182U;
            const auto dest=0x298d2U+ch*0xa0U;
            ram.longword(0x298b2U+ch*4,0);
            ram.store(dest,std::span(ram.bytes_).subspan(source,34));
            ram.longword(0x298b2U+ch*4,dest);
        }
        return true;
    }
};

} // namespace eon

#pragma once

#include "engine/deuteros_atari_startup_sound_prefix.hpp"

namespace eon {

struct AtariStartupSoundDispatchReceipt {
    std::uint32_t return_pc;
    unsigned input;
};

// The three bounded $29fe2 calls observed on this startup path. The source
// copies control tables; this projection does not synthesize PSG output or
// establish a general sound driver. Unrecognised commands fail atomically.
class AtariStartupSoundDispatchProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupSoundDispatchReceipt> project_next(
        AtariReloadRam& ram, unsigned input) {
        constexpr unsigned inputs[]={0,0x36,0x37};
        constexpr std::uint32_t returns[]={0x18e88,0x18e9a,0x18ea4};
        const auto phase=ram.startup_sound_dispatches_;
        if (!ram.startup_sound_prefix_projected_ || ram.callback_pending_
            || phase>=3 || input!=inputs[phase]) return std::nullopt;
        auto next=ram;
        if (!phase && !admit_prestate(next)) return std::nullopt;
        if (phase==1) next.word_at(0x2a49a,3); // $18e88
        if (!next.read(0x29f12,4) || next.long_at(0x29f12)!=0x2a866
            || !next.read(0x29f94,1) || next.bytes_[0x29f94]!=0
            || !next.read(0x298a8,2)) return std::nullopt;
        const auto base=next.long_at(0x29f12);
        const auto header=base+input*16;
        if (!next.read(header,16)) return std::nullopt;
        const auto note=next.word(header);
        if (note!=0 && note!=6) return std::nullopt;
        if (!note) next.longword(0x298ca,0);
        else {
            const auto entry=base-0x80+note*4;
            if (!next.read(entry,4)) return std::nullopt;
            const auto source=base+next.long_at(entry);
            if (!copy_table(next,source,0x29c92,0x298ca)) return std::nullopt;
        }
        for (unsigned ch=0;ch<6;++ch) {
            const auto offset=next.word(header+4+ch*2);
            if (offset&1U) continue;
            const auto pointer=0x298b2U+ch*4;
            if (!offset) next.longword(pointer,0);
            else if (!copy_table(next,base+offset,0x298d2U+ch*0xa0,pointer))
                return std::nullopt;
        }
        next.word_at(0x298a8,next.word(header+2));
        ++next.startup_sound_dispatches_;
        ram=std::move(next);
        return AtariStartupSoundDispatchReceipt{returns[phase],input};
    }

    [[nodiscard]] static bool project_counter(AtariReloadRam& ram) {
        if (ram.startup_sound_dispatches_!=3 || ram.startup_sound_counter_projected_
            || ram.callback_pending_ || !ram.read(0x18888,2) || ram.word(0x18888)!=0)
            return false;
        auto next=ram;
        if (!admit(next,0x18e10,0x34,"f48c20665aa7f667391fe4526a321ec404d0a216cf9a1045283756ed32bbe39c"))
            return false;
        // $18ea4 calls $18e10 with D0=7. A zero counter skips
        // the optional sprite call, then $18e3c stores D0.
        next.word_at(0x18888,7);
        next.startup_sound_counter_projected_=true;
        ram=std::move(next);
        return true;
    }

private:
    static bool admit(AtariReloadRam& ram,std::uint32_t address,std::size_t size,const char* hash) {
        if (address>ram.bytes_.size() || size>ram.bytes_.size()-address
            || to_hex(sha256(std::span(ram.bytes_).subspan(address,size)))!=hash) return false;
        std::fill_n(ram.owned_.begin()+address,size,1);
        return true;
    }

    static bool admit_prestate(AtariReloadRam& ram) {
        // The source preamble's last writer of $29f12 is $2a182.
        // Its first instruction installs the table pointer. The observed
        // $298a8 and $29f94 values match these cold-image bytes.
        if (!admit(ram,0x2a182,0x18,"f2b6a0f68dea5e9bde170a33cf7d83b88ef8d5bcdb4bcd4e8b35890c3f858914")
            || (ram.startup_prelude_sound_projected_
                ? (!ram.read(0x29f12,4) || ram.long_at(0x29f12)!=0x2a866)
                : !admit(ram,0x29f12,4,"78261d1aa70c19c23030ff2491465d3492763dd780af715ae31a3a85bedcf3b9"))
            || !admit(ram,0x298a8,2,"039eb3770b3d1f1a61c6ea162b47ea17b97aed890c18e7857481fdfaba4625e4")
            || !admit(ram,0x29f94,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !admit(ram,0x29fe2,0x194,"173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740")
            || !admit(ram,0x18e82,0x28,"fb3415c05ec444b5cab5d9feff48211387429d79629475c85f74dcfcc1b3efe9")
            || !admit(ram,0x2a866,16,"17fbdae038f90863dbe83f0880562bc1284031530d0857783dcfa3226fefb815")
            || !admit(ram,0x2a7fe,4,"af5b5fe0f14ed89c75961921cc63e05cb4adde03704441f83211a8e46d0f046b")
            || !admit(ram,0x2abc6,32,"92e4b5cfb0d3fdb8d9995784e1bc2f725f17cc7d844751824cbc3ec3a37b63bf")
            || !admit(ram,0x2ad16,36,"259f1f2d731733265aa2fde89984f3759133afb3f9de2ebb1f9225c6c676aa25")
            || !admit(ram,0x2b61c,20,"d595f0d8a53564ece58cf794d37bda2b9791ae16b3a5bf94b169224f11117640")
            || !admit(ram,0x2b8cc,20,"177df3524b7f6a031a5aee4ecbf1c39f19c00c62a314a99cd1571c0970f415ce"))
            return false;
        if (ram.long_at(0x2a188)!=0x29f12) return false;
        ram.longword(0x29f12,ram.long_at(0x2a184));
        return true;
    }

    static bool copy_table(AtariReloadRam& ram,std::uint32_t source,
        std::uint32_t destination,std::uint32_t pointer) {
        if (!ram.read(source,2)) return false;
        const auto words=(static_cast<unsigned>(ram.word(source))<<3U)+1;
        if (words>17) return false;
        const auto data=ram.read(source+2,words*2);
        if (!data || destination>ram.bytes_.size() || words*2>ram.bytes_.size()-destination)
            return false;
        ram.store(destination,*data);
        ram.longword(pointer,destination);
        return true;
    }
};

} // namespace eon

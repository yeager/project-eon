#pragma once

#include "engine/deuteros_atari_startup_resource_1e.hpp"

namespace eon {

struct AtariStartupSoundPrefixReceipt {
    std::uint32_t stop_before, return_pc, d0;
};

// $18e6e sets the random-table pointer and flag. $2a484 then clears
// the sound control word and byte before branching to $29fe2.
// The sound dispatch and its PSG/timer effects are deliberately pending.
class AtariStartupSoundPrefixProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupSoundPrefixReceipt> project(AtariReloadRam& ram) {
        if (!ram.startup_resource_1e_projected_ || ram.callback_pending_
            || ram.startup_sound_prefix_projected_ || ram.startup_random_table_prepared_
            || !matches(ram,0x18e6e,0x14,"bbf93bc65496a46ccad3d96d043bdcacf8860ce4bd6879155ae84a0ad63dee05")
            || !matches(ram,0x2a484,0x14,"8e15fa510678410e3e101b555e294eb2feba6a72e04e49006deae21a8b76afea")
            || !matches(ram,0x29fe2,0x10,"3d26f6c23512383fc579c0616da18659ccf2d0fc69b96b6cd9975b68d496c1f7")
            || !ram.read(0x1a40e,4) || ram.long_at(0x1a40e)!=0)
            return std::nullopt;
        // LEA $18eb8,A0; MOVE.L A0,$1a40e; MOVE.B #1,$13e86.
        ram.longword(0x1a40e,0x18eb8);
        const std::array<std::uint8_t,1> one{1}, zero{0};
        ram.store(0x13e86,one);
        // MOVEQ #0,D0; MOVE.W D0,$2a49a; MOVE.B D0,$298a6.
        ram.word_at(0x2a49a,0);
        ram.store(0x298a6,zero);
        ram.startup_sound_prefix_projected_=true;
        return AtariStartupSoundPrefixReceipt{0x29fe2,0x18e88,0};
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram,std::uint32_t address,
        std::size_t count,const char* hash) {
        const auto bytes=ram.read(address,count);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon

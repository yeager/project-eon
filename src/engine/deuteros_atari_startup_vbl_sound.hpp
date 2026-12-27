#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"

namespace eon {

struct AtariStartupPsgWrite {
    std::uint8_t register_number, value;
};

struct AtariStartupVblSoundReceipt {
    std::uint32_t stop_before_address;
    std::vector<AtariStartupPsgWrite> writes;
};

// The first $2a296 call, limited to the branch where each active voice
// remains within its current duration. PSG bus writes are returned in source
// order. No waveform synthesis or subsequent callback is implied.
class AtariStartupVblSoundProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupVblSoundReceipt> project(AtariReloadRam& ram) {
        if(!ram.callback_pending_ || !ram.startup_vbl_next_services_
            || !ram.startup_prelude_sound_projected_ || ram.startup_vbl_sound_projected_)
            return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
            || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if(!admit(0x2a296,0x8c,"e06fdc6447edb43fb6bd447269e51e2c3d786b3c52786067fa0a7b7fcc431949")
            || !admit(0x2a322,0xe8,"555f0e50062c60aceee7579983e3b58b82311ce294d5ca45be2a301f8655ccfb")
            || !admit(0x2a27e,0x20,"13b56c16818f71befad80ec7a62b360b490a88b35e568fed596da67a58e0b404")
            || !admit(0x2a19c,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !admit(0x2a54c,4,"df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
            || !admit(0x29f32,10,"13c6a7b85fcb0443c1d31dafe22561aac714fbaa99d3b9a56474d8dda0c9aee0")
            || !admit(0x29f42,10,"13c6a7b85fcb0443c1d31dafe22561aac714fbaa99d3b9a56474d8dda0c9aee0")
            || !next.read(0x4ba,4) || !next.read(0x298ae,4)
            || !next.read(0x298a8,2) || !next.read(0x298b2,0x20)
            || next.bytes_[0x2a19c] || next.long_at(0x2a54c)
            || next.long_at(0x298ca) || next.long_at(0x298ce)) return std::nullopt;
        const auto clock=next.long_at(0x4ba), last=next.long_at(0x298ae);
        const auto delta=static_cast<std::uint16_t>(clock-last);
        next.longword(0x298ae,clock);
        next.word_at(0x298ac,delta);
        AtariStartupVblSoundReceipt receipt{0x18a2c,{}};
        const auto emit=[&](unsigned reg,unsigned value) {
            receipt.writes.push_back({static_cast<std::uint8_t>(reg&15U),static_cast<std::uint8_t>(value)});
        };
        for(unsigned i=0;i<6;++i) {
            const auto pointer=0x298b2U+i*4U;
            const auto voice=next.long_at(pointer);
            if(!voice) continue;
            if(!next.read(voice,10)) return std::nullopt;
            const auto duration=next.word(voice);
            if(!duration) continue;
            const auto elapsed=static_cast<std::uint16_t>(next.word(voice+2)+delta);
            // $2a350 handles a duration boundary. It is not admitted here.
            if(elapsed>=duration) return std::nullopt;
            next.word_at(voice+2,elapsed);
            const auto value=next.word(voice+8);
            const auto channel=5U-i, table=0x2a27eU+i*4U;
            emit(next.word(table),(channel&1U) ? value : value&0x1fU);
            if(channel&1U) emit(next.word(table+2),value>>8U);
        }
        emit(7,next.word(0x298a8));
        next.startup_vbl_sound_projected_=true;
        ram=std::move(next);
        return receipt;
    }
};

} // namespace eon

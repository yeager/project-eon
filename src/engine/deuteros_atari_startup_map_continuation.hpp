#pragma once

#include "engine/deuteros_atari_startup_first_map_block.hpp"

namespace eon {

// Each source block is transactional. Unknown signed RNG reads remain a
// boundary until the corresponding RAM has established provenance.
class AtariStartupMapContinuationProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupFirstMapBlockReceipt> project_next(
        AtariReloadRam& ram) {
        const auto block=ram.startup_map_blocks_completed_;
        const auto sizes=ram.read(0x143b9,8);
        const auto code=ram.read(0x264de,0xcc);
        if (block<1 || block>=8 || !ram.startup_map_prefix_projected_
            || ram.callback_pending_ || !sizes || !code
            || to_hex(sha256(*sizes))!="ae1ea699e7cccb1ff2fc77f49d2ce6692be4c57bee410155cedc760d8a20b90d"
            || to_hex(sha256(*code))!="3f88537ea313ea7d58a58fae3fe1dd2781ed8e011f21414c2f73901372d8330a")
            return std::nullopt;
        unsigned offset=0;
        for(unsigned i=0;i<block;++i) offset+=(*sizes)[i];
        const unsigned size=(*sizes)[block];
        if (!size || size>34 || !ram.read(0x13f8c+offset*2,size*2)
            || !ram.read(0x140a2+offset,size)) return std::nullopt;
        auto next=ram;
        std::size_t count=0;
        const auto random=[&]() -> std::optional<std::uint32_t> {
            // Some first-VBL clock/language combinations require more than
            // 8192 source random calls in a block.
            if (++count>65536) return std::nullopt;
            const auto result=AtariStartupRandomProjection::step(next,0);
            return result ? std::optional(result->d0) : std::nullopt;
        };
        const auto index=[&]() -> std::optional<unsigned> {
            const auto value=random();
            return value ? std::optional((*value&255U)%size) : std::nullopt;
        };
        const auto population=[](std::uint16_t word) {
            return std::popcount(static_cast<unsigned>(word&0x3fffU));
        };
        const auto board=0x13f8cU+offset*2;
        const auto original=next.word(0x13f38);
        const auto initial=index();
        if (!initial) return std::nullopt;
        next.word_at(board+*initial*2,original);
        for(int bit=13;bit>=0;--bit) {
            if(original&(1U<<bit)) continue;
            auto slot=index();
            if(!slot) return std::nullopt;
            unsigned tries=0;
            while(population(next.word(board+*slot*2))>=8) {
                if(++tries>=size) return std::nullopt;
                slot=(*slot+1)%size;
            }
            const auto word=next.word(board+*slot*2);
            next.word_at(board+*slot*2,word|(1U<<bit));
        }
        for(unsigned i=0;i<7U*size+1U;++i) {
            const auto value=random();
            const auto slot=index();
            if(!value || !slot) return std::nullopt;
            unsigned bit=*value&15U;
            if(bit>=14) bit-=14;
            const auto word=next.word(board+*slot*2);
            if(population(word)<8) next.word_at(board+*slot*2,word|(1U<<bit));
        }
        for(unsigned slot=0;slot<size;++slot) {
            auto word=next.word(board+slot*2);
            unsigned tries=0;
            while(population(word)<4) {
                if(++tries>8192) return std::nullopt;
                const auto value=random();
                if(!value) return std::nullopt;
                unsigned bit=*value&15U;
                if(bit>=14) bit-=14;
                word=static_cast<std::uint16_t>(word|(1U<<bit));
                next.word_at(board+slot*2,word);
            }
            const std::array<std::uint8_t,1> tile{static_cast<std::uint8_t>((word>>5U)&15U)};
            next.store(0x140a2+offset+slot,tile);
        }
        const auto seed=next.word(0x17064);
        ++next.startup_map_blocks_completed_;
        ram=std::move(next);
        return AtariStartupFirstMapBlockReceipt{0x265aa,count,seed};
    }
};

} // namespace eon

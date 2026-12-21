#pragma once

#include "engine/deuteros_atari_startup_random.hpp"
#include <bit>

namespace eon {

struct AtariStartupFirstMapBlockReceipt {
    std::uint32_t stop_before_address;
    std::size_t random_steps;
    std::uint16_t final_seed;
};

// Bounded first iteration of $264a6..$264d4. The caller must establish
// the source preamble and clock. No later block is admitted by this receipt.
class AtariStartupFirstMapBlockProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupFirstMapBlockReceipt> project(
        AtariReloadRam& ram) {
        if (!ram.startup_random_table_prepared_ || ram.startup_map_prefix_projected_
            || ram.callback_pending_ || !matches(ram,0x26464,0x146,
                "a4a89ff3ef8ae310ba359fac2d77b219a4adad8d2c389818398e0841a8c92714")
            || !matches(ram,0x26434,0x30,
                "b1b9b4066a75ae13928a050952416829447e6e46493780b2d72ea92d8fef0337"))
            return std::nullopt;
        // These ranges were independently observed at $26466. Pages with
        // unprojected writes are excluded and remain unowned.
        constexpr std::array<std::array<std::uint32_t,2>,2> ranges{{
            {0x116b4,0x11d00},{0x11e00,0x16e00}}};
        constexpr const char* hashes[]={
            "1f368778a4e78ce87047affbf3b57f83e37cd7860b5fd0deea69001c93e223b2",
            "929986746a3e361ec57bc353d9c1275e2a6a21c7d9bbc136cc2b227ed0e6e43b",
            "aabc70f5f4d493b11d68c0b54c7ac79ebd2c296601b598c77c5e611734549d1b"};
        if (ram.selection_<1 || ram.selection_>3) return std::nullopt;
        std::vector<std::uint8_t> evidence;
        for (const auto& range:ranges) {
            // Unowned cold bytes are only candidates. Admit them atomically
            // below after the complete observed map-entry snapshot matches.
            evidence.insert(evidence.end(),ram.bytes_.begin()+range[0],
                ram.bytes_.begin()+range[1]);
        }
        if (to_hex(sha256(evidence))!=hashes[ram.selection_-1]) return std::nullopt;
        auto next=ram;
        for (const auto& range:ranges)
            std::fill(next.owned_.begin()+range[0],next.owned_.begin()+range[1],1);
        const auto size=next.read(0x143b9,1);
        if (!size || (*size)[0]!=4 || !next.read(0x13f8c,8)) return std::nullopt;
        std::size_t count=0;
        const auto random=[&]() -> std::optional<std::uint32_t> {
            if (++count>8192) return std::nullopt;
            const auto result=AtariStartupRandomProjection::step(next,0);
            return result ? std::optional(result->d0) : std::nullopt;
        };
        const auto index=[&]() -> std::optional<unsigned> {
            const auto value=random();
            if (!value) return std::nullopt;
            return (*value & 255U)%(*size)[0];
        };
        const auto initial=random();
        if (!initial) return std::nullopt;
        const std::array<std::uint8_t,1> flag{1};
        next.store(0x26464,flag);
        next.word_at(0xb80e,static_cast<std::uint16_t>((*initial & 127U)+1));
        if (!AtariStartupMapPrefixProjection::project(next)) return std::nullopt;
        const auto population=[](std::uint16_t word) {
            return std::popcount(static_cast<unsigned>(word & 0x3fffU));
        };
        constexpr std::uint32_t board=0x13f8c;
        const auto original=next.word(0x13f38);
        const auto initial_slot=index();
        if (!initial_slot) return std::nullopt;
        next.word_at(board+*initial_slot*2,original);
        for (int bit=13;bit>=0;--bit) {
            if (original & (1U<<bit)) continue;
            auto slot=index();
            if (!slot) return std::nullopt;
            unsigned tries=0;
            while (population(next.word(board+*slot*2))>=8) {
                if (++tries>=(*size)[0]) return std::nullopt;
                slot=(*slot+1)%(*size)[0];
            }
            const auto value=next.word(board+*slot*2);
            // Register bit operations use the full data register.
            next.word_at(board+*slot*2,value | (1U<<bit));
        }
        for (unsigned i=0;i<7U*(*size)[0]+1U;++i) {
            const auto value=random();
            const auto slot=index();
            if (!value || !slot) return std::nullopt;
            unsigned bit=*value & 15U;
            if (bit>=14) bit-=14;
            const auto word=next.word(board+*slot*2);
            if (population(word)<8) next.word_at(board+*slot*2,word | (1U<<bit));
        }
        for (unsigned slot=0;slot<(*size)[0];++slot) {
            auto word=next.word(board+slot*2);
            unsigned tries=0;
            while (population(word)<4) {
                if (++tries>8192) return std::nullopt;
                const auto value=random();
                if (!value) return std::nullopt;
                unsigned bit=*value & 15U;
                if (bit>=14) bit-=14;
                word=static_cast<std::uint16_t>(word | (1U<<bit));
                next.word_at(board+slot*2,word);
            }
            const std::array<std::uint8_t,1> tile{static_cast<std::uint8_t>((word>>5U)&15U)};
            next.store(0x140a2+slot,tile);
        }
        const auto seed=next.word(0x17064);
        next.startup_map_blocks_completed_=1;
        ram=std::move(next);
        return AtariStartupFirstMapBlockReceipt{0x265aa,count,seed};
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram,std::uint32_t address,
        std::size_t size,const char* hash) {
        const auto bytes=ram.read(address,size);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon

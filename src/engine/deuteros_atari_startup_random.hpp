#pragma once

#include "engine/deuteros_atari_startup_map_prefix.hpp"

namespace eon {

struct AtariStartupRandomReceipt {
    std::uint32_t d0, table_address;
    std::uint16_t seed;
};

// Source-bounded $17066. Signed table indices require owned bytes.
class AtariStartupRandomProjection {
public:
    [[nodiscard]] static bool seed_from_source(AtariReloadRam& ram,
        std::uint32_t owned_lowmem_25e4) {
        if (!ram.startup_resource_1e_projected_ || ram.startup_random_seeded_
            || ram.callback_pending_
            || !matches(ram,0x171e4,0xc,"d28b432c9db2e1edbcc91ee7bad7d1e86350a55840175d4363e636fbbc871ed4"))
            return false;
        ram.word_at(0x17064,static_cast<std::uint16_t>(owned_lowmem_25e4>>3U));
        ram.startup_random_seeded_=true;
        return true;
    }

    // $18e6e..$18e82 sets a pointer used by the random table.
    // The following $2a484 call is deliberately outside this receipt.
    [[nodiscard]] static bool prepare_table(AtariReloadRam& ram) {
        if (!ram.startup_random_seeded_ || ram.startup_random_table_prepared_
            || ram.callback_pending_
            || !matches(ram,0x18e6e,0x14,"bbf93bc65496a46ccad3d96d043bdcacf8860ce4bd6879155ae84a0ad63dee05")
            || !matches(ram,0x1a40e,4,ram.startup_sound_prefix_projected_
                ? "b2deb0800ae3a40d0172d89fda7d6ac7be4b61788a50481629d94b5ce583de8c"
                : "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"))
            return false;
        const auto table=ram.read(0x196b4,0x8000);
        if (!table) return false;
        std::vector<std::uint8_t> expected(table->begin(),table->end());
        constexpr unsigned at=0x1a40e - 0x196b4;
        expected[at]=0; expected[at+1]=1; expected[at+2]=0x8e; expected[at+3]=0xb8;
        if (to_hex(sha256(expected))!="0013d516a62ea5e74439085831a3dbb1939d3c7653c77365cb0d9994124bc916")
            return false;
        if (!ram.startup_sound_prefix_projected_) {
            ram.longword(0x1a40e,0x18eb8);
            const std::array<std::uint8_t,1> flag{1};
            ram.store(0x13e86,flag);
        } else if (!ram.read(0x13e86,1) || ram.bytes_[0x13e86]!=1) return false;
        ram.startup_random_table_prepared_=true;
        return true;
    }

    [[nodiscard]] static std::optional<AtariStartupRandomReceipt> step(
        AtariReloadRam& ram,std::uint32_t incoming_d0) {
        if (!ram.startup_random_table_prepared_ || ram.callback_pending_
            || !matches(ram,0x17066,0x26,"b200a763ecac0e26b1799470cd19b7f004ccbe64c98e72570640b18dda8897c2")
            || !ram.read(0x17064,2) || !ram.read(0x18850,4)) return std::nullopt;
        const auto seed=ram.word(0x17064);
        const unsigned index=seed & 0xfffeU;
        const auto displacement=static_cast<int>(index)-(index>=0x8000 ? 0x10000 : 0);
        const auto address=static_cast<std::uint32_t>(0x196b4+displacement);
        if (!ram.read(address,2)) return std::nullopt;
        const auto d0=((incoming_d0 & 0xffff0000U)|ram.word(address))+ram.long_at(0x18850);
        const auto next=static_cast<std::uint16_t>(seed+d0);
        ram.word_at(0x17064,next);
        return AtariStartupRandomReceipt{d0,address,next};
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram,std::uint32_t address,
        std::size_t count,const char* hash) {
        const auto bytes=ram.read(address,count);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon

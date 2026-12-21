#pragma once

#include "engine/deuteros_atari_startup_resource_1e.hpp"

namespace eon {

// Only the $2648a..$264a6 conversion. The preceding $17066 random
// service and $26464/$b80e writes require separate owned state.
class AtariStartupMapPrefixProjection {
public:
    [[nodiscard]] static bool project(AtariReloadRam& ram) {
        if (!ram.startup_resource_1e_projected_ || ram.startup_map_prefix_projected_
            || ram.callback_pending_
            || !matches(ram,0x2648a,0x1c,"abea0076746025c8c399679dfe266a48c6a9eef7a80ad5901fbd7006c5887950")
            || !matches(ram,0x13f38,84,"2fb19a2f6901dccbb4d0acaba1235d3ef7125c230eaf153c492a745617820784"))
            return false;
        const auto source=*ram.read(0x13f38,84);
        std::array<std::uint8_t,42> converted{};
        for (unsigned i=0;i<converted.size();++i) {
            const auto word=(static_cast<unsigned>(source[i*2])<<8U)|source[i*2+1];
            converted[i]=static_cast<std::uint8_t>((word>>5U)&15U);
        }
        ram.store(0x14078,converted);
        ram.startup_map_prefix_projected_=true;
        return true;
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram,std::uint32_t address,
        std::size_t count,const char* hash) {
        const auto bytes=ram.read(address,count);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon

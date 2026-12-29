#pragma once

#include "engine/deuteros_amiga_shuttle_duration_eon.hpp"

namespace eon {

struct DeuterosShuttleCallerReturnEon {
    std::uint32_t next = 0, return_address = 0;
};

// $302f8 calls $30542. The clear bit-zero branch calls $305bc at
// $3057c, whose final text service returns from $30870 to $30580.
// $30580 calls the VBeamPos/BltBitMap/WaitBlit sequence at $2d4aa.
// Stop before the first graphics.library service.
[[nodiscard]] inline std::optional<DeuterosShuttleCallerReturnEon>
advance_deuteros_shuttle_caller_return_eon(const NativeRuntimeMemory& memory,
    std::uint32_t record, const DeuterosShuttleFuelEon& fuel) {
    using namespace deuteros_action_button_detail;
    const auto display=read(memory,0x1f168,4);
    if (fuel.stop_before!=0x30870 || !display || record<0x1a376 || record>=0x1a376+16*0x18
        || (record-0x1a376)%0x18 || read(memory,0x19d30,4)!=record
        || read(memory,record,2)!=0 || read(memory,record+2,2)!=1 || read(memory,record+15,1)!=0
        || read(memory,0x1f974,4)!=*display+24U*160U+27U
        || read(memory,0x1f98c,1)!=0 || read(memory,0x1f98e,1)!=0
        || read(memory,0x1fe54,1)!=0 || read(memory,0x222b6,4)!=0
        || read(memory,0x222b2,4)!=0x21982)
        return std::nullopt;
    for (const auto& [at,size,hash] : {
        std::tuple<std::uint32_t,std::size_t,std::string_view>{0x30870,2,"1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad"},
        {0x302f8,0xc,"320c717c363fa9346c72a6563ea0524f45070dbfe4114962f94cfd3a9225b181"},
        {0x30542,0x3c,"b18446a78fe0b9dc791e405370195eec125c6ed5a95bbcda38d8e96da7a337d0"},
        {0x305bc,0x1c,"ac5c02ae74cbe2dfa1c6267d45135bd011f808523d5b53b232600419fa020949"},
        {0x3057c,4,"1775cb33d74b9c05ecf3e7d3bb39b5fd82bbcc119a85a416deb81fd1696d640e"},
        {0x3036e,0x10,"a814411398c3450e58faf3d0f430970c3bc086c7849a872c584356bff519d323"}})
        if (!matches(memory,at,size,hash)) return std::nullopt;
    return DeuterosShuttleCallerReturnEon{0x2d4aa,0x30586};
}

} // namespace eon

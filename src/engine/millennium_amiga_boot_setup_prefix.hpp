#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaBootSetupPrefix {
    std::uint32_t request=0, saved_request_slot=0, call=0, return_address=0;
    std::uint32_t length_address=0, command_address=0, flags_address=0;
    std::uint32_t exec_source=0, pending_read=0;
    std::int16_t vector=0;
};

// The boot ABI supplies A1 as an open trackdisk request. Eon assigns its
// virtual address and owns the request. Stop before the ExecBase read.
[[nodiscard]] inline std::optional<MillenniumAmigaBootSetupPrefix>
millennium_amiga_boot_setup_prefix(std::span<const std::uint8_t> copied,
    std::uint32_t entry,std::uint32_t request,
    bool owned_request) {
    // copied begins at $66032 and ends at $663ff.
    if (copied.size()!=0x3ce || entry!=0x6629e || !owned_request
        || request<0x14 || request>0xffffd6 || (request&1U)
        || to_hex(sha256(copied.subspan(0xf6,0x24)))!=
            "c15a743641fc0cb518d5df2686d7f5e1f3644d5f584374e890206d57f4c34d96"
        || to_hex(sha256(copied.subspan(0x26c,0x48)))!=
            "df04ab18a033804ce0c8ce1a437ecefd708b2f6c01ceb55cb417296b62bf4143")
        return std::nullopt;
    return MillenniumAmigaBootSetupPrefix{request,0x66042,0x662ae,0x662b4,
        request+0x24,request+0x1c,request+0x1e,4,0x66142,-0x1c8};
}

} // namespace eon

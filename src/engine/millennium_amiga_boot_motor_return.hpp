#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_boot_setup_prefix.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaBootMotorReturn {
    std::uint32_t request=0, next_call=0, return_address=0;
    std::uint32_t destination=0, length=0, disk_offset=0;
    // Eon's virtual trackdisk service has switched its motor on. No
    // historical device, ExecBase, CPU stack or result is asserted.
    bool virtual_motor_on=false;
};

// Model only the synchronous TD_MOTOR(on) service and subsequent literal
// caller instructions. The caller does not consume DoIO's result. The next
// disk transfer is a separate boundary.
[[nodiscard]] inline std::optional<MillenniumAmigaBootMotorReturn>
millennium_amiga_boot_motor_return(std::span<const std::uint8_t> copied,
    const MillenniumAmigaBootSetupPrefix& prefix, bool request_fields_owned,
    bool virtual_trackdisk_open) {
    if (copied.size()!=0x3ce || !request_fields_owned || !virtual_trackdisk_open
        || prefix.request<0x14 || prefix.request>0xffffd6 || (prefix.request&1U)
        || prefix.saved_request_slot!=0x66042 || prefix.call!=0x662ae
        || prefix.return_address!=0x662b4 || prefix.length_address!=prefix.request+0x24
        || prefix.command_address!=prefix.request+0x1c || prefix.flags_address!=prefix.request+0x1e
        || prefix.exec_source!=4 || prefix.pending_read!=0x66142 || prefix.vector!=-0x1c8
        || to_hex(sha256(copied.subspan(0x110,0x0a)))!=
            "2501e792455213f9a85b3ff53dcb9cd3382d99526df8a909cffa3cdf9df8cdab"
        || to_hex(sha256(copied.subspan(0x282,0x1c)))!=
            "9af205775d2273c2c42942c504c2789f0faae6c3fec4e8e1e50ebec1a03642a7")
        return std::nullopt;
    // MOVE.L #$41000,D1; MOVE.L #$24200,D0; MOVE.L #$1600,D7;
    // MULU.W #$50,D7. The following JSR is not executed here.
    return MillenniumAmigaBootMotorReturn{prefix.request,0x662ca,0x662d0,
        0x41000,0x24200,0x1600U*0x50U,true};
}

} // namespace eon

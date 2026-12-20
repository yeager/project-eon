#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_boot_read.hpp"

#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaBootMotorOff {
    std::uint32_t request=0, pending_stack_read=0;
    bool virtual_motor_off=false;
};

// The same Eon-owned mounted device completes the motor-off command.
// The caller then clears D0 and reads its stack pointer from $7ff00.
// Stop before that read because its value is not yet established.
[[nodiscard]] inline std::optional<MillenniumAmigaBootMotorOff>
millennium_amiga_boot_motor_off(std::span<const std::uint8_t> copied,
    const MillenniumAmigaBootReadPlan& read,std::uint32_t mounted_generation,
    bool request_owned,bool transfer_complete,bool virtual_motor_on) {
    if (copied.size()!=0x3ce || !request_owned || !transfer_complete || !virtual_motor_on
        || read.request!=0x80000 || read.command!=0x8002 || read.next_call!=0x6614c
        || read.disk_generation==0 || read.disk_generation!=mounted_generation
        || to_hex(sha256(copied.subspan(0x11a,0x20)))!=
            "672282c4eeb61abb8e59753da42fd864e3fa5024753651777bafa7950c48d17f"
        || to_hex(sha256(copied.subspan(0x298,0x1c)))!=
            "1d068d1b12fbd71f53534cba43dde11ce19eee6bdc05e49af4388c04de170bd2")
        return std::nullopt;
    return MillenniumAmigaBootMotorOff{read.request,0x662d2,true};
}

} // namespace eon

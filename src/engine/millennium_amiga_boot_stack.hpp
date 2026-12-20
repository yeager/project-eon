#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_boot_motor_off.hpp"

#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaBootStackTransfer {
    std::uint32_t initial_sp=0, saved_sp_address=0, temporary_sp=0;
    std::uint32_t return_slot=0, return_address=0, target=0;
    std::uint32_t request=0;
};

// Eon reserves a virtual boot stack. The original boot SP and the saved
// register values are unknown. Only the restored virtual SP and JSR return
// are published. Scratch register-save bytes must remain unowned.
[[nodiscard]] inline std::optional<MillenniumAmigaBootStackTransfer>
millennium_amiga_boot_stack_transfer(std::span<const std::uint8_t> boot,
    std::span<const std::uint8_t> copied,const MillenniumAmigaBootMotorOff& motor,
    std::uint32_t initial_sp,bool stack_unowned,bool request_owned) {
    if (boot.size()!=0x400 || copied.size()!=0x3ce || !stack_unowned || !request_owned
        || !motor.virtual_motor_off || motor.request!=0x80000 || motor.pending_stack_read!=0x662d2
        || initial_sp<0x40 || initial_sp>0x7ff80 || (initial_sp&1U)
        || initial_sp-0x40<0x7ff04
        || to_hex(sha256(boot.subspan(0x1e,0x10)))!=
            "aa13d4640581bbe269588222043b776fc6abcd7ba91c56acab32a70749be783a"
        || to_hex(sha256(copied.subspan(0x298,0x1c)))!=
            "1d068d1b12fbd71f53534cba43dde11ce19eee6bdc05e49af4388c04de170bd2")
        return std::nullopt;
    return MillenniumAmigaBootStackTransfer{initial_sp,0x7ff00,0x7fe00,
        initial_sp-4,0x662e6,0x41000,motor.request};
}

} // namespace eon

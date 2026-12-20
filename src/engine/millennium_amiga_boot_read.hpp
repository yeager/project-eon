#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_boot_motor_return.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaBootReadChunk {
    std::uint32_t destination=0, disk_offset=0, length=0;
};

struct MillenniumAmigaBootReadPlan {
    std::array<MillenniumAmigaBootReadChunk,27> chunks{};
    std::uint32_t request=0, disk_generation=0, next_call=0;
    std::uint16_t command=0;
};

// Eon models a synchronous read from the same immutable mounted ADF.
// The generation is Eon-owned and changes on remount. No original device
// completion, stack, or register values are inferred.
[[nodiscard]] inline std::optional<MillenniumAmigaBootReadPlan>
millennium_amiga_boot_read_plan(std::span<const std::uint8_t> copied,
    const MillenniumAmigaBootMotorReturn& motor,
    std::span<const std::uint8_t> stage,std::uint32_t request_generation,
    std::uint32_t mounted_generation,bool request_owned,bool destination_unowned) {
    if (!request_owned || !destination_unowned || !motor.virtual_motor_on
        || request_generation==0 || request_generation!=mounted_generation
        || motor.request!=0x80000 || motor.next_call!=0x662ca
        || motor.return_address!=0x662d0 || motor.destination!=0x41000
        || motor.length!=0x24200 || motor.disk_offset!=0x6e000
        || copied.size()!=0x3ce || stage.size()!=0x24200
        || to_hex(sha256(copied.subspan(0x1a8,0x3c)))!=
            "98b067228f948e2e9428fd7ff775126e5dc27b0c42227f30482dfb8d18510d3a"
        || to_hex(sha256(copied.subspan(0x1e4,0x28)))!=
            "a808b42e632f1e46f350907a64963aa6e1934c5ca79b1f5f0d55e889028621be"
        || to_hex(sha256(stage))!=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c")
        return std::nullopt;
    MillenniumAmigaBootReadPlan plan;
    plan.request=motor.request;
    plan.disk_generation=request_generation;
    plan.next_call=0x6614c;
    plan.command=0x8002;
    std::uint32_t offset=0;
    for (auto& chunk:plan.chunks) {
        const auto remaining=motor.length-offset;
        const auto length=remaining<0x1600 ? remaining : 0x1600U;
        chunk={motor.destination+offset,motor.disk_offset+offset,length};
        offset+=length;
    }
    if (offset!=motor.length) return std::nullopt;
    return plan;
}

} // namespace eon

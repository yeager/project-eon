#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_boot_stage_entry.hpp"

#include <array>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaBootStageSnapshot {
    std::array<std::uint32_t,16> values{};
    std::array<bool,16> known{};
    std::uint32_t destination=0, stack_save=0, next_instruction=0, a6=0;
};

// Model the local MOVEM and restore of the saved A6. Registers not defined
// by the boot caller remain unknown, including the temporary A6 stack save.
[[nodiscard]] inline std::optional<MillenniumAmigaBootStageSnapshot>
millennium_amiga_boot_stage_snapshot(std::span<const std::uint8_t> stage,
    const MillenniumAmigaBootStageEntry& entry,bool owned_return_slot) {
    if (!owned_return_slot || stage.size()!=0x24200 || entry.instruction!=0x410bc
        || entry.a1!=0x80000 || entry.a3!=0x41000 || entry.sp!=0x7ff7c
        || to_hex(sha256(stage.subspan(0xbc,0x24)))!=
            "88e1ae0372d5e2a152b97058b23d1538f4877f7814c63935cd3af61c03a1e4ba")
        return std::nullopt;
    MillenniumAmigaBootStageSnapshot result;
    result.destination=0x4104a;
    result.stack_save=0x7ff78;
    result.next_instruction=0x410ce;
    result.a6=0x4108a;
    // D0 was cleared at $662d0. A1, A3 and A7 are established by the
    // caller. A6 is recovered from the temporary stack save after MOVEM.
    result.known[0]=true;
    result.known[9]=true; result.values[9]=entry.a1;
    result.known[11]=true; result.values[11]=entry.a3;
    result.known[15]=true; result.values[15]=result.stack_save;
    return result;
}

} // namespace eon

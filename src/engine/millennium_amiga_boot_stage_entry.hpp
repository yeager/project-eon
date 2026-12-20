#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_boot_stack.hpp"

#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaBootStageEntry {
    std::uint32_t instruction=0, a1=0, a3=0, sp=0;
};

// BRA does not consume unobserved registers. The following MOVE.L A6
// pushes an unknown value, so stop before the caller's save sequence.
[[nodiscard]] inline std::optional<MillenniumAmigaBootStageEntry>
millennium_amiga_boot_stage_entry(std::span<const std::uint8_t> stage,
    const MillenniumAmigaBootStackTransfer& transfer,bool owned_code,
    bool owned_return_slot) {
    if (!owned_code || !owned_return_slot || stage.size()!=0x24200
        || transfer.target!=0x41000 || transfer.request!=0x80000
        || transfer.return_address!=0x662e6 || transfer.return_slot!=0x7ff7c
        || transfer.initial_sp!=0x7ff80
        || to_hex(sha256(stage.first(4)))!=
            "bb441e994bbebc81050f637fb595e7e9f5bf59508a8c6574eebe0aca5b6de70f"
        || to_hex(sha256(stage.subspan(0xbc,0x24)))!=
            "88e1ae0372d5e2a152b97058b23d1538f4877f7814c63935cd3af61c03a1e4ba")
        return std::nullopt;
    return MillenniumAmigaBootStageEntry{0x410bc,transfer.request,transfer.target,
        transfer.return_slot};
}

} // namespace eon

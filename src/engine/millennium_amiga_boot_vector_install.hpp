#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_boot_stage_snapshot.hpp"

#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaBootVectorInstall {
    std::uint32_t vector_address=0, installed_vector=0, stack_slot=0;
    std::uint32_t illegal_instruction=0, handler=0;
    // The old vector is retained in D0 by the source, if it was owned.
    std::optional<std::uint32_t> old_vector;
};

// The old vector is copied without being dereferenced. An unknown value
// remains unknown. Exception delivery after ILLEGAL is a separate boundary.
[[nodiscard]] inline std::optional<MillenniumAmigaBootVectorInstall>
millennium_amiga_boot_vector_install(std::span<const std::uint8_t> stage,
    const MillenniumAmigaBootStageSnapshot& snapshot,
    std::optional<std::uint32_t> old_vector,bool owned_stack_slot) {
    if (!owned_stack_slot || stage.size()!=0x24200
        || snapshot.destination!=0x4104a || snapshot.stack_save!=0x7ff78
        || snapshot.next_instruction!=0x410ce || snapshot.a6!=0x4108a
        || !snapshot.known[0] || snapshot.values[0]!=0
        || !snapshot.known[9] || snapshot.values[9]!=0x80000
        || !snapshot.known[11] || snapshot.values[11]!=0x41000
        || !snapshot.known[15] || snapshot.values[15]!=0x7ff78
        || to_hex(sha256(stage.subspan(0xce,0x12)))!=
            "d86f7e8fa62ff40aac46018746acf4305022a2513025396db9080b7e8ba14767")
        return std::nullopt;
    return MillenniumAmigaBootVectorInstall{0x10,0x410e0,0x7ff78,0x410de,0x410e0,old_vector};
}

} // namespace eon

#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_boot_vector_install.hpp"

#include <array>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaBootIllegalHandler {
    std::uint32_t frame=0, saved_pc=0, snapshot=0, next_vector=0;
    std::uint32_t next_illegal=0;
    std::optional<std::uint32_t> restored_vector;
    std::array<std::optional<std::uint32_t>,8> data{};
};

// Eon owns the virtual supervisor stack position. The original SR and
// unrelated vector words remain unknown. No historical exception is claimed.
[[nodiscard]] inline std::optional<MillenniumAmigaBootIllegalHandler>
millennium_amiga_boot_illegal_handler(std::span<const std::uint8_t> stage,
    const MillenniumAmigaBootVectorInstall& install,
    const std::array<std::optional<std::uint32_t>,8>& vector_words,
    std::uint32_t supervisor_sp,bool frame_unowned) {
    if (stage.size()!=0x24200 || !frame_unowned || supervisor_sp!=0x7ff78
        || install.vector_address!=0x10 || install.installed_vector!=0x410e0
        || install.stack_slot!=0x7ff78 || install.illegal_instruction!=0x410de
        || install.handler!=0x410e0
        || to_hex(sha256(stage.subspan(0xe0,0x20)))!=
            "ce30140babdaa80f023367e0a85a1297e5ef8bfe85d2a4db8efe9daa7bacf44c")
        return std::nullopt;
    // MOVEM reads $08..$27 after the old vector has been restored.
    // A caller may not supply a conflicting value for vector $10.
    auto data=vector_words;
    if (data[2] && data[2]!=install.old_vector) return std::nullopt;
    data[2]=install.old_vector;
    return MillenniumAmigaBootIllegalHandler{supervisor_sp-6,0x410de,0x4108a,
        0x41172,0x410fc,install.old_vector,data};
}

} // namespace eon

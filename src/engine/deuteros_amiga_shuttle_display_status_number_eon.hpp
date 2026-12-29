#pragma once

#include "engine/deuteros_amiga_shuttle_display_coordinate_eon.hpp"

namespace eon {

// $40602 loads the word at $22d34 and calls the three-position
// $1fe7a formatter. Stop before the subsequent input gate.
[[nodiscard]] inline std::optional<DeuterosShuttleDisplayCoordinateEon>
advance_deuteros_shuttle_display_status_number_eon(
    const DeuterosShuttleDisplayCoordinateEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    const std::string& identity) {
    using namespace deuteros_action_button_detail;
    const auto value=read(memory,0x22d34,2);
    const auto start=static_cast<std::uint64_t>(graphics.display_base);
    if (identity.empty() || !graphics.generation || graphics.display_byte_count!=0x7d00
        || start+0x7d00U>0x1000000U || previous.stop_before!=0x40602
        || (previous.cursor_after!=start+0x2a3U && previous.cursor_after!=start+0x2a4U)
        || !value || *value>999 || read(memory,0x1f168,4)!=graphics.display_base
        || read(memory,0x1f974,4)!=previous.cursor_after || read(memory,0x1fe54,1)!=0
        || read(memory,0x1f98c,1)!=0 || read(memory,0x1f98e,1)!=0
        || read(memory,0x1f99c,4)!=0x1f46e || read(memory,0x1f9a0,4)!=1
        || read(memory,0x1f96c,4)!=0x1f964 || read(memory,0x1f970,4)!=0x1f8ec
        || !matches(memory,0x40602,0xc,"367bcb7ecec24b37bb84e689020b0c7e616bcf24596acde2bae8767b2e717998")
        || !matches(memory,0x1fe7a,0x64,"e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57")
        || !matches(memory,0x1fbe6,8,"bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory,0x1fc22,0xe8,"462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory,0x1f46e,0x2f8,"78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return std::nullopt;
    return deuteros_shuttle_coordinate_detail::render(previous.cursor_after,*value,0x4060e,memory,identity,3);
}

} // namespace eon

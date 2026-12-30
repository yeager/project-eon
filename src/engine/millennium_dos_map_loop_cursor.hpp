#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "data/sha256.hpp"

namespace eon {

// $d409 calls $76f0 using the eight-byte rectangle selected by the
// console scan code. $d40c returns to the main input loop after INT 33h/4.
[[nodiscard]] inline MillenniumDosCursorResult
finish_millennium_dos_function_key_cursor(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosCursorResult out;
    out.error = "Function-key cursor requires the owned console dispatch and rectangle";
    if (prior.next_instruction != 0xd40c || prior.next_target != 0x76f0
        || prior.ax < 0x3b || prior.ax > 0x44 || prior.si != 0x2fbfU + (prior.ax - 0x3bU) * 8U
        || memory.read_dos_owned_byte(prior.game_segment, 0xda3a) != 0
        || game.size() != 54391) return out;
    for (unsigned i = 0; i < 2; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0xd40cU + i))
            != game[0xd30cU + i]) return out;
    for (unsigned i = 0; i < 8; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(prior.si + i))
            != game[prior.si - 0x100U + i]) return out;
    return draw_millennium_dos_status_cursor(game, prior, memory, vga, mouse);
}

// $76ec calls $0bdf. The existing cursor service owns the saved pixels,
// mode-specific rendering and $07d8 visibility state. Its RET reaches
// $76ef, whose caller is resolved separately by return_status_action.
[[nodiscard]] inline MillenniumDosCursorResult
finish_millennium_dos_map_loop_cursor(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosCursorResult out;
    out.error = "Map cursor requires owned $76ec and $0bdf";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.map_function_nine == prior.map_function_ten
        || prior.status_update_dispatch || prior.next_instruction != 0x76ec || prior.next_target != 0x0bdf
        || prior.remaining || prior.stream_call_depth || vga.generation != prior.generation
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    // The cursor service validates the actual instructions, video state
    // and saved pixels, and emits the mode-specific writes.
    auto caller = prior;
    caller.status_video_segment = 0xa000;
    return draw_millennium_dos_status_cursor(game, caller, memory, vga, mouse);
}

// $76ef returns to the saved $d3d5 dispatch. The dispatch helper checks
// the original index, caller and map flags before entering $d3d8.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_map_loop_return(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map loop return requires the owned function-key caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.map_function_nine == prior.map_function_ten
        || prior.status_update_dispatch || prior.next_instruction != 0x76ef || prior.next_target
        || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0xd3d5U, 6U},
             {prior.map_function_nine ? 0x7339U : 0x7384U, 0x48U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    return return_millennium_dos_status_action(game, prior, memory);
}

} // namespace eon

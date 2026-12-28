#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_research_list.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"

namespace eon {

// $9dcb calls $4c89 with the selected mode. This prepares its actual
// colour and mouse bounds and leaves the $5b1f graphics call outstanding.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_research_list(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> text_driver,
    std::uint16_t text_segment) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research list entry requires the owned base action, text driver and mode-one table";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.next_instruction != 0x76e8 || prior.next_target != 0x9dcb
        || prior.cx != 0x9dcb || prior.status_action_video || !text_segment
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || !((text_driver.size() == 2040 && to_hex(sha256(text_driver))
                == "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20")
            || (text_driver.size() == 1024 && to_hex(sha256(text_driver))
                == "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"))) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9dcbU, 10U}, {0x4c89U, 0x48U},
             {0x4e4fU, 0x27U}, {0x0b1bU, 0x1fU}, {0x06cfU, 0x0cU}, {0x498eU, 12U},
             {0x55b0U + 6U * 0x68U, 6U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const bool mcga=text_driver.size()==1024;
    if (byte(0xda05) != (mcga ? 1 : 4) || byte(0xda13) != 1 || byte(0x07d8) != 0 || word(0x75aa) != 0x9dcb
        || memory.read_dos_owned_byte(0, 0x024c) != 0 || memory.read_dos_owned_byte(0, 0x024d) != 0
        || memory.read_dos_owned_byte(0, 0x024e) != static_cast<std::uint8_t>(text_segment)
        || memory.read_dos_owned_byte(0, 0x024f) != static_cast<std::uint8_t>(text_segment >> 8U))
        return out;
    constexpr std::array<std::uint16_t, 6> rectangle{52, 48, 65, 128, 0, 104};
    for (unsigned i = 0; i < rectangle.size(); ++i)
        if (word(static_cast<std::uint16_t>(0x498eU + 2U * i)) != rectangle[i]) return out;
    const auto max_graphics = word(0x105c);
    if (!max_graphics || *max_graphics < 0x68) return out;
    try {
        MillenniumDosInt93TextSession session(text_driver, mcga ? MillenniumDosTextDriverKind::vga : MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text_driver)), text_segment, text_segment, 0});
        const auto handler = session.profile().handler_offsets[5];
        for (unsigned i = 0; i < 17 && handler + i < text_driver.size(); ++i)
            if (memory.read_dos_owned_byte(text_segment, static_cast<std::uint16_t>(handler + i))
                != text_driver[handler + i]) return out;
        const auto color = session.observe_call({1, text_segment, handler, 5, 0, 0, 0});
        out.effects = {"millennium-research-list-entry-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x011f},
            MemoryTransferElementWidth::byte, 0);
        for (const auto& write : color.writes)
            put({NativeRuntimeAddressSpace::dos_segmented, write.segment, write.offset},
                write.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                write.value);
        // $4e4f invokes mouse functions 7 and 8. Its horizontal limits
        // are doubled, and the final coordinates include the source margins.
        for (const auto& [at, value] : {std::pair{0x07e2U, 96U}, {0x07e4U, 344U},
                 {0x07e6U, 52U}, {0x07e8U, 111U}})
            put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
                MemoryTransferElementWidth::word, static_cast<std::uint16_t>(value));
    } catch (const std::exception&) { out.effects = {}; return out; }
    out.checkpoint = prior;
    out.checkpoint.map_navigation = true;
    out.checkpoint.map_research_list = true;
    out.checkpoint.ax = 0x68;
    out.checkpoint.next_instruction = 0x4cb6;
    out.checkpoint.next_target = 0x5b1f;
    out.checkpoint.remaining = 1;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_research_list_background(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research list background return is detached";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_research_list || prior.next_instruction != 0x4cb6
        || prior.next_target != 0x5b1f || prior.ax != 0x68 || returned.generation != prior.generation
        || returned.game_segment != prior.game_segment || !returned.eon_owned || returned.original_execution_observed
        || (!returned.value_changed && returned.next_instruction != 0x5b94)
        || (returned.value_changed && (returned.next_instruction != 0xd52c || !video
            || !video->eon_owned || video->original_interrupt_observed || video->driver_boundary
            || video->generation != prior.generation || video->game_segment != prior.game_segment
            || video->returned_ax != 0x34 || video->next_address != 0xd52b))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 0x13; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x5b82U + i))
            != game[0x5a82U + i]) return out;
    const auto prefix = prepare_millennium_dos_research_list(game, memory, prior.game_segment, 0x9dd5, 0x4c89);
    if (!prefix.accepted) { out.error = prefix.error; return out; }
    out.checkpoint = prior;
    out.checkpoint.f4_draw = prefix.cursor;
    out.checkpoint.next_instruction = 0x067b; out.checkpoint.next_target = 0x05f7;
    out.checkpoint.helper_segment = prior.game_segment; out.checkpoint.helper_offset = 0x7c12;
    out.checkpoint.remaining = 1;
    out.effects = prefix.effects;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_status_callsite_return.hpp"
#include "engine/millennium_dos_resource_toggle.hpp"
#include "engine/millennium_dos_map_input_alias.hpp"
#include "engine/millennium_dos_completed_draw_live.hpp"
#include "engine/millennium_dos_research_secondary_list.hpp"
#include "engine/millennium_dos_f9_busy_bulletin.hpp"
#include "engine/millennium_dos_f9_cursor_position.hpp"
#include "engine/millennium_dos_research_list.hpp"
#include "engine/millennium_dos_sibm_sample_playback.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_setup_eon.hpp"
#include "engine/millennium_dos_mcga_timed_status_background.hpp"
#include "engine/millennium_dos_status_animation_step_eon.hpp"
#include "engine/millennium_dos_shared_helper_session.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_13_interrupt_session.hpp"
#include "engine/millennium_dos_video_function_13_session.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"
#include "data/millennium_dos_video_driver.hpp"

#include "data/sha256.hpp"

#include <array>
#include <algorithm>
#include <bit>
#include <map>
#include <tuple>

namespace eon {

static void finish_status_sprite_pass(MillenniumDosPostGxSequenceCheckpoint& next);

namespace {
MillenniumDosPostGxSequenceResult begin_status_panel_stream(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::uint16_t ax, const std::uint8_t phase) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status panel stream requires its owned helper table";
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = memory.read_dos_owned_byte(segment, offset);
        const auto hi = memory.read_dos_owned_byte(segment, offset + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto segment = word(sequence.game_segment, 0x0116);
    if (!segment || !*segment || ax > 0x7fffU) return result;
    for (unsigned i = 0; i < 28; ++i)
        if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x0666U + i))
            != game[0x566U + i]) return result;
    const auto offset = word(*segment, static_cast<std::uint16_t>(ax * 2U));
    if (!offset || !memory.read_dos_owned_byte(*segment, *offset)) return result;
    result.effects = {"millennium-status-panel-stream-" + std::to_string(sequence.generation)
        + "-" + std::to_string(phase) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05c8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    result.checkpoint = sequence;
    auto& next = result.checkpoint;
    next.status_panel_init_phase = phase;
    next.remaining = 1;
    next.ax = ax;
    next.helper_segment = *segment;
    next.helper_offset = *offset;
    next.next_instruction = 0x067b;
    next.next_target = 0x05f7;
    result.accepted = true;
    result.error.clear();
    return result;
}
} // namespace

MillenniumDosPostGxSequenceResult begin_millennium_dos_status_panel_initialization(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status panel initialization requires the owned first panel return";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x7750
        || sequence.next_target != 0x7d60 || sequence.ax != 0x40
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (unsigned i = 0; i < 9; ++i)
        if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x7d60U + i))
            != game[0x7c60U + i]) return result;
    return begin_status_panel_stream(game, sequence, memory, 0xa0, 1);
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_status_panel_geometry(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status geometry requires the owned panel record";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || (sequence.next_instruction != 0x7d86
            && sequence.next_instruction != 0x7dab && sequence.next_instruction != 0x7dcd
            && sequence.next_instruction != 0x7df4 && sequence.next_instruction != 0x7e0a
            && sequence.next_instruction != 0x7e2c && sequence.next_instruction != 0x7e41)
        || sequence.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    if (sequence.next_instruction == 0x7e2c || sequence.next_instruction == 0x7e41) {
        const auto start = sequence.next_instruction;
        const auto end = start == 0x7e2c ? 0x7e3eU : 0x7e42U;
        for (unsigned i = start; i < end; ++i)
            if (byte(static_cast<std::uint16_t>(i)) != game[i - 0x100U]) return result;
        result.checkpoint = sequence;
        if (start == 0x7e41) {
            result.checkpoint.next_instruction = 0x7753;
            result.checkpoint.next_target = 0;
        } else {
            const auto lo = byte(0xda20), hi = byte(0xda21);
            if (!lo || !hi) return result;
            const auto record = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            if (record > 0xffc5U) return result;
            const auto value = byte(static_cast<std::uint16_t>(record + 0x3aU));
            if (!value) return result;
            result.checkpoint.ax = 5;
            result.checkpoint.status_panel_init_bx = record + 0x34U;
            result.checkpoint.status_panel_init_level = *value >= 100U ? 2 : 1;
            result.checkpoint.next_instruction = 0x7e3e;
            result.checkpoint.next_target = 0x5ac4;
        }
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (sequence.next_instruction == 0x7df4 || sequence.next_instruction == 0x7e0a) {
        const auto start = sequence.next_instruction;
        const auto end = start == 0x7df4 ? 0x7e0aU : 0x7e13U;
        for (unsigned i = start; i < end; ++i)
            if (byte(static_cast<std::uint16_t>(i)) != game[i - 0x100U]) return result;
        result.checkpoint = sequence;
        if (start == 0x7df4) {
            const auto lo = byte(0xda20), hi = byte(0xda21);
            if (!lo || !hi) return result;
            const auto record = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            if (record > 0xffd4U) return result;
            const auto value = byte(record + 0x2bU);
            if (!value) return result;
            result.checkpoint.ax = 1;
            result.checkpoint.status_panel_init_bx = record + 0x24U;
            result.checkpoint.status_panel_init_level = *value ? 2 : 0;
            result.checkpoint.next_instruction = 0x7e07;
            result.checkpoint.next_target = 0x5ac4;
        } else {
            const auto index = byte(0xda1f);
            if (!index) return result;
            if (*index) {
                result.checkpoint.next_instruction = 0x7753;
            } else {
                for (unsigned i = 0x7e13U; i < 0x7e29U; ++i)
                    if (byte(static_cast<std::uint16_t>(i)) != game[i - 0x100U]) return result;
                const auto lo = byte(0xda20), hi = byte(0xda21);
                if (!lo || !hi) return result;
                const auto record = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
                if (record > 0xffc5U) return result;
                const auto value = byte(static_cast<std::uint16_t>(record + 0x33U));
                if (!value) return result;
                result.checkpoint.ax = 4;
                result.checkpoint.status_panel_init_bx = record + 0x2cU;
                result.checkpoint.status_panel_init_level = *value && *value < 100U ? 1 : 2;
                result.checkpoint.next_instruction = 0x7e29;
                result.checkpoint.next_target = 0x5ac4;
            }
        }
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (sequence.next_instruction == 0x7dab || sequence.next_instruction == 0x7dcd) {
        const auto start = sequence.next_instruction;
        const auto size = start == 0x7dab ? 0x22U : 0x27U;
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
        const auto lo = byte(0xda20), hi = byte(0xda21);
        if (!lo || !hi) return result;
        const auto record = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        if (record > 0xffdcU) return result;
        const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
            const auto a = byte(offset), b = byte(static_cast<std::uint16_t>(offset + 1U));
            if (!a || !b) return std::nullopt;
            return static_cast<std::uint16_t>(*a | (static_cast<unsigned>(*b) << 8U));
        };
        unsigned level = 0;
        if (start == 0x7dab) {
            const auto width = word(record + 0x12U), height = word(record + 0x14U);
            if (!width || !height) return result;
            level = *height < (*width >> 1U) ? 2U : *height < (*width >> 2U) ? 1U : 0U;
        } else {
            const auto kind = byte(record + 0x1aU);
            if (!kind) return result;
            if (*kind != 1) {
                const auto a = word(record + 0x20U), b = word(record + 0x22U);
                if (!a || !b) return result;
                level = static_cast<std::uint16_t>(*a + *b) ? 2U : 1U;
            }
        }
        result.checkpoint = sequence;
        result.checkpoint.ax = start == 0x7dab ? 2 : 3;
        result.checkpoint.status_panel_init_bx = static_cast<std::uint16_t>(
            record + (start == 0x7dab ? 0x12U : 0x1aU));
        result.checkpoint.status_panel_init_level = static_cast<std::uint8_t>(level);
        result.checkpoint.next_instruction = start == 0x7dab ? 0x7dca : 0x7df1;
        result.checkpoint.next_target = 0x5ac4;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    for (unsigned i = 0; i < 0x22U; ++i)
        if (byte(static_cast<std::uint16_t>(0x7d86U + i)) != game[0x7c86U + i]) return result;
    const auto lo = byte(0xda20), hi = byte(0xda21);
    if (!lo || !hi) return result;
    const auto record = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    if (record > 0xffdbU) return result;
    const auto flag = byte(static_cast<std::uint16_t>(record + 0x24U));
    if (!flag) return result;
    result.checkpoint = sequence;
    if (*flag) {
        result.checkpoint.next_instruction = 0x7753;
    } else {
        const auto width_lo = byte(static_cast<std::uint16_t>(record + 0x10U));
        const auto width_hi = byte(static_cast<std::uint16_t>(record + 0x11U));
        if (!width_lo || !width_hi) return result;
        const auto width = static_cast<unsigned>(*width_lo) | (static_cast<unsigned>(*width_hi) << 8U);
        result.checkpoint.status_panel_init_bx = static_cast<std::uint16_t>(record + 8U);
        result.checkpoint.ax = 0;
        result.checkpoint.status_panel_init_level = width >= 50U ? 2 : width >= 20U ? 1 : 0;
        result.checkpoint.next_instruction = 0x7da8;
        result.checkpoint.next_target = 0x5ac4;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult finish_millennium_dos_first_status_panel(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint& video, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status panel table return requires owned video and descriptor state";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x774d
        || sequence.next_target != 0x5b1f || (sequence.ax != 1 && sequence.ax != 0x6d)
        || video.generation != sequence.generation || video.game_segment != sequence.game_segment
        || !video.driver_segment || !video.eon_owned || video.original_interrupt_observed
        || (video.returned_ax != 0x34 && video.returned_ax != 0x100) || video.next_address != 0xd52b
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        ) return result;
    const bool mcga=driver.size()==4366 && to_hex(sha256(driver))
        =="bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228";
    if (mcga ? video.returned_ax!=0x100
        : video.returned_ax!=0x34 || driver.size()!=4632 || to_hex(sha256(driver))
            !="ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return result;
    const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(segment, offset), hi = read(segment, static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = sequence.game_segment;
    for (const auto& [start, size] : {std::pair{0xd539U, 0x37U}, {0xd535U, 4U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < size; ++i)
            if (read(cs, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    if (word(0, 0x244) != 0 || word(0, 0x246) != video.driver_segment
        || (mcga ? word(video.driver_segment, 0x66) != 0xb67
            : word(video.driver_segment, 0x60) != 0x234 || read(video.driver_segment, 0x234) != 0xc3)
        || word(cs, 0x4109) != 3 || word(cs, 0x55ac) != 3) return result;
    const auto a = word(cs, 0xd50b), b = word(cs, 0xd50d), c = word(cs, 0xd50f);
    if (!a || !b || !c || *b > 0x5500U) return result;
    const auto destination = static_cast<std::uint16_t>(*b * 3U + 0x14eU);
    result.effects = {"millennium-first-status-table-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [offset, value] : {std::pair{0xd4f1U, cs},
             {0xd4efU, destination}, {0xd4f3U, *a}, {0xd4f5U, *b}, {0xd4f7U, *c}})
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    // Function $20 selects the same RET handler as the preceding calls.
    result.checkpoint = sequence;
    result.checkpoint.ax = 0x40;
    result.checkpoint.next_instruction = 0x7750;
    result.checkpoint.next_target = 0x7d60;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult finish_millennium_dos_status_panel_caller(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status panel caller requires an owned record";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x7753
        || sequence.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    for (unsigned i = 0; i < 0x32; ++i)
        if (byte(static_cast<std::uint16_t>(0x7753U + i)) != game[0x7653U + i]) return result;
    const auto lo = byte(0xda20), hi = byte(0xda21);
    if (!lo || !hi) return result;
    const auto record = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    if (record > 0xffdbU) return result;
    const auto flag = byte(record + 0x24U);
    const auto selector = byte(record + 2U);
    if (!flag || !selector) return result;
    result.effects = {"millennium-panel-caller-return-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [offset, value] : {std::pair{0xda09U, 0U}, {0xda39U, unsigned(*selector)},
             {*flag ? 0x75a8U : 0xda13U, 0U}})
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = *flag ? 0x7771 : 0x777f;
    result.checkpoint.next_target = *flag ? 0x4d36 : 0x0b0c;
    if (*flag) result.checkpoint.ax = 0x1f;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_first_status_panel(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "First status panel requires the owned function-key caller";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || !((sequence.next_instruction == 0x6f9f && sequence.next_target == 0x771d)
            || (sequence.next_instruction == 0x7728 && !sequence.next_target))
        || sequence.status_action_video
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (const auto& [start, size] : {std::pair{0x6f9aU, 0x10U}, {0x771dU, 0x33U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    // The first handler clears the panel selector and chooses the
    // $300f stream. The later drawing call consumes AX=1.
    const auto selector = memory.read_dos_owned_byte(sequence.game_segment, 0xda1f);
    if (sequence.next_instruction == 0x7728 && !selector) return result;
    const bool alternate = sequence.next_instruction == 0x7728 && *selector != 0;
    result.effects = {"millennium-first-status-panel-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [offset, width, value] : {
             std::tuple{0xda1fU, MemoryTransferElementWidth::byte, 0U},
             {0xda20U, MemoryTransferElementWidth::word, 0x12ccU},
             {0x75a8U, MemoryTransferElementWidth::byte, alternate ? 5U : 7U},
             {0x75a6U, MemoryTransferElementWidth::word, alternate ? 0x3047U : 0x300fU}})
        if (sequence.next_instruction != 0x7728 || offset == 0x75a8U || offset == 0x75a6U)
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
            width, NativeRuntimeByteOrder::little_endian, value});
    result.checkpoint = sequence;
    result.checkpoint.ax = alternate ? 0x6d : 1;
    result.checkpoint.next_instruction = 0x774d;
    result.checkpoint.next_target = 0x5b1f;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_status_action_video(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status action requires the owned first function-key handler";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x76e8
        || sequence.next_target != 0x6f9a || sequence.cx != 0x6f9a
        || sequence.status_action_video || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (const auto& [start, size] : {std::pair{0x6f9aU, 0x10U}, {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    const auto enabled = memory.read_dos_owned_byte(sequence.game_segment, 0x121);
    const bool saved_energy = memory.read_dos_owned_byte(sequence.game_segment, 0xd0c7) == 4
        && memory.read_dos_owned_byte(sequence.game_segment, 0xd0c8) == 1;
    if (saved_energy && memory.read_dos_owned_byte(sequence.game_segment, 0x122).value_or(0) >= 3
        && enabled && *enabled) {
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0x76e5;
        result.checkpoint.next_target = 0xd104;
        result.checkpoint.status_action_return = true;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    const bool saved_research = memory.read_dos_owned_byte(sequence.game_segment, 0xd0c7) == 10
        && memory.read_dos_owned_byte(sequence.game_segment, 0xd0c8) == 1
        && memory.read_dos_owned_byte(sequence.game_segment, 0x122).value_or(3) < 3;
    if (!enabled || *enabled || (!saved_research
        && (memory.read_dos_owned_byte(sequence.game_segment, 0xd0c7) != 0
        || memory.read_dos_owned_byte(sequence.game_segment, 0xd0c8) != 0))) return result;
    result.checkpoint = sequence;
    result.checkpoint.status_action_video = true;
    result.checkpoint.status_action_return = true;
    result.checkpoint.ax = 0x13;
    result.checkpoint.next_instruction = 0x0129;
    result.checkpoint.next_target = 0x91;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult return_millennium_dos_status_sound_request(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::span<const std::uint8_t> driver,
    const std::uint16_t driver_segment, const MillenniumDosSibmSamplePlayback* completed_playback) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status sound request requires the owned SIBM inactive-entry path";
    if (!sequence.generation || !sequence.game_segment || !driver_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0xcf98
        || sequence.next_target != 0x95 || sequence.ax != (sequence.status_action_video ? 0x10 : 0x0e)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2871 || to_hex(sha256(driver))
            != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1") return result;
    const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    result.error = "Status sound request game code differs";
    for (const auto& [start, size] : {std::pair{0xcf8fU, 0x4eU}, {0xd0c9U, 0x5fU}, {0x76dfU, 10U}})
        for (unsigned i = 0; i < size; ++i)
            if (read(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    result.error = "Status sound request driver code differs";
    for (const auto& [start, size] : {std::pair{0U, 0x13U}, {0x3cU, 2U}, {0xacfU, 0x35U}})
        for (unsigned i = 0; i < size; ++i)
            if (read(driver_segment, static_cast<std::uint16_t>(start + i)) != driver[start + i])
                return result;
    result.error = "Status sound request has pending video state";
    // $d104(1) restores the previous selector after calling $d0c9.
    // Research leaves $0106 there. Below policy 3 it skips the second call.
    const auto policy = read(sequence.game_segment, 0x0122);
    const bool list_first = sequence.map_research_list && sequence.research_list_selection_phase == 3
        && policy && *policy >= 3 && read(sequence.game_segment, 0xd0c7) == 1
        && read(sequence.game_segment, 0xd0c8) == 0;
    const bool list_second = sequence.map_research_list && sequence.research_list_selection_phase == 4
        && policy && *policy >= 3 && read(sequence.game_segment, 0xd0c7) == 10
        && read(sequence.game_segment, 0xd0c8) == 1;
    const bool completed_selector = sequence.cx == 0x9d19 && policy && *policy < 3
        && read(sequence.game_segment, 0xd0c7) == 6 && read(sequence.game_segment, 0xd0c8) == 1;
    const bool resource_selector = (sequence.cx == 0x8233 || sequence.cx == 0x833c)
        && read(sequence.game_segment, 0xd0c7) == 9 && read(sequence.game_segment, 0xd0c8) == 1;
    const bool base_selector = (sequence.cx == 0x6f9a || sequence.cx == 0x8180)
        && read(sequence.game_segment, 0xd0c7) == 4
        && read(sequence.game_segment, 0xd0c8) == 1 && policy && *policy >= 3;
    // $7f85 calls $d0c9 with AX=0. That call leaves the previous
    // $0106 selector intact. The retrace's function $10 returns at $0b33
    // without consulting the selector or playing a voice.
    const bool reset_research_analysis = read(sequence.game_segment, 0xd0c7) == 10
        && read(sequence.game_segment, 0xda3a) == 0 && read(sequence.game_segment, 0xda30) == 0
        && read(sequence.game_segment, 0xda1f) == 0 && read(sequence.game_segment, 0xda20) == 0xcc
        && read(sequence.game_segment, 0xda21) == 0x12;
    const bool target_choice_selector = (sequence.cx == 0xb886 || sequence.cx == 0xb88a)
        && read(sequence.game_segment, 0x0121) == 0 && policy && *policy == 1
        && read(sequence.game_segment, 0xd0c7) == 2 && read(sequence.game_segment, 0xd0c8) == 0
        && read(sequence.game_segment, 0x75aa) == (sequence.cx & 0xffU)
        && read(sequence.game_segment, 0x75ab) == 0xb8
        && read(sequence.game_segment, 0xda13) == 0 && read(sequence.game_segment, 0xda1e) == 0
        && read(sequence.game_segment, 0x75ac) == 0x6e
        && read(sequence.game_segment, 0x75ad) == 0xb8;
    const bool target_map_selector = (sequence.cx == 0x7f75 || (sequence.cx == 0x7384
            && read(sequence.game_segment, 0x75aa) == 0x84
            && read(sequence.game_segment, 0x75ab) == 0x73))
        && read(sequence.game_segment, 0x0121) == 0 && policy && *policy == 1
        && read(sequence.game_segment, 0xd0c7) == 2 && read(sequence.game_segment, 0xd0c8) == 0;
    const bool reset_video_selector = sequence.status_action_video && sequence.cx == 0x7f75
        && read(sequence.game_segment, 0x0121) == 0 && policy && *policy >= 3
        && read(sequence.game_segment, 0xd0c8) == 1
        && ((read(sequence.game_segment, 0xd0c7) == 6 && read(sequence.game_segment, 0x75aa) == 0x19
                && read(sequence.game_segment, 0x75ab) == 0x9d) || reset_research_analysis);
    // $d104(1) retains $010a from $7f64. With policy below three,
    // $d110 skips the second call after the video and sound return.
    const bool research_return_selector = (sequence.cx == 0x7f75
        || (!sequence.status_action_video && (sequence.cx == 0x6f9a || sequence.cx == 0x9dcb
            || sequence.cx == 0x7384)))
        && read(sequence.game_segment, 0x0121) == 0 && policy && *policy < 3
        && read(sequence.game_segment, 0xd0c7) == 10 && read(sequence.game_segment, 0xd0c8) == 1;
    const bool research_reentry = sequence.status_action_video && sequence.cx == 0x6f9a
        && read(sequence.game_segment, 0x0121) == 0 && policy && *policy < 3
        && read(sequence.game_segment, 0xd0c7) == 10 && read(sequence.game_segment, 0xd0c8) == 1;
    // $d104($0001) leaves the prior selector intact and skips the second
    // call below policy 3. The first call may reach SIBM when sound is enabled.
    const bool time_after_status = !sequence.status_action_video && sequence.cx == 0x7384
        && policy && *policy < 3 && read(sequence.game_segment, 0xd0c8) == 1
        && (read(sequence.game_segment, 0xd0c7) == 6 || read(sequence.game_segment, 0xd0c7) == 10)
        && read(sequence.game_segment, 0x75aa) == 0x84 && read(sequence.game_segment, 0x75ab) == 0x73;
    if (driver[0x3c] != 0xcf || driver[0x3d] != 0x0a
        || (!(read(sequence.game_segment, 0xd0c7) == 0 && read(sequence.game_segment, 0xd0c8) == 0)
            && !completed_selector && !reset_video_selector && !resource_selector && !base_selector
            && !research_return_selector && !research_reentry && !time_after_status && !list_first && !list_second
            && !target_choice_selector && !target_map_selector)
        || (completed_selector && sequence.status_action_video))
        return result;
    if (reset_video_selector || (research_return_selector && sequence.cx == 0x7f75))
        for (const auto& [start, count] : {std::pair{0x7f75U, 0x23U}, {0xd0c9U, 0x3bU}})
            for (unsigned i = 0; i < count; ++i)
                if (read(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                    != game[start - 0x100U + i]) return result;
    if (sequence.status_action_video) {
        if (driver[0x40] != 0x33 || driver[0x41] != 0x0b) return result;
        for (unsigned i = 0; i < 4; ++i)
            if (read(driver_segment, static_cast<std::uint16_t>(0xb33U + i)) != driver[0xb33U + i])
                return result;
        result.checkpoint = sequence;
        result.checkpoint.status_action_video = false;
        result.checkpoint.ax = 0;
        if (sequence.f4_cancel_phase == 1) {
            result.checkpoint.next_instruction = 0xbaba;
            result.checkpoint.next_target = 0x4bf7;
            result.accepted = true; result.error.clear(); return result;
        }
        if (sequence.cx == 0x7f75) {
            result.checkpoint.next_instruction = 0x7f85;
            result.checkpoint.next_target = 0x0bd7;
            result.accepted = true;
            result.error.clear();
            return result;
        }
        result.checkpoint.next_instruction = 0x6f9f;
        result.checkpoint.next_target = 0x771d;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (sequence.f4_cancel_phase == 1) {
        // The cancel's $d104(2) is independent of the selected map action.
    } else if (sequence.cx != 0x7f75) {
        result.error = "Status sound request action pointer differs";
        const auto action_lo = read(sequence.game_segment, 0x75aa);
        const auto action_hi = read(sequence.game_segment, 0x75ab);
        if (!action_lo || !action_hi
            || (*action_lo | (static_cast<unsigned>(*action_hi) << 8U)) != sequence.cx) return result;
        if (sequence.cx == 0x7511 || sequence.cx == 0x7519 || sequence.cx == 0x7521)
            for (unsigned i = 0; i < 8; ++i)
                if (read(sequence.game_segment, static_cast<std::uint16_t>(sequence.cx + i))
                    != game[sequence.cx - 0x100U + i]) return result;
    } else {
        for (unsigned i = 0; i < 0x23U; ++i)
            if (read(sequence.game_segment, static_cast<std::uint16_t>(0x7f75U + i))
                != game[0x7e75U + i]) return result;
    }
    const auto enabled = read(driver_segment, 0xcd), initialized = read(driver_segment, 0x71);
    result.error = "Status sound request driver state is not owned";
    if (!enabled || !initialized) return result;
    // Function $10 dispatches through the SIBM table to $0b33. That
    // entry returns AX=0 without inspecting or playing a voice slot.
    // Only the $0e request below can require active sample playback.
    if (*enabled && *initialized && !sequence.status_action_video) {
        const auto lo = read(driver_segment, 0x72), hi = read(driver_segment, 0x73);
        const auto sl = read(driver_segment, 0x74), sh = read(driver_segment, 0x75);
        if (!lo || !hi || !sl || !sh) return result;
        const auto base = static_cast<unsigned>(*lo | (static_cast<unsigned>(*hi) << 8U));
        // The first $d0c9 receives AX=$0001, hence SIBM slot 0.
        const auto index = sequence.cx == 0x9d19 ? 0U : sequence.f4_cancel_phase == 1 ? 2U : 1U;
        if (base > 0xffffU - index) return result;
        const auto offset = static_cast<std::uint16_t>(base + index);
        const auto segment = static_cast<std::uint16_t>(*sl | (static_cast<unsigned>(*sh) << 8U));
        result.error = "Status sound request requires active playback";
        const auto active = read(segment, offset);
        if (!active || (*active && !(completed_playback && completed_playback->complete()
                && completed_playback->belongs_to(sequence.generation, driver_segment)
                && ((list_second && completed_playback->voice_index() == 10)
                    || (sequence.f4_cancel_phase == 1 && completed_playback->voice_index() == 2)
                    || (completed_playback->voice_index() == 1 && (sequence.cx == 0x7415 || sequence.cx == 0x74ab || sequence.cx == 0x7511 || sequence.cx == 0x7519 || sequence.cx == 0x7f75 || sequence.cx == 0x79fa || sequence.cx == 0x6f9a
                    || sequence.cx == 0x74c7 || sequence.cx == 0x74fc || sequence.cx == 0x7500 || sequence.cx == 0x7e42 || sequence.cx == 0x7fb0 || sequence.cx == 0x834e || sequence.cx == 0x843c
                    || sequence.cx == 0x8528 || sequence.cx == 0x85d4 || sequence.cx == 0x8cf9
                    || sequence.cx == 0x8180 || sequence.cx == 0x8233 || sequence.cx == 0x833c || sequence.cx == 0x9dcb
                    || sequence.cx == 0x6faa || sequence.cx == 0xb145 || sequence.cx == 0xb01b || sequence.cx == 0x71ca || sequence.cx == 0x72f9 || sequence.cx == 0x7521 || sequence.cx == 0x7597 || sequence.cx == 0x7306
                    || sequence.cx == 0x7339 || sequence.cx == 0x7384
                    || sequence.cx == 0xb886 || sequence.cx == 0xb88a)))
                && !sequence.status_action_video))) return result;
    }
    // The inactive SIBM entry returns without playback. $d110 restores
    // the saved zero word, so $d104 skips its second call.
    result.checkpoint = sequence;
    result.checkpoint.ax = 0;
    if (list_first) {
        result.effects = {"millennium-research-list-restore-selector-" + std::to_string(memory.revision()),
            true, {{1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xd0c7},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x010a}}};
        result.checkpoint.research_list_selection_phase = 4;
        result.checkpoint.ax = 0x13;
        result.checkpoint.next_instruction = 0x0129;
        result.checkpoint.next_target = 0x91;
        result.accepted = true; result.error.clear(); return result;
    }
    if (sequence.map_research_list && (sequence.research_list_selection_phase == 1 || list_second)) {
        // $d104(2) has returned with the saved word clear. $9ec8
        // clears the list mode before the caller resumes at $9edb.
        result.effects = {"millennium-research-selection-video-return-"
            + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda1e},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
        result.checkpoint.research_list_selection_phase = 2;
        result.checkpoint.next_instruction = 0x9edb;
        result.checkpoint.next_target = 0x9ebc;
        result.accepted = true; result.error.clear(); return result;
    }
    if (sequence.map_function_five) {
        result.checkpoint.ax = 0x15;
        result.checkpoint.next_instruction = 0xbe31;
        result.checkpoint.next_target = 0x4d2c;
        result.accepted = true; result.error.clear(); return result;
    }
    if (sequence.cx == 0x6f9a && base_selector) {
        result.checkpoint.next_instruction = 0x6f9f; result.checkpoint.next_target = 0x771d;
        result.accepted = true; result.error.clear(); return result;
    }
    result.checkpoint.next_instruction = sequence.f4_cancel_phase == 1 ? 0xbaba : 0x76e8;
    result.checkpoint.next_target = sequence.f4_cancel_phase == 1 ? 0x4bf7 : sequence.cx;
    if ((sequence.cx == 0x9d19 || sequence.cx == 0x7511 || sequence.cx == 0x7519)
        && sequence.f4_cancel_phase != 1)
        result.checkpoint.map_navigation = true;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_status_video_retrace(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::span<const std::uint8_t> driver,
    const std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status retrace requires the owned EGA driver and video request";
    if (!sequence.generation || !sequence.game_segment || !driver_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x0129
        || sequence.next_target != 0x91 || sequence.ax != 0x13
        || vga.generation != sequence.generation || !vga.function_zero_complete
        || vga.current_mode != 0x0e || vga.original_bios_observed
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    try {
        const auto profile = parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640);
        if (profile.function_thirteen_address != 0xd37) return result;
        const auto matches = [&](const std::uint16_t segment, const unsigned start,
                                 const unsigned size, const bool executable) {
            for (unsigned i = 0; i < size; ++i) {
                const auto expected = executable ? game[start - 0x100U + i] : driver[start + i];
                if (memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(start + i)) != expected)
                    return false;
            }
            return true;
        };
        if (!matches(sequence.game_segment, 0x0124, 13, true)
            || !matches(sequence.game_segment, 0xd0e0, 0x24, true)
            || !matches(sequence.game_segment, 0xcf8f, 0x4e, true)
            || !matches(driver_segment, 0, 0x13, false)
            || !matches(driver_segment, 0x46, 2, false)
            || !matches(driver_segment, 0xd37, 14, false)) return result;
        // Eon's virtual display advances through a clear and a set retrace
        // phase. The returned AL is discarded by POP AX at $d0e7.
        MillenniumDosVideoFunction13Session retrace(driver, MillenniumDosVideoDriverKind::ega640);
        const auto first = retrace.boundary();
        if (!first) return result;
        retrace.observe_status({1, first->instruction_address, first->port_address, 0});
        const auto second = retrace.boundary();
        if (!second) return result;
        retrace.observe_status({2, second->instruction_address, second->port_address, 8});
        if (!retrace.outcome()) return result;
        // $d0e7 restores AX=1, then $cfc7 selects the $0e request
        // through the separate INT 95h service.
        result.checkpoint = sequence;
        result.checkpoint.ax = sequence.status_action_video ? 0x10 : 0x0e;
        const bool map_function = sequence.map_function_ten || sequence.map_function_nine;
        result.checkpoint.next_instruction = map_function ? 0xd0fe : 0xcf98;
        result.checkpoint.next_target = map_function ? 0xcfd4 : 0x95;
        result.accepted = true;
        result.error.clear();
    } catch (const std::exception&) {
        return result;
    }
    return result;
}

MillenniumDosPostGxSequenceResult begin_millennium_dos_map_right_action(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Map right action requires its owned return and code";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x76e8
        || sequence.next_target != 0x7f75 || sequence.cx != 0x7f75
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (unsigned i = 0; i < 0x23U; ++i)
        if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x7f75U + i))
            != game[0x7e75U + i]) return result;
    result.effects = {"millennium-map-right-action-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda30},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0},
        {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xabc4},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    // The following CALL enters the sound service with AX cleared.
    result.checkpoint = sequence;
    // $7f75 was dispatched by the map's $76cf caller. Its final RET
    // resumes $76e9 even when the previous panel had already returned.
    result.checkpoint.map_navigation = true;
    result.checkpoint.ax = 0;
    result.checkpoint.next_instruction = 0x7f85;
    result.checkpoint.next_target = 0xd0c9;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_map_right_reset(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Map right reset requires the owned caller and helper";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x7f8b
        || sequence.next_target || sequence.cx != 0x7f75 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    for (const auto& [start, size] : {std::pair{0x7f8bU, 0x10U}, {0x75f3U, 0x0bU}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    auto stream = begin_status_panel_stream(game, sequence, memory, 0x2f, 4);
    if (!stream.accepted) return result;
    stream.effects.effects.push_back({stream.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x75ae},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    stream.effects.effects.push_back({stream.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x75a9},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    stream.effects.effects.push_back({stream.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x75aa},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0});
    return stream;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_map_right_sound(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Map right sound requires the owned call and driver wrapper";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x7f85
        || (sequence.next_target != 0xd0c9 && sequence.next_target != 0x0bd7)
        || sequence.cx != 0x7f75 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (const auto& [start, size] : {std::pair{0x7f82U, 9U}, {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    if (sequence.next_target == 0x0bd7) {
        if (memory.read_dos_owned_byte(sequence.game_segment, 0x07d8) != 0) return result;
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0x7f88;
        result.checkpoint.next_target = 0x0b0c;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    const auto enabled = memory.read_dos_owned_byte(sequence.game_segment, 0x0121);
    if (!enabled) return result;
    result.checkpoint = sequence;
    result.checkpoint.ax = *enabled ? 0 : 0x13;
    result.checkpoint.status_action_video = !*enabled;
    result.checkpoint.next_instruction = *enabled ? 0x7f85 : 0x0129;
    result.checkpoint.next_target = *enabled ? 0x0bd7 : 0x91;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_status_video_request(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status video request requires owned code and a hidden cursor";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x76e5
        || sequence.next_target != 0xd104 || !sequence.cx || sequence.status_video_segment != 0xa000
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto read = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    for (const auto& [start, size] : {std::pair{0x76dfU, 10U}, {0xd104U, 0x24U},
             {0xd0c9U, 0x3bU}, {0x0124U, 13U}}) {
        for (unsigned i = 0; i < size; ++i)
            if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return result;
    }
    const auto video_enabled = read(0x0121);
    const auto saved_lo = read(0xd0c7), saved_hi = read(0xd0c8);
    // The energy sound leaves $0104 in the selector. $d104 saves that
    // word, calls $d0c9 with AX=$0001, then restores it. With $0122
    // below three the second call is skipped. When $0121 is nonzero
    // the first call also returns immediately.
    const bool saved_energy = saved_lo == 4 && saved_hi == 1;
    const auto sound_policy = read(0x0122);
    // $d104 saves $0002 after the map target service. Its restored AH
    // is zero, so $d117 skips the second selector call for any policy.
    const bool target_map_return = sequence.map_navigation && saved_lo == 2 && saved_hi == 0
        && sound_policy && *sound_policy < 3 && video_enabled && !*video_enabled
        && (sequence.cx == 0x7f75 || sequence.cx == 0xb886 || sequence.cx == 0xb88a
            || (sequence.cx == 0x7384 && read(0x75aa) == 0x84 && read(0x75ab) == 0x73));
    const bool energy_skip = saved_energy && sound_policy && *sound_policy < 3
        && sequence.cx == 0x834e;
    const bool completed_skip = saved_lo == 6 && saved_hi == 1 && sound_policy
        && *sound_policy < 3 && sequence.cx == 0x9d19;
    const bool resource_toggle = saved_lo == 9 && saved_hi == 1 && sound_policy
        && (sequence.cx == 0x8233 || sequence.cx == 0x833c);
    const bool base_selector = saved_energy && sound_policy && *sound_policy >= 3
        && (sequence.cx == 0x6f9a || sequence.cx == 0x8180);
    // $7f64 leaves $010a in the sound selector. $d104 saves it, calls
    // $d0c9($0001), then restores it through $d0c9 when policy is >= 3.
    // The first call and any restore return immediately with video enabled.
    const bool research_return = saved_lo == 0x0a && saved_hi == 1
        && sound_policy && video_enabled && (*video_enabled || *sound_policy < 3)
        && (sequence.cx == 0x7f75 || ((sequence.cx == 0x6f9a || sequence.cx == 0x9dcb)
            && sound_policy && *sound_policy < 3));
    // $d104 is called before the selected $7384 handler as well. After
    // Research, $d0c7 can still hold $010a. With policy below three,
    // $d104 only calls $d0c9($0001), leaving that word unchanged.
    const bool time_after_research = sequence.cx == 0x7384 && (saved_lo == 0x0a || saved_lo == 6)
        && saved_hi == 1 && sound_policy && *sound_policy < 3 && video_enabled
        && read(0x75aa) == 0x84 && read(0x75ab) == 0x73;
    const bool target_choice = video_enabled && sound_policy
        && (sequence.cx == 0xb886 || sequence.cx == 0xb88a)
        && read(0x75ab) == 0xb8
        && read(0x75aa) == (sequence.cx & 0xffU)
        && read(0x75a9) == (sequence.cx == 0xb886 ? 0xda : 0xdb)
        && read(0xda13) == 0 && read(0xda1e) == 0
        && read(0x75ac) == 0x6e && read(0x75ad) == 0xb8 && read(0x75ae) == 3;
    if (sequence.cx == 0x9dcb && research_return
        && (read(0x75aa) != 0xcb || read(0x75ab) != 0x9d)) return result;
    if (sequence.cx == 0x9d19 && (read(0x75aa) != 0x19 || read(0x75ab) != 0x9d)) return result;
    if (read(0x0120) != 1 || !video_enabled || read(0x07d8) != 0
        || (!(saved_lo == 0 && saved_hi == 0) && !energy_skip && !completed_skip && !resource_toggle && !base_selector
            && !research_return && !time_after_research && !target_choice && !target_map_return)
        || (energy_skip && !*video_enabled)) return result;
    // $d104 passes AH=0 to $d0c9. With AL=1 the saved word
    // remains unchanged and the second call is skipped.
    result.checkpoint = sequence;
    result.checkpoint.ax = *video_enabled ? 1 : 0x13;
    result.checkpoint.next_instruction = *video_enabled ? 0x76e8 : 0x0129;
    result.checkpoint.next_target = *video_enabled ? sequence.cx : 0x0091;
    if (*video_enabled && sequence.cx == 0x9d19) result.checkpoint.map_navigation = true;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxTableCallResult MillenniumDosPostGxTableCallEon::execute_mcga(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxMcgaStartupCallerFrame& frame,
    const MillenniumDosPostGxEgaReturnCheckpoint& comparison,
    const MillenniumDosPostGxMcgaInterruptReturn& returned,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxTableCallResult result;
    try {
        if (frame.resume(comparison, returned) != 0xd3a6)
            throw std::runtime_error("MCGA table caller is detached");
        if (game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
            throw std::runtime_error("MCGA table call lacks admitted game");
        for (const auto& [address, length] : {std::pair{0xd3a6, 3}, std::pair{0x6178, 17}})
            for (int i = 0; i < length; ++i)
                if (memory.read_dos_owned_byte(comparison.game_segment,
                        static_cast<std::uint16_t>(address + i))
                    != game[static_cast<std::size_t>(address - 0x100) + static_cast<unsigned>(i)])
                    throw std::runtime_error("MCGA table code is not owned");
        auto& out = result.checkpoint;
        out.generation = comparison.generation;
        out.game_segment = comparison.game_segment;
        out.ds = out.saved_ds = comparison.game_segment;
        out.si = 0x5f9a; out.bx = 0x5fe6; out.cx = 9;
        // $613d loads AX from the owned table before any use of incoming AX.
        out.ax_known = false;
        result.accepted = true;
    } catch (const std::exception& exception) { result.error = exception.what(); }
    return result;
}

MillenniumDosPostGxTableCallResult MillenniumDosPostGxTableCallEon::execute(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxLocalReturnCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxTableCallResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_execution_observed || previous.ax != 0x34 || previous.caller_call != 0xd3a3
        || previous.return_address != 0xd3a6 || previous.next_call != 0xd3a6 || previous.next_target != 0x6178
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX table call is detached from the admitted return");

    const auto matches = [&](const std::uint16_t address, const std::size_t length) {
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                previous.game_segment, static_cast<std::uint16_t>(address + i)});
            if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U + i])
                return false;
        }
        return true;
    };
    const auto call_target = [&](const std::uint16_t address) {
        const auto offset = static_cast<std::size_t>(address) - 0x100U;
        const auto displacement = static_cast<unsigned>(game[offset + 1U])
            | static_cast<unsigned>(game[offset + 2U]) << 8U;
        return static_cast<std::uint16_t>(address + 3U + displacement);
    };
    if (!matches(0xd3a6, 3) || !matches(0x6178, 17) || game[0xd3a6U - 0x100U] != 0xe8
        || game[0x6184U - 0x100U] != 0xe8 || call_target(0xd3a6) != 0x6178
        || call_target(0x6184) != 0x613c)
        return reject("Post-GX table call code is not owned");

    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.ax = previous.ax; out.ds = out.saved_ds = previous.game_segment;
    out.si = 0x5f9a; out.bx = 0x5fe6; out.cx = 9;
    result.accepted = true;
    return result;
}

MillenniumDosPostGxTablePrefixResult execute_millennium_dos_post_gx_table_prefix(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxTableCallCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxTablePrefixResult result;
    const unsigned count = previous.status_animation_phase == 1 ? 29U : 9U;
    const unsigned source = count == 29 ? 0x5facU : 0x5f9aU;
    const unsigned destination = count == 29 ? 0x600aU : 0x5fe6U;
    if (!previous.generation || !previous.game_segment || previous.ds != previous.game_segment
        || previous.status_animation_phase > 2
        || previous.saved_ds != previous.ds || previous.cx == 0 || previous.cx > count
        || previous.si != source + 2U * (count - previous.cx)
        || previous.bx != destination + 4U * (count - previous.cx)
        || previous.next_call != (previous.cx == count
            ? (count == 29 ? 0x6196 : 0x6184) : 0x6175)
        || previous.next_target != 0x613c
        || !previous.eon_owned || previous.original_execution_observed || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        result.error = "Post-GX table prefix is detached from the admitted call";
        return result;
    }
    try {
        const auto read = [&](std::uint16_t address) -> std::uint8_t {
            const auto byte = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                previous.game_segment, address});
            if (!byte) throw std::runtime_error("Post-GX table source is not owned");
            return *byte;
        };
        const auto word = [&](std::uint16_t address) -> std::uint16_t {
            const auto low = read(address);
            return static_cast<std::uint16_t>(low | static_cast<unsigned>(read(address + 1U)) << 8U);
        };
        const auto matches = [&](std::uint16_t address, unsigned size) {
            for (unsigned i = 0; i < size; ++i)
                if (read(static_cast<std::uint16_t>(address + i)) != game[static_cast<std::size_t>(address) - 0x100U + i])
                    return false;
            return true;
        };
        if (!matches(0x613c, 0x3c) || !matches(0x7908, 13) || !matches(0x6178, 17)
            || game[0x6164U - 0x100U] != 0xe8 || game[0x6167U - 0x100U] != 0xe8)
            throw std::runtime_error("Post-GX table prefix code differs from admitted media");
        auto& effects = result.effects;
        effects = {"millennium-dos-post-gx-table-prefix-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t address, MemoryTransferElementWidth width, std::uint16_t value) {
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, address},
                width, NativeRuntimeByteOrder::little_endian, value});
        };
        // The title path clears DF. LODSW advances SI before the record update.
        const auto source_record = word(previous.si);
        if (source_record > 0xfff8U)
            throw std::runtime_error("Post-GX source record wraps");
        auto cx = word(source_record);
        std::optional<std::uint16_t> dx;
        if (read(0x613a) == 0) {
            dx = word(source_record + 3U);
            const auto sum = static_cast<unsigned>(read(source_record + 5U)) + read(source_record + 6U);
            store(source_record + 6U, MemoryTransferElementWidth::byte, sum & 0xffU);
            // ADC consumes the carry from ADD AL, after ADD CX,DX.
            cx = static_cast<std::uint16_t>((cx + *dx + (sum >> 8U)) & 0x03ffU);
            store(source_record, MemoryTransferElementWidth::word, cx);
        }
        const auto index = read(source_record + 2U);
        const auto drawing_value = word(static_cast<std::uint16_t>(0x78deU + 2U * index));
        auto& out = result.checkpoint;
        out.generation = previous.generation; out.game_segment = previous.game_segment;
        out.si = previous.si + 2U; out.bx = previous.bx; out.cx = cx; out.remaining = previous.cx;
        out.status_animation_phase = previous.status_animation_phase;
        out.ax = drawing_value; out.dx = dx;
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = exception.what();
        result.effects = {};
    }
    return result;
}

MillenniumDosPostGxDrawingPrefixResult execute_millennium_dos_post_gx_drawing_prefix(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxTablePrefixCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxDrawingPrefixResult result;
    if (!previous.generation || !previous.game_segment || previous.next_call != 0x6167
        || previous.next_target != 0x3f6a || !previous.eon_owned || previous.original_execution_observed
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        result.error = "Post-GX drawing prefix is detached from the admitted table";
        return result;
    }
    try {
        const auto read = [&](std::uint16_t address) -> std::uint8_t {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                previous.game_segment, address});
            if (!value) throw std::runtime_error("Post-GX drawing source is not owned: CS="
                + std::to_string(previous.game_segment) + " offset=" + std::to_string(address)
                + " descriptor=" + std::to_string(previous.ax));
            return *value;
        };
        const auto word = [&](std::uint16_t address) -> std::uint16_t {
            return static_cast<std::uint16_t>(read(address) | static_cast<unsigned>(read(address + 1U)) << 8U);
        };
        const auto matches = [&](std::uint16_t address, unsigned size) {
            for (unsigned i = 0; i < size; ++i)
                if (read(static_cast<std::uint16_t>(address + i)) != game[static_cast<std::size_t>(address) - 0x100U + i]) return false;
            return true;
        };
        if (!matches(0x3f6a, 0x56) || !matches(0x3d8a, 0x3e)
            || previous.ax > 0xfff6U || (previous.ax < 0x3ec9U && previous.ax + 10U > 0x3ebfU))
            throw std::runtime_error("Post-GX drawing code or descriptor overlaps its staging area");
        auto& effects = result.effects;
        effects = {"millennium-dos-post-gx-drawing-prefix-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t address, MemoryTransferElementWidth width, std::uint16_t value) {
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, address},
                width, NativeRuntimeByteOrder::little_endian, value});
        };
        std::array<std::uint8_t, 10> descriptor{};
        for (unsigned i = 0; i < descriptor.size(); ++i) {
            descriptor[i] = read(static_cast<std::uint16_t>(previous.ax + i));
            store(static_cast<std::uint16_t>(0x3ebf + i), MemoryTransferElementWidth::byte, descriptor[i]);
        }
        const auto descriptor_word = [&](unsigned i) {
            return static_cast<std::uint16_t>(descriptor[i] | static_cast<unsigned>(descriptor[i + 1U]) << 8U);
        };
        const auto position = static_cast<std::uint16_t>((0x400U - previous.cx) & 0x3ffU);
        const auto direction = static_cast<std::uint8_t>(position >> 8U);
        auto index = static_cast<std::uint8_t>(position);
        if (direction & 1U) index = static_cast<std::uint8_t>(255U - index);
        const auto scale = word(static_cast<std::uint16_t>(0x3368U + 2U * index));
        const auto product = static_cast<std::uint32_t>(scale) * descriptor_word(4);
        const auto displacement = static_cast<std::uint16_t>((product >> 16U) + ((product >> 15U) & 1U));
        const auto base = descriptor_word(0);
        const auto adjusted = static_cast<std::uint16_t>(direction < 2 ? base + displacement : base - displacement);
        store(0x3ec9, MemoryTransferElementWidth::word, adjusted);
        const auto second_position = static_cast<std::uint16_t>((position + descriptor[8]) & 0x3ffU);
        const auto second_direction = static_cast<std::uint8_t>(second_position >> 8U);
        auto second_index = static_cast<std::uint8_t>(second_position);
        if (!(second_direction & 1U)) second_index = static_cast<std::uint8_t>(255U - second_index);
        const auto drawing_value = word(static_cast<std::uint16_t>(0x3368U + 2U * second_index));
        auto& out = result.checkpoint;
        out.generation = previous.generation; out.game_segment = previous.game_segment;
        out.ax = drawing_value; out.bx = position; out.cx = displacement; out.direction = second_direction;
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = exception.what();
        result.effects = {};
    }
    return result;
}

MillenniumDosPostGxDrawingReturnResult execute_millennium_dos_post_gx_drawing_return(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxTablePrefixCheckpoint& table,
    const MillenniumDosPostGxDrawingPrefixCheckpoint& drawing, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxDrawingReturnResult result;
    if (!table.generation || table.generation != drawing.generation || !table.game_segment
        || table.game_segment != drawing.game_segment || table.status_animation_phase > 2
        || table.remaining == 0 || table.remaining > (table.status_animation_phase == 1 ? 29 : 9)
        || drawing.next_instruction != 0x3fc0 || drawing.direction > 3 || !drawing.eon_owned
        || drawing.original_execution_observed || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        result.error = "Post-GX drawing return is detached from the admitted table";
        return result;
    }
    try {
        const auto read = [&](std::uint16_t address) -> std::uint8_t {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                table.game_segment, address});
            if (!value) throw std::runtime_error("Post-GX drawing return source is not owned");
            return *value;
        };
        const auto word = [&](std::uint16_t address) -> std::uint16_t {
            return static_cast<std::uint16_t>(read(address) | static_cast<unsigned>(read(address + 1U)) << 8U);
        };
        for (unsigned i = 0; i < 0x34; ++i)
            if (read(static_cast<std::uint16_t>(0x3fc0U + i)) != game[0x3fc0U - 0x100U + i])
                throw std::runtime_error("Post-GX drawing return code differs from admitted media");
        const auto shift = read(0x3ec6);
        const auto width = static_cast<std::uint16_t>(shift >= 16 ? 0 : word(0x3ec3) >> shift);
        const auto product = static_cast<std::uint32_t>(drawing.ax) * width;
        const auto displacement = static_cast<std::uint16_t>((product >> 16U) + ((product >> 15U) & 1U));
        const auto base = word(0x3ec1);
        // JPO after AND DL,DL uses the parity of the direction byte.
        const auto vertical = static_cast<std::uint16_t>(drawing.direction == 1 || drawing.direction == 2
            ? base + displacement : base - displacement);
        const auto horizontal = word(0x3ec9);
        result.ax = vertical;
        result.effects = {"millennium-dos-post-gx-drawing-return-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t address, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, table.game_segment, address},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
        };
        store(table.bx, horizontal);
        store(table.bx + 2U, vertical);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = exception.what();
        result.effects = {};
    }
    return result;
}

bool validate_millennium_dos_post_gx_table_return(const std::span<const std::uint8_t> game,
    const std::uint16_t segment, const NativeRuntimeMemory& memory) {
    if (!segment || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    for (const auto& [address, length] : {std::pair{0x6177, 2}, std::pair{0x6187, 2},
             std::pair{0xd3a6, 8}}) {
        for (int i = 0; i < length; ++i) {
            const auto byte = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment,
                static_cast<std::uint16_t>(address + i)});
            if (!byte || *byte != game[static_cast<std::size_t>(address) - 0x100U
                    + static_cast<std::size_t>(i)]) return false;
        }
    }
    return game[0xd3a9U - 0x100U] == 0x32 && game[0xd3aaU - 0x100U] == 0xc0
        && game[0xd3abU - 0x100U] == 0xe8
        && static_cast<std::uint16_t>(0xd3aeU + game[0xd3acU - 0x100U]
            + (static_cast<unsigned>(game[0xd3adU - 0x100U]) << 8U)) == 0x799c;
}

MillenniumDosPostGxSequenceResult execute_millennium_dos_post_gx_sequence(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxTableLoopCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    if (!previous.generation || !previous.game_segment || previous.iterations != 9
        || previous.next_instruction != 0xd3ab || previous.next_target != 0x799c
        || (previous.ax & 0xffU) || !previous.eon_owned || previous.original_execution_observed
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        result.error = "Post-GX sequence is detached from the admitted caller";
        return result;
    }
    try {
        const auto read = [&](std::uint16_t address) -> std::uint8_t {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                previous.game_segment, address});
            if (!value) throw std::runtime_error("Post-GX sequence source is not owned");
            return *value;
        };
        const auto word = [&](std::uint16_t address) -> std::uint16_t {
            return static_cast<std::uint16_t>(read(address) | static_cast<unsigned>(read(address + 1U)) << 8U);
        };
        for (const auto& [address, length] : {std::pair{0xd3a9, 5}, std::pair{0x799c, 4},
                 std::pair{0x7948, 0x54}, std::pair{0x7924, 0x24}}) {
            for (int i = 0; i < length; ++i)
                if (read(static_cast<std::uint16_t>(address + i))
                    != game[static_cast<std::size_t>(address) - 0x100U + static_cast<std::size_t>(i)])
                    throw std::runtime_error("Post-GX sequence code differs from admitted media");
        }
        result.effects = {"millennium-dos-post-gx-sequence-" + std::to_string(memory.revision()), true, {}};
        for (const auto address : {0xda09U, 0xda06U})
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
        auto& out = result.checkpoint;
        out.generation = previous.generation; out.game_segment = previous.game_segment;
        const auto stream = word(0x78f4);
        const auto mode = read(0x6e2f);
        out.ax = static_cast<std::uint16_t>((stream & 0xff00U) | mode);
        out.next_instruction = 0xd3ae;
        if (!mode) {
            if (stream > 0xfffaU) throw std::runtime_error("Post-GX sequence cursor wraps");
            static_cast<void>(read(stream));
            const auto initial = word(stream + 1U);
            out.remaining = read(stream + 3U);
            out.ax = initial;
            if (out.remaining) {
                const auto command = read(stream + 4U);
                out.si = stream + 5U;
                out.ax = static_cast<std::uint16_t>((initial & 0xff00U) | command);
                if (command & 0x80U) {
                    out.ax &= 0x3fU;
                    out.next_instruction = 0x7943; out.next_target = 0x5b1f;
                } else {
                    out.next_instruction = 0x792a; out.next_target = 0x4e80;
                }
            }
        }
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = exception.what();
        result.effects = {};
    }
    return result;
}

MillenniumDosPostGxSequenceResult draw_millennium_dos_map_object(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::span<const std::uint8_t> driver,
    const std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Map object requires the owned $7794 descriptor and video path";
    const bool mcga = vga.current_mode == 0x13;
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation || sequence.next_instruction != 0x793a
        || sequence.next_target != 0x3ecd || sequence.si != 0x7794 || (sequence.ax & 0xffU) != 0x0a
        || !sequence.remaining || sequence.status_video_segment != 0xa000 || !driver_segment
        || vga.generation != sequence.generation || !vga.function_zero_complete || vga.original_bios_observed
        || (!mcga && vga.current_mode != 0x0e) || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    try { static_cast<void>(parse_millennium_dos_video_driver(driver,
        mcga ? MillenniumDosVideoDriverKind::mcga : MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return result; }
    const auto cs = sequence.game_segment;
    const auto byte = [&](std::uint16_t s, std::uint16_t o) { return memory.read_dos_owned_byte(s, o); };
    const auto word = [&](std::uint16_t s, std::uint16_t o) -> std::optional<std::uint16_t> {
        if (o == 0xffffU) return std::nullopt;
        const auto lo = byte(s, o), hi = byte(s, static_cast<std::uint16_t>(o + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (word(0, 0x244) != 0 || word(0, 0x246) != driver_segment || byte(cs, 0x07d8) != 0
        || byte(cs, 0xda05) != (mcga ? 1 : 4) || word(cs, 0x78f2) != sequence.si
        || word(driver_segment, mcga ? 0xa2 : 0x80) != 0xa000
        || byte(driver_segment, mcga ? 0xaf : 0x8d) != 0) return result;
    for (const auto& [start, size] : {std::pair{0x3ecdU, 0x9dU}, {0x3d8aU, 0x3eU}, {0x4beU, 0x19U},
             {0x498U, 0x20U}, {0x124U, 13U}, {0x7794U, 10U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(cs, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    for (const auto& [start, size] : mcga
        ? std::initializer_list<std::pair<unsigned, unsigned>>{{0U, 0x72U}, {0x30cU, 0x14U}, {0x320U, 0x43U}}
        : std::initializer_list<std::pair<unsigned, unsigned>>{{0U, 0x40U}, {0x27aU, 0x28U},
            {0x29bU, 8U}, {0x2a3U, 0x53U}})
        for (unsigned i = 0; i < size; ++i) {
            if (mcga && start + i == 0x360U) {
                const auto op = byte(driver_segment, 0x360);
                if (op != 0x88 && op != 0x08) return result;
            } else if (byte(driver_segment, static_cast<std::uint16_t>(start + i)) != driver[start + i])
                return result;
        }
    const auto xbase = word(cs, 0x7794), ybase = word(cs, 0x7796), radius = word(cs, 0x7798);
    const auto step = byte(cs, 0x779a), shift = byte(cs, 0x779b), phase = byte(cs, 0x779c), color = byte(cs, 0x779d);
    if (!xbase || !ybase || !radius || !step || !*step || !shift || *shift > 15 || !phase || !color || *color > 15)
        return result;
    if (byte(driver_segment, static_cast<std::uint16_t>((mcga ? 0xb4U : 0x92U) + *color)) != *color)
        return result;
    const auto rounded = [](std::uint16_t a, std::uint16_t b) {
        const auto product = static_cast<std::uint32_t>(a) * b;
        return static_cast<std::uint16_t>((product >> 16U) + ((product >> 15U) & 1U));
    };
    const auto scale = [&](unsigned angle, bool second) {
        const auto quadrant = (angle >> 8U) & 3U, low = angle & 255U;
        const auto index = ((quadrant & 1U) != 0) != second ? 255U - low : low;
        const auto address = static_cast<std::uint16_t>(0x3368U + 2U * index);
        const auto value = word(cs, address);
        if (!value || *value != static_cast<std::uint16_t>(
            game[address - 0x100U] | (static_cast<unsigned>(game[address - 0x100U + 1U]) << 8U)))
            return std::optional<std::uint16_t>{};
        return value;
    };
    std::map<NativeRuntimeLocation, std::uint8_t> pixels;
    std::uint16_t last_x = 0, last_y = 0;
    unsigned valid = 0;
    for (unsigned angle = 0; angle < 1024U; angle += *step) {
        const auto sx = scale(angle, false), sy = scale((angle + *phase) & 0x3ffU, true);
        if (!sx || !sy) return result;
        const auto xdelta = rounded(*sx, *radius);
        const auto x = static_cast<std::uint16_t>((angle >> 8U) < 2
            ? *xbase + xdelta : *xbase - xdelta);
        const unsigned quadrant = ((angle + *phase) >> 8U) & 3U;
        const auto ydelta = rounded(*sy, static_cast<std::uint16_t>(*radius >> *shift));
        const auto y = static_cast<std::uint16_t>((std::popcount(quadrant) & 1)
            ? *ybase - ydelta : *ybase + ydelta);
        const unsigned half_x = x >> 1U;
        last_x = x; last_y = y;
        const bool inside = y < 200U && half_x < 320U;
        if (inside) {
            ++valid;
            if (mcga) {
                pixels[{NativeRuntimeAddressSpace::dos_segmented, 0xa000, y * 320U + half_x}] = *color;
            } else {
                const unsigned offset = y * 40U + half_x / 4U;
                const auto mask = static_cast<std::uint8_t>(3U << ((3U - (half_x & 3U)) * 2U));
                for (unsigned plane = 0; plane < 4; ++plane) {
                    if (!(*color & (1U << plane))) continue;
                    const NativeRuntimeLocation loc{NativeRuntimeAddressSpace::ega_planar,
                        static_cast<std::uint16_t>(plane), offset};
                    const auto found = pixels.find(loc);
                    const auto old = found == pixels.end() ? memory.read_byte(loc) : std::optional{found->second};
                    if (!old) return result;
                    // EGA function $02 writes the CPU colour byte through
                    // the graphics-controller bit mask in write mode zero.
                    pixels[loc] = static_cast<std::uint8_t>(
                        (*old & static_cast<std::uint8_t>(~mask)) | (*color & mask));
                }
            }
        }
    }
    result.effects = {"millennium-map-object-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation location, MemoryTransferElementWidth width, std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U, location, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t offset, MemoryTransferElementWidth width, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, cs, offset}, width, value);
    };
    for (unsigned i = 0; i < 10; ++i) {
        const auto value = byte(cs, static_cast<std::uint16_t>(sequence.si + i));
        if (!value) return result;
        dos(static_cast<std::uint16_t>(0x3ebfU + i), MemoryTransferElementWidth::byte, *value);
    }
    for (const auto& [offset, value] : {std::pair{0x3ec9U, last_x}, {0x3ecbU, last_y},
             {0x4b8U, last_y}, {0x4baU, static_cast<std::uint16_t>(last_x >> 1U)}})
        dos(static_cast<std::uint16_t>(offset), MemoryTransferElementWidth::word, value);
    for (const auto offset : {0xda02U, 0x11eU, 0x4bcU})
        dos(static_cast<std::uint16_t>(offset), MemoryTransferElementWidth::byte, *color);
    if (mcga && valid) put({NativeRuntimeAddressSpace::dos_segmented, driver_segment, 0x360},
        MemoryTransferElementWidth::byte, 0x88);
    for (const auto& [location, value] : pixels) put(location, MemoryTransferElementWidth::byte, value);
    result.checkpoint = sequence;
    result.checkpoint.map_pixel_count = static_cast<std::uint16_t>(valid);
    --result.checkpoint.remaining;
    result.checkpoint.si = sequence.map_object_stream_si;
    if (result.checkpoint.remaining) {
        const auto command = byte(cs, sequence.map_object_stream_si);
        if (!command || sequence.map_object_stream_si == 0xffffU) return result;
        ++result.checkpoint.si;
        result.checkpoint.ax = static_cast<std::uint16_t>((sequence.ax & 0xff00U) | *command);
        if (*command & 0x80U) {
            result.checkpoint.ax &= 0x3fU;
            result.checkpoint.next_instruction = 0x7943;
            result.checkpoint.next_target = 0x5b1f;
        } else {
            result.checkpoint.next_instruction = 0x792a;
            result.checkpoint.next_target = 0x4e80;
        }
    } else {
        result.checkpoint.next_instruction = 0x7985;
        result.checkpoint.next_target = 0;
    }
    result.accepted = true; result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_map_low_command(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::span<const std::uint8_t> driver,
    const std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Map low command requires the owned aligned clear and video driver";
    const bool mcga = vga.current_mode == 0x13;
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation || sequence.next_instruction != 0x792a
        || sequence.next_target != 0x4e80 || !sequence.remaining || (sequence.ax & 0x80U)
        || sequence.status_video_segment != 0xa000 || !driver_segment || vga.generation != sequence.generation
        || !vga.function_zero_complete || vga.original_bios_observed || (!mcga && vga.current_mode != 0x0e)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    try {
        static_cast<void>(parse_millennium_dos_video_driver(driver,
            mcga ? MillenniumDosVideoDriverKind::mcga : MillenniumDosVideoDriverKind::ega640));
    } catch (const std::exception&) { return result; }
    const auto cs = sequence.game_segment;
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(segment, offset), hi = byte(segment, offset + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (word(0, 0x244) != 0 || word(0, 0x246) != driver_segment || byte(cs, 0x07d8) != 0
        || byte(cs, 0xda05) != (mcga ? 1 : 4)) return result;
    for (const auto& [start, size] : {std::pair{0x7924U, 0x24U}, {0x4e80U, 0x1cU},
             {0x4d8U, 0x17U}, {0x498U, 0x20U}, {0x124U, 13U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(cs, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    for (const auto& [start, size] : mcga
        ? std::initializer_list<std::pair<unsigned, unsigned>>{{0U, 0x72U}, {0x30cU, 0x14U},
            {0x572U, 0xf4U}, {0x815U, 0x0bU}}
        : std::initializer_list<std::pair<unsigned, unsigned>>{{0U, 0x40U}, {0x27aU, 0x28U},
            {0x29bU, 8U}, {0x571U, 0x107U}, {0xc17U, 0x11U}})
        for (unsigned i = 0; i < size; ++i)
            if (mcga && start + i == 0x65bU) {
                const auto opcode = byte(driver_segment, 0x65b);
                if (opcode != 0x08 && opcode != 0x88) return result;
            } else if (byte(driver_segment, static_cast<std::uint16_t>(start + i)) != driver[start + i])
                return result;
    // $4e76 is (Y, X, height, width, pattern). Both drivers clip this
    // specific rectangle to Y=33..199 and X=0..319 without changing it.
    const std::uint16_t bounds = mcga ? 0xa4 : 0x82;
    if (word(cs, 0x4e76) != 33 || word(cs, 0x4e78) != 0 || word(cs, 0x4e7a) != 167
        || word(cs, 0x4e7c) != 320 || word(cs, 0x4e7e) != 0
        || word(driver_segment, bounds) != 0 || word(driver_segment, static_cast<std::uint16_t>(bounds + 2U)) != 0
        || word(driver_segment, static_cast<std::uint16_t>(bounds + 4U)) != 199
        || word(driver_segment, static_cast<std::uint16_t>(bounds + 6U)) != 319
        || byte(driver_segment, mcga ? 0xb4 : 0x92) != 0
        || (mcga ? (word(driver_segment, 0xa0) != 0 || word(driver_segment, 0xa2) != 0xa000)
                 : word(driver_segment, 0x80) != 0xa000)) return result;
    const auto entry = word(cs, static_cast<std::uint16_t>(0x78deU + 2U * (sequence.ax & 0xffU)));
    if (!entry || !byte(cs, *entry)) return result;
    result.effects = {"millennium-map-clear-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation location, std::uint8_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U, location,
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [offset, value] : {std::pair{0x4d7U, 0U}, {0xda02U, 15U}, {0x11eU, 15U}})
        put({NativeRuntimeAddressSpace::dos_segmented, cs, offset}, static_cast<std::uint8_t>(value));
    put({NativeRuntimeAddressSpace::dos_segmented, driver_segment, mcga ? 0xafU : 0x8dU}, 0);
    if (mcga) {
        // $05d7 patches the inner loop to MOV for colour zero.
        put({NativeRuntimeAddressSpace::dos_segmented, driver_segment, 0x65b}, 0x88);
        for (unsigned y = 33; y < 200; ++y)
            for (unsigned x = 0; x < 320; ++x)
                put({NativeRuntimeAddressSpace::dos_segmented, 0xa000, y * 320U + x}, 0);
    } else {
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned y = 33; y < 200; ++y)
                for (unsigned x = 0; x < 80; ++x)
                    put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                        33U * 40U + (y - 33U) * 80U + x}, 0);
    }
    // $792d restores AX, then $792e selects the object passed to $3ecd.
    result.checkpoint = sequence;
    result.checkpoint.map_object_stream_si = sequence.si;
    result.checkpoint.si = *entry;
    result.checkpoint.next_instruction = 0x793a;
    result.checkpoint.next_target = 0x3ecd;
    result.accepted = true; result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult finish_millennium_dos_map_f10_sound(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::span<const std::uint8_t> driver,
    const std::uint16_t driver_segment) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "F10 sound requires an owned inactive SIBM command slot";
    if (!sequence.generation || !sequence.game_segment || !driver_segment || !sequence.eon_owned
        || sequence.original_execution_observed || (!sequence.map_function_ten && !sequence.map_function_nine)
        || sequence.next_instruction != 0xd0fe || sequence.next_target != 0xcfd4
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2871 || to_hex(sha256(driver))
            != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1") return result;
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    for (const auto& [start, size] : {std::pair{0xd0c9U, 0x3bU}, {0xcfd4U, 9U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    for (const auto& [start, size] : {std::pair{0x3cU, 2U}, {0xacfU, 0x35U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(driver_segment, static_cast<std::uint16_t>(start + i)) != driver[start + i])
                return result;
    const auto enabled = byte(driver_segment, 0xcd), initialized = byte(driver_segment, 0x71);
    if (!enabled || !initialized || byte(sequence.game_segment, 0xd0c7) != 0
        || byte(sequence.game_segment, 0xd0c8) != 0) return result;
    if (*enabled && *initialized) {
        const auto lo = byte(driver_segment, 0x72), hi = byte(driver_segment, 0x73);
        const auto sl = byte(driver_segment, 0x74), sh = byte(driver_segment, 0x75);
        if (!lo || !hi || !sl || !sh) return result;
        const auto offset = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        const auto segment = static_cast<std::uint16_t>(*sl | (static_cast<unsigned>(*sh) << 8U));
        if (offset > 0xffefU || byte(segment, static_cast<std::uint16_t>(offset + 0x10U)) != 0)
            return result;
    }
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = sequence.map_function_nine ? 0x7346 : 0x7391;
    result.checkpoint.next_target = 0;
    result.accepted = true;
    result.error.clear();
    return result;
}

// $0666 selects a stream through the $0116 far table. The F4 hover
// routine uses the same service for the clear and selected-record passes.
static bool start_millennium_f4_navigation_stream(MillenniumDosPostGxSequenceCheckpoint& next,
    const NativeRuntimeMemory& memory, std::uint16_t index) {
    if (index > 0x7fffU) return false;
    const auto byte = [&](std::uint16_t segment, std::uint16_t at) {
        return memory.read_dos_owned_byte(segment, at);
    };
    const auto lo = byte(next.game_segment, 0x0116), hi = byte(next.game_segment, 0x0117);
    if (!lo || !hi) return false;
    const auto segment = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    if (!segment) return false;
    const auto address = static_cast<std::uint16_t>(index * 2U);
    if (address == 0xffffU) return false;
    const auto a = byte(segment, address), b = byte(segment, static_cast<std::uint16_t>(address + 1U));
    if (!a || !b) return false;
    const auto offset = static_cast<std::uint16_t>(*a | (static_cast<unsigned>(*b) << 8U));
    if (!byte(segment, offset)) return false;
    next.helper_segment = segment; next.helper_offset = offset;
    next.ax = index; next.remaining = 1;
    next.next_instruction = 0x067b; next.next_target = 0x05f7;
    return true;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_research_list_poll(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::optional<MillenniumDosMouseState> mouse,
    const std::optional<bool> keyboard_left) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Research list poll requires the owned mouse-mode dispatch";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_research_list
        || sequence.next_instruction != 0x760f || sequence.next_target != 0x9ece
        || sequence.f4_navigation_active || sequence.research_list_selection_phase
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x9eceU, 0x38U}, {0x09faU, 0x12U},
             {0xa0d6U, 0x6eU}, {0x0666U, 28U}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    // Mouse coordinates are the owned values produced by $09fa.
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1 || byte(0x07d9) != 1
        || byte(0xda13) != 1 || byte(0xda1e) != 1) return result;
    bool pressed;
    if (*keyboard) {
        if (!keyboard_left) return result;
        pressed = *keyboard_left;
    } else {
        if (!mouse || mouse->buttons > 3) return result;
        pressed = (mouse->buttons & 1U) != 0;
    }
    const auto lo = byte(0x9726), hi = byte(0x9727);
    if (!lo || !hi || *hi || *lo > 5) return result;
    result.checkpoint = sequence;
    auto& next = result.checkpoint;
    if (pressed) {
        next.map_navigation = true;
        next.research_list_selection_phase = 1;
        next.next_instruction = 0x9ebf; next.next_target = 0x0bd7;
    } else {
        const auto nav = navigate_millennium_dos_research_list(game, memory, sequence.game_segment, 0xa0d6, 0x9ed5);
        if (!nav.accepted) { result.error = nav.error; return result; }
        if (!nav.draw_clear) {
            next.next_instruction = 0xd3d8; next.next_target = 0x7bcb;
        } else {
            auto staged = memory;
            if (!staged.apply(nav.effects).accepted) return result;
            const auto graphics = nav.draw_record;
            if (!start_millennium_f4_navigation_stream(next, staged, 0x2f)) return result;
            next.f4_navigation_active = true;
            next.f4_navigation_draw = {sequence.game_segment, nav.selected, graphics, 0x0666, 0x2f, 0xa13b};
            result.effects = nav.effects;
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05c8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
        }
    }
    result.accepted = true; result.error.clear(); return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_f4_list_poll(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::optional<MillenniumDosMouseState> mouse,
    const std::optional<bool> keyboard_left) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "F4 list poll requires the owned $ba77 dispatch and input";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x760f
        || sequence.next_target != 0xba77 || sequence.f4_navigation_active || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0xba77U, 0x52U}, {0x09faU, 0x51U},
             {0x0666U, 28U}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return result;
    bool pressed = false;
    if (*keyboard) {
        if (keyboard_left) pressed = *keyboard_left;
        else {
            const auto a = byte(0x2f36), b = byte(0x2f23);
            if (!a || !b) return result;
            pressed = *a || *b;
        }
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return result;
        pressed = (mouse->buttons & 1U) != 0;
    }
    if (pressed) {
        const auto lo = byte(0x9726), hi = byte(0x9727);
        if (!lo || !hi || *hi || *lo > 38 || !sequence.f4_saved_segment) return result;
        if (*lo) {
            result.checkpoint = sequence;
            result.checkpoint.f4_cancel_phase = 4;
            result.checkpoint.next_instruction = 0xba98;
            result.checkpoint.next_target = 0x4d36;
            result.accepted = true; result.error.clear(); return result;
        }
        for (const auto& [start, count] : {std::pair{0xbab4U, 0x18U}, {0x9ebcU, 0x12U},
                 {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
        if (!byte(0x0121) || byte(0xd0c7) != 0 || byte(0xd0c8) != 0
            || byte(0xda13) != 7 || byte(0xda1e) != 9) return result;
        result.checkpoint = sequence;
        result.checkpoint.f4_cancel_phase = 1;
        result.checkpoint.next_instruction = 0x9ebf;
        result.checkpoint.next_target = 0x0bd7;
        result.accepted = true; result.error.clear(); return result;
    }
    const auto navigation = navigate_millennium_dos_f4_list(game, memory, sequence.game_segment, 0xa0d6, 0xba82);
    if (!navigation.accepted) { result.error = navigation.error; return result; }
    result.checkpoint = sequence;
    auto& next = result.checkpoint;
    if (!navigation.draw_clear) {
        next.next_instruction = 0xd3d8; next.next_target = 0x7bcb;
    } else {
        auto staged = memory;
        if (!staged.apply(navigation.effects).accepted) return result;
        const auto draw = begin_millennium_dos_f4_navigation_draw(game, staged, sequence.game_segment, navigation);
        if (!draw || !start_millennium_f4_navigation_stream(next, staged, draw->argument)) return result;
        next.f4_navigation_active = true; next.f4_navigation_draw = *draw;
        result.effects = navigation.effects;
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05c8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    }
    result.accepted = true; result.error.clear(); return result;
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_f4_drawing(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "F4 drawing requires the completed owned EGA rectangle";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_function_four
        || sequence.next_instruction != 0xba61 || sequence.next_target != 0x4d2c
        || sequence.ax != 5 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(sequence.game_segment, at);
    };
    for (const auto& [at, value] : {std::pair{0x4d20U, 48U}, {0x4d21U, 0U},
             {0x4d22U, 28U}, {0x4d23U, 0U}, {0x4d24U, 128U}, {0x4d25U, 0U},
             {0x4d26U, 8U}, {0x4d27U, 1U}, {0x07e2U, 64U}, {0x07e3U, 0U}})
        if (byte(static_cast<std::uint16_t>(at)) != value) return result;
    NativeRuntimeEffectBatch start{"millennium-f4-start-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda13},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 7}}};
    auto staged = memory;
    if (!staged.apply(start).accepted) return result;
    auto prefix = prepare_millennium_dos_f4_list_prefix(game, staged, sequence.game_segment, 0x9dd5, 0xba6c);
    if (!prefix.accepted) { result.error = prefix.error; return result; }
    for (auto effect : prefix.effects.effects) {
        effect.order = start.effects.size() + 1U;
        start.effects.push_back(effect);
    }
    result.effects = std::move(start);
    result.checkpoint = sequence;
    auto& next = result.checkpoint;
    const auto saved_lo = memory.read_dos_owned_byte(sequence.game_segment, 0x010a);
    const auto saved_hi = memory.read_dos_owned_byte(sequence.game_segment, 0x010b);
    const auto segment_lo = memory.read_dos_owned_byte(sequence.game_segment, 0x010c);
    const auto segment_hi = memory.read_dos_owned_byte(sequence.game_segment, 0x010d);
    if (!saved_lo || !saved_hi || !segment_lo || !segment_hi) return result;
    next.f4_saved_offset = static_cast<std::uint16_t>(*saved_lo | (static_cast<unsigned>(*saved_hi) << 8U));
    next.f4_saved_segment = static_cast<std::uint16_t>(*segment_lo | (static_cast<unsigned>(*segment_hi) << 8U));
    next.f4_draw = {MillenniumDosF4DrawCall::template_stream, sequence.game_segment, 0,
        0x05f7, 0x7c12, 0x9e30};
    next.next_instruction = 0x067b; next.next_target = 0x05f7;
    next.helper_segment = sequence.game_segment; next.helper_offset = 0x7c12; next.remaining = 1;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_map_local_navigation(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult result;
    if (sequence.next_instruction == 0x76e8
        && (sequence.next_target == 0x8233 || sequence.next_target == 0x833c))
        return begin_millennium_dos_resource_toggle(game, sequence, memory);
    if (sequence.next_instruction == 0x8260)
        return resume_millennium_dos_resource_toggle(game, sequence, memory, mouse);
    result.error = "Map navigation requires owned dispatch code and state";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto read = [&](std::uint16_t address) {
        return memory.read_dos_owned_byte(sequence.game_segment, address);
    };
    const auto owned = [&](unsigned start, unsigned size) {
        for (unsigned i = 0; i < size; ++i)
            if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return false;
        return true;
    };
    auto& out = result.checkpoint;
    out = sequence;
    if (sequence.map_energy_panel && sequence.next_instruction == 0x836d
        && sequence.next_target == 0x068a) {
        result.error = "Energy heading requires the owned $d1 text-bank and EGA drawing continuation";
        return result;
    }
    if (sequence.map_energy_panel && sequence.map_navigation && sequence.next_instruction == 0x836a
        && sequence.next_target == 0x82b7) {
        const auto source = read(0x12e5);
        if (!owned(0x82b7, 0x1a) || !owned(0x8369, 7) || !source || *source != sequence.ax
            || *source >= 3 || read(0xda20) != 0xcc || read(0xda21) != 0x12) {
            result.error = "Energy transition requires the owned immediate $82b7 branch";
            return result;
        }
        // $82b7 returns immediately for values below three. $836d then
        // calls the text-bank routine with the power-source heading.
        out.next_instruction = 0x836d; out.next_target = 0x068a; out.ax = 0xd1;
    } else if (sequence.map_research_list && sequence.research_list_selection_phase == 1
        && sequence.next_instruction == 0x9ec2 && sequence.next_target == 0x0b0c) {
        // $d104(2) calls $d0c9. With $0121 clear it requests the
        // video service and then the $0e sound call before $9ec8.
        const auto enabled = read(0x0121);
        const auto policy = read(0x0122);
        const bool saved_research = read(0xd0c7) == 10 && read(0xd0c8) == 1 && policy;
        if (!owned(0x9ebc, 0x12) || !owned(0xd104, 0x24) || !owned(0xd0c9, 0x3b)
            || !enabled || (!saved_research && (read(0xd0c7) != 0 || read(0xd0c8) != 0))
            || read(0x07d8) != 0 || read(0xda13) != 1 || read(0xda1e) != 1) return result;
        if (!*enabled) {
            if (saved_research && *policy >= 3) {
                result.effects = {"millennium-research-list-first-selector-" + std::to_string(memory.revision()),
                    true, {{1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xd0c7},
                        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 1}}};
                out.research_list_selection_phase = 3;
            }
            out.ax = 0x13;
            out.next_instruction = 0x0129;
            out.next_target = 0x91;
            result.accepted = true;
            result.error.clear();
            return result;
        }
        result.effects = {"millennium-research-list-hide-return-" + std::to_string(memory.revision()),
            true, {{1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda1e},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
        out.research_list_selection_phase = 2;
        out.next_instruction = 0x9edb; out.next_target = 0x9ebc;
    } else if (sequence.map_research_list && sequence.research_list_selection_phase == 2
        && sequence.next_instruction == 0x9edb && sequence.next_target == 0x9ebc) {
        const auto selection = select_millennium_dos_research_project(game, memory,
            sequence.game_segment, 0x9ebc, 0x9edb);
        if (!selection.accepted || !owned(0x7e4d, 0x0e) || read(0x07d8) != 0
            || read(0xda1e) != 0) return result;
        result.effects = selection.effects;
        out.map_research_list = false;
        out.map_navigation = true;
        out.research_list_selection_phase = 0;
        out.map_analysis_panel = true;
        out.analysis_phase = 0;
        out.analysis_research = false;
        out.ax = 0x0e;
        out.next_instruction = 0x7e53; out.next_target = 0x5b1f;
    } else if (sequence.f4_cancel_phase == 1 && sequence.next_instruction == 0x9ec2
        && sequence.next_target == 0x0b0c) {
        const auto enabled = read(0x0121);
        if (!owned(0x9ebc, 0x12) || !owned(0xd104, 0x24) || !owned(0xd0c9, 0x3b)
            || !enabled || read(0xd0c7) != 0 || read(0xd0c8) != 0
            || read(0x07d8) != 0 || read(0xda13) != 7 || read(0xda1e) != 9) return result;
        // $d104(2) leaves the saved word unchanged. $d0c9 may issue
        // the video request before returning to $9ec8.
        result.effects = {"millennium-f4-cancel-mode-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda1e},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
        out.status_action_video = false;
        out.ax = *enabled ? 2 : 0x13;
        out.next_instruction = *enabled ? 0xbaba : 0x0129;
        out.next_target = *enabled ? 0x4bf7 : 0x91;
    } else if (sequence.f4_cancel_phase == 2 && sequence.next_instruction == 0xbac2
        && sequence.next_target == 0x09fa) {
        if (!owned(0xbab4, 0x18) || !owned(0x75f3, 0x0b) || !owned(0x09fa, 0x12)
            || read(0xda13) != 0 || read(0xda1e) != 0) return result;
        const auto keyboard = read(0x07f9);
        if (!keyboard || *keyboard > 1) return result;
        bool held;
        if (*keyboard) {
            const auto a = read(0x2f36), b = read(0x2f23);
            if (!a || !b) return result;
            held = *a || *b;
        } else {
            if (read(0x07d9) != 1 || !mouse || mouse->buttons > 3) return result;
            held = (mouse->buttons & 1U) != 0;
        }
        if (!held) {
            if (!start_millennium_f4_navigation_stream(out, memory, 0x2f)) return result;
            out.f4_cancel_phase = 3;
            out.f4_navigation_active = true;
            out.map_navigation = true; // $0bdf cursor show and $76ef dispatch return
            result.effects = {"millennium-f4-cancel-clear-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x75a9},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0},
                {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x75aa},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0},
                {3, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05c8},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
        }
    } else if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x834e
        && sequence.cx == 0x834e && !sequence.status_action_video && !sequence.map_navigation) {
        // $834e selects the energy panel. The global Moon Base action leaves
        // the selected base record intact, and the cursor is already hidden.
        if (!owned(0x834e, 0x1b) || !owned(0x82b7, 0x1a) || !owned(0x0bd7, 8)
            || read(0x07d8) != 0 || read(0xda1f) != 0
            || read(0xda20) != 0xcc || read(0xda21) != 0x12
            || read(0x75aa) != 0x4e || read(0x75ab) != 0x83) return result;
        result.effects = {"millennium-base-energy-entry-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x75a8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x0b},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x75a6},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x3077}}};
        out.map_navigation = true;
        out.map_energy_panel = true;
        // A new panel invocation owns a fresh presentation and draw cursor.
        // The map checkpoint can retain the previous invocation's metadata.
        out.energy_phase = out.energy_repeat = 0;
        out.energy_drawn = {};
        out.energy_background = {};
        out.energy_number_stage = out.energy_number_row = out.energy_number_glyph = 0;
        out.energy_number_format = out.energy_number_detail = 0;
        out.energy_number_values = {};
        out.energy_number_text_drawn = {};
        out.energy_number_background = {};
        out.ax = 0x0b;
        out.next_instruction = 0x8366;
        out.next_target = 0x5b1f;
    } else if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7e42
        && sequence.cx == 0x7e42 && !sequence.status_action_video && !sequence.map_navigation) {
        // The base rectangle calls $7e42. The cursor was hidden by $76dc;
        // its $7e4d hide call therefore returns immediately. $7e42 does not
        // read $da06; the global Moon Base action leaves the prior group intact.
        if (!owned(0x7e42, 0x15) || !owned(0x0bd7, 8) || read(0x07d8) != 0
            || read(0xda1f) != 0
            || read(0xda20) != 0xcc || read(0xda21) != 0x12
            || read(0x75aa) != 0x42 || read(0x75ab) != 0x7e) {
            const auto value = [&](std::uint16_t address) {
                const auto byte = read(address);
                return byte ? std::to_string(*byte) : std::string("unowned");
            };
            result.error = "Base analysis entry detached: code=" + std::to_string(owned(0x7e42, 0x15))
                + "/" + std::to_string(owned(0x0bd7, 8)) + " cursor=" + value(0x07d8)
                + " selector=" + value(0xda1f) + " group=" + value(0xda06)
                + " body=" + value(0xda20) + "/" + value(0xda21)
                + " target=" + value(0x75aa) + "/" + value(0x75ab);
            return result;
        }
        result.effects = {"millennium-base-analysis-entry-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x75a8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 6},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x75a6},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x30ff}}};
        out.map_navigation = true;
        out.map_analysis_panel = true;
        out.ax = 0x0e;
        out.next_instruction = 0x7e53;
        out.next_target = 0x5b1f;
    } else if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x72f9
        && sequence.cx == 0x72f9 && !sequence.status_action_video && !sequence.map_navigation) {
        if (!owned(0x72f9, 0x0d) || !owned(0xba5e, 0x19) || !owned(0x4d2c, 10)
            || read(0xa19e) != 0 || read(0xa19f) != 0) return result;
        out.map_navigation = true;
        out.map_function_four = true;
        out.ax = 5;
        out.next_instruction = 0xba61;
        out.next_target = 0x4d2c;
    } else if ((sequence.map_function_four || sequence.map_research_list) && sequence.next_instruction == 0x9ea6
        && sequence.next_target == 0x0b76) {
        if (!owned(0x0b76, 0x27) || read(0x07d8) != 0) return result;
        const auto keyboard = read(0x07f9);
        if (!keyboard || *keyboard > 1) return result;
        bool held;
        if (*keyboard) {
            const auto a = read(0x2f36), b = read(0x2f23);
            if (!a || !b) return result;
            held = *a || *b;
        } else {
            if (read(0x07d9) != 1 || !mouse || mouse->buttons > 3) return result;
            held = mouse->buttons != 0;
        }
        if (!held) {
            if (sequence.map_research_list) {
                if (sequence.f4_draw.call != MillenniumDosF4DrawCall::wait || sequence.f4_draw.index != 5)
                    return result;
                out.f4_draw.call = MillenniumDosF4DrawCall::complete;
            } else {
                const auto done = advance_millennium_dos_f4_list_drawing(
                    game, memory, sequence.f4_draw, 0x0b76, 0x9ea6);
                if (!done.accepted || done.cursor.call != MillenniumDosF4DrawCall::complete) return result;
                result.effects = done.effects;
                out.f4_draw = done.cursor;
            }
            out.map_function_four = false;
            out.next_instruction = 0x76e9;
            out.next_target = 0x0b76;
        }
    } else if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7339
        && sequence.cx == 0x7339 && !sequence.status_action_video
        && (!sequence.map_navigation || (sequence.target_order_map_alias
            && read(0xda1e) == 7 && read(0x07e6) == 8 && read(0x07e8) == 0xbc
            && read(0x75aa) == 0x39 && read(0x75ab) == 0x73))) {
        const auto value = [&](std::uint16_t at) {
            const auto v = read(at);
            return v ? std::to_string(*v) : std::string("unowned");
        };
        result.error = "F9 requires owned F8 preflight: da06=" + value(0xda06)
            + " da0a=" + value(0xda0a) + " da39=" + value(0xda39)
            + " 6e2f=" + value(0x6e2f) + " a19e=" + value(0xa19e)
            + " db4b=" + value(0xdb4b) + " db4c=" + value(0xdb4c)
            + " db4d=" + value(0xdb4d) + " db4e=" + value(0xdb4e);
        const auto group = read(0xda06), depth = read(0xda0a), redraw = read(0xda09);
        const bool preflight = group == 9 && depth == 3 && read(0xdb4b) == 0
            && read(0xdb4c) == 1 && read(0xdb4d) == 2 && read(0xdb4e) == 0x89;
        const bool direct = group && *group < 9 && depth && *depth <= 3
            && redraw && *redraw <= 1 && read(static_cast<std::uint16_t>(0xdb4bU + *depth))
            && *read(static_cast<std::uint16_t>(0xdb4bU + *depth)) < 9;
        const bool nested = read(0xda39) == 0x11 && owned(0x7b47, 0x2b)
            && owned(0x7acf, 4) && read(0x7acf) == 3 && read(0x7ad0) == 1
            && read(0x7ad1) == 2 && read(0x7ad2) == 0x89;
        if (!owned(0x7339, 0x48) || !owned(0x731a, 0x1d) || !owned(0x7a9d, 0x0e)
            || read(0xa19e) != 0 || read(0xa19f) != 0 || (!nested && read(0xda39) != 0)
            || read(0x6e2f) != 0 || (!preflight && !direct && !nested)) return result;
        const auto enabled = read(0x0121);
        if (!enabled) return result;
        result.effects = {"millennium-map-f9-start-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xd0c7},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0}}};
        out.map_navigation = true; out.map_function_nine = true;
        out.ax = *enabled ? 0x13 : 0;
        out.next_instruction = *enabled ? 0x0129 : 0x7346;
        out.next_target = *enabled ? 0x91 : 0;
    } else if (sequence.map_navigation && sequence.map_function_nine
        && (sequence.next_instruction == 0x7346 || sequence.next_instruction == 0x7362)
        && !sequence.next_target) {
        if (sequence.next_instruction == 0x7346 && read(0xda39) == 0x11) {
            if (!owned(0x7346, 0x38) || !owned(0x7b47, 0x2b) || !owned(0x7a9d, 0x0e)
                || !owned(0x7acf, 4) || read(0x7acf) != 3 || read(0x7ad0) != 1
                || read(0x7ad1) != 2 || read(0x7ad2) != 0x89) return result;
            result.effects = {"millennium-map-f9-nested-" + std::to_string(sequence.generation)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto store = [&](std::uint16_t offset, std::uint8_t value) {
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
            };
            // $735f calls $7b47 with AL=$11. Its four-byte table at
            // $7acf supplies the depth and the three selectors.
            store(0xda30, 0); store(0xdad7, 0); store(0x6e2f, 1);
            store(0xda39, 0); store(0xdb4b, 0);
            store(0xda0a, 3); store(0xdb4c, 1); store(0xdb4d, 2); store(0xdb4e, 0x89);
            store(0xda09, 1);
            out.ax = 0x89; out.next_instruction = 0x7a67; out.next_target = 0;
            result.accepted = true; result.error.clear(); return result;
        }
        const auto group = read(0xda06);
        if (group && *group < 9) {
            const auto depth = read(0xda0a), redraw = read(0xda09);
            if (!owned(0x7346, 0x38) || !owned(0x7a9d, 0x0e)
                || read(0xda39) != 0 || !depth || *depth > 3 || !redraw || *redraw > 1)
                return result;
            const auto selector = read(static_cast<std::uint16_t>(0xdb4bU + *depth));
            if (!selector || *selector >= 9) return result;
            result.effects = {"millennium-map-f9-direct-" + std::to_string(sequence.generation)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto store = [&](std::uint16_t offset, std::uint8_t value) {
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
            };
            // $7367 skips $731a for groups below nine. $737b calls
            // $7a9d only when $da09 is clear.
            store(0xda30, 0); store(0xdad7, 0); store(0x6e2f, 0);
            if (!*redraw) {
                store(0xda09, 1);
                out.ax = *selector;
                out.next_instruction = 0x7948;
            } else {
                out.next_instruction = 0x737e;
                out.next_target = 0x4124;
            }
            result.accepted = true;
            result.error.clear();
            return result;
        }
        if (!owned(0x7346, 0x3c) || read(0xda06) != 9 || read(0xda0a) != 3
            || read(0xda39) != 0
            || read(0x6e2f) != (sequence.next_instruction == 0x7362 ? 1 : 0)
            || read(0xdb4d) != 2) return result;
        result.effects = {"millennium-map-f9-pop-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t offset, std::uint8_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        // $731a suppresses drawing at selector 2, then $7a9d selects it for redraw.
        if (sequence.next_instruction == 0x7362) store(0x6e2f, 0);
        store(0xda30, 0); store(0xdad7, 0); store(0xda0a, 2);
        store(0xda06, 2); store(0xda09, 1);
        out.ax = 2; out.next_instruction = 0x7948; out.next_target = 0;
    } else if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7384
        && sequence.cx == 0x7384 && !sequence.status_action_video) {
        // F10 can run on the global map or unwind the two F8 levels.
        const auto group = read(0xda06), redraw = read(0xda09);
        const bool direct = group && *group < 2 && redraw && *redraw <= 1;
        const bool nested = read(0xda39) == 0x11 && owned(0x7b47, 0x2b)
            && owned(0x7acf, 4) && read(0x7acf) == 3 && read(0x7ad0) == 1
            && read(0x7ad1) == 2 && read(0x7ad2) == 0x89;
        if (!owned(0x7384, 0x48) || !owned(0x731a, 0x1d) || !owned(0x7a9d, 0x0e)
            || read(0xa19e) != 0 || read(0xa19f) != 0 || (!nested && read(0xda39) != 0)
            || read(0x6e2f) != 0 || (!nested && !direct && (group != 9 || read(0xda0a) != 3
                || read(0xdb4b) != 0 || read(0xdb4c) != 1 || read(0xdb4d) != 2
                || read(0xdb4e) != 0x89))) return result;
        const auto enabled = read(0x0121);
        if (!enabled) return result;
        result.effects = {"millennium-map-f10-start-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xd0c7},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0}}};
        out.map_navigation = true;
        out.map_function_ten = true;
        out.ax = *enabled ? 0x13 : 0;
        out.next_instruction = *enabled ? 0x0129 : 0x7391;
        out.next_target = *enabled ? 0x91 : 0;
    } else if (sequence.map_navigation && sequence.map_function_ten
        && sequence.next_instruction == 0x7391 && !sequence.next_target) {
        const auto group = read(0xda06), redraw = read(0xda09);
        if (read(0xda39) == 0x11) {
            if (!owned(0x738c, 0x40) || !owned(0x731a, 0x1d) || !owned(0x7b47, 0x2b)
                || !owned(0x7acf, 4) || read(0x7acf) != 3 || read(0x7ad0) != 1
                || read(0x7ad1) != 2 || read(0x7ad2) != 0x89 || read(0x6e2f) != 0) return result;
            result.effects = {"millennium-map-f10-nested-" + std::to_string(sequence.generation)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto store = [&](std::uint16_t offset, std::uint8_t value) {
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
            };
            // $73aa calls $7b47, then $731a twice under the F10
            // suppressed-draw mode. The final selector is the second entry.
            store(0xda30, 0); store(0xdad7, 0); store(0x6e2f, 0); store(0xda39, 0);
            store(0xdb4b, 0); store(0xdb4c, 1); store(0xdb4d, 2); store(0xdb4e, 0x89);
            store(0xda0a, 1); store(0xda06, 1); store(0xda09, 1);
            out.ax = 1; out.next_instruction = 0x7948; out.next_target = 0;
            result.accepted = true; result.error.clear(); return result;
        }
        if (group && *group < 2) {
            if (!owned(0x738c, 0x40) || !owned(0x7a9d, 0x0e) || read(0xda39) != 0
                || !redraw || *redraw > 1 || read(0x6e2f) != 0) return result;
            result.effects = {"millennium-map-f10-direct-" + std::to_string(sequence.generation)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto store = [&](std::uint16_t offset, std::uint8_t value) {
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
            };
            store(0xda30, 0); store(0xdad7, 0); store(0x6e2f, 0);
            if (!*redraw) {
                const auto depth = read(0xda0a);
                if (!depth || *depth > 3) return result;
                const auto selector = read(static_cast<std::uint16_t>(0xdb4bU + *depth));
                if (!selector || *selector >= 9) return result;
                store(0xda09, 1);
                out.ax = *selector; out.next_instruction = 0x7948; out.next_target = 0;
            } else {
                out.next_instruction = 0x73c9; out.next_target = 0x4140;
            }
            result.accepted = true; result.error.clear(); return result;
        }
        if (!owned(0x738c, 0x40) || !owned(0x731a, 0x1d) || !owned(0x7a9d, 0x0e)
            || read(0xda06) != 9 || read(0xda0a) != 3 || read(0xda39) != 0
            || read(0x6e2f) != 0 || read(0xdb4b) != 0 || read(0xdb4c) != 1
            || read(0xdb4d) != 2 || read(0xdb4e) != 0x89) return result;
        result.effects = {"millennium-map-f10-unwind-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t offset, std::uint8_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        // $731a decrements the list twice, selecting 2 and then 1 with
        // drawing suppressed. $7a9d redraws 1 after the mode is restored.
        store(0xda30, 0); store(0xdad7, 0); store(0xda0a, 1);
        store(0xda06, 1); store(0xda09, 1);
        out.ax = 1;
        out.next_instruction = 0x7948;
        out.next_target = 0;
    } else if (sequence.map_navigation && sequence.map_function_nine
        && sequence.next_instruction == 0x737e && sequence.next_target == 0x4124) {
        if (!owned(0x4124, 0x1c) || !owned(0x4193, 0x17) || !owned(0x737e, 6)) return result;
        const auto mode = read(0xda05), lo = read(0x40ef), hi = read(0x40f0);
        const auto a = read(0x40dd), b = read(0x40de), c = read(0x40df), d = read(0x40e0);
        if (!mode || !lo || !hi || !a || !b || !c || !d) return result;
        result.effects = {"millennium-map-f9-timer-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t offset, MemoryTransferElementWidth width, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                width, NativeRuntimeByteOrder::little_endian, value});
        };
        if (*mode != 2) store(0x4037, MemoryTransferElementWidth::byte, 1);
        store(0x40f5, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)));
        store(0x40ef, MemoryTransferElementWidth::word, 0x13);
        store(0x40f1, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(*a | (static_cast<unsigned>(*b) << 8U)));
        store(0x40f3, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(*c | (static_cast<unsigned>(*d) << 8U)));
        out.next_instruction = 0x73cc; out.next_target = 0x7bcb;
    } else if (sequence.map_navigation && sequence.map_function_ten
        && sequence.next_instruction == 0x73c9 && sequence.next_target == 0x4140) {
        if (!owned(0x4140, 0x1c) || !owned(0x73c9, 0x1d) || read(0xda05) == std::nullopt) return result;
        const auto mode = read(0xda05), lo = read(0x40ef), hi = read(0x40f0);
        const auto a = read(0x40e1), b = read(0x40e2), c = read(0x40e3), d = read(0x40e4);
        if (!mode || !lo || !hi || !a || !b || !c || !d) return result;
        result.effects = {"millennium-map-f10-timer-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t offset, MemoryTransferElementWidth width, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                width, NativeRuntimeByteOrder::little_endian, value});
        };
        if (*mode != 2) store(0x4037, MemoryTransferElementWidth::byte, 1);
        store(0x40f5, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)));
        store(0x40ef, MemoryTransferElementWidth::word, 0x17);
        store(0x40f1, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(*a | (static_cast<unsigned>(*b) << 8U)));
        store(0x40f3, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(*c | (static_cast<unsigned>(*d) << 8U)));
        out.next_instruction = 0x73cc;
        out.next_target = 0x7bcb;
    } else if (sequence.map_navigation && (sequence.map_function_ten || sequence.map_function_nine)
        && sequence.next_instruction == 0x73cf && sequence.next_target == 0xa2a0) {
        if (!owned(0xa2a0, 0x12) || !owned(0x73cf, 0x18)
            || read(0xdb14) != 0 || !read(0xdb12) || !*read(0xdb12)) return result;
        out.next_instruction = 0x73d2;
        out.next_target = 0;
    } else if (sequence.map_navigation && (sequence.map_function_ten || sequence.map_function_nine)
        && sequence.next_instruction == 0x73d2 && !sequence.next_target) {
        // $73d8 branches before the input test when a queued event has
        // set $da41. The long path calls the bulletin renderer and restores
        // the cursor and screen before clearing the flag at $7404.
        // Do not turn this into the ordinary button-release path.
        if (const auto pending = read(0xda41); pending && *pending) {
            const auto busy = begin_millennium_dos_busy_bulletin(game, sequence, memory);
            if (!busy.accepted) { result.error = busy.error; return result; }
            result.checkpoint = busy.checkpoint;
            result.effects = busy.effects;
            result.checkpoint.busy_bulletin_wait_phase = 0;
            result.accepted = true;
            result.error.clear();
            return result;
        }
        if (!owned(0x73d2, 0x15) || !owned(0x4111, 0x13) || read(0xda41) != 0
            || read(0x07d8) != 0) return result;
        const auto keyboard = read(0x07f9);
        if (!keyboard || *keyboard > 1) return result;
        bool held = false;
        if (*keyboard) {
            const auto first = read(0x2f23), last = read(0x2f36);
            if (!first || !last) return result;
            held = *first || *last;
        } else {
            if (read(0x07d9) != 1 || !mouse || mouse->buttons > 3) return result;
            // $73e1 tests the carry from SHR BL,1. A right-only
            // mouse button does not take this loop.
            held = (mouse->buttons & 1U) != 0;
        }
        if (held) {
            out.next_instruction = 0x73cc;
            out.next_target = 0x7bcb;
        }
        if (!held) {
            const auto lo = read(0x40f5), hi = read(0x40f6);
            const auto a = read(0x40d9), b = read(0x40da), c = read(0x40db), d = read(0x40dc);
            if (!lo || !hi || !a || !b || !c || !d) return result;
            result.effects = {"millennium-map-f10-stop-" + std::to_string(sequence.generation)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto store = [&](std::uint16_t offset, MemoryTransferElementWidth width, std::uint16_t value) {
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    width, NativeRuntimeByteOrder::little_endian, value});
            };
            store(0x4037, MemoryTransferElementWidth::byte, 0);
            store(0x40fb, MemoryTransferElementWidth::byte, 0);
            store(0x40ef, MemoryTransferElementWidth::word,
                static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)));
            store(0x40f1, MemoryTransferElementWidth::word,
                static_cast<std::uint16_t>(*a | (static_cast<unsigned>(*b) << 8U)));
            store(0x40f3, MemoryTransferElementWidth::word,
                static_cast<std::uint16_t>(*c | (static_cast<unsigned>(*d) << 8U)));
            out.map_function_ten = false;
            out.map_function_nine = false;
            out.next_instruction = 0x76e9;
            out.next_target = 0x0b76;
        }
    } else if (sequence.map_navigation && (sequence.map_function_nine || sequence.map_function_ten)
        && sequence.next_instruction == 0x73f1 && sequence.next_target == 0xbe28) {
        // $be28 starts by calling $52f9. The renderer must finish before
        // $be2b can inspect the nested bulletin state.
        const auto mode = memory.read_dos_owned_byte(sequence.game_segment, 0xda05);
        if (!millennium_dos_busy_bulletin_code_owned(game, sequence, memory)
            || (mode != 4 && mode != 1)) return result;
        result.checkpoint = sequence;
        result.checkpoint.busy_bulletin_active = true;
        result.checkpoint.next_instruction = 0xbe2b;
        result.checkpoint.next_target = 0x52f9;
        result.accepted = true; result.error.clear(); return result;
    } else if (sequence.map_navigation && (sequence.map_function_nine || sequence.map_function_ten)
        && sequence.next_instruction == 0x73f4 && sequence.next_target == 0x0b9d) {
        using P = MillenniumDosBusyBulletinWait;
        if (sequence.busy_bulletin_wait_phase > static_cast<unsigned>(P::press)) return result;
        const auto wait = advance_millennium_dos_busy_bulletin_wait(game, sequence, memory,
            static_cast<P>(sequence.busy_bulletin_wait_phase), mouse);
        if (!wait.accepted) { result.error = wait.error; return result; }
        result.checkpoint = wait.checkpoint;
        result.checkpoint.busy_bulletin_wait_phase = static_cast<std::uint8_t>(wait.wait);
        result.accepted = true; result.error.clear(); return result;
    } else if (sequence.map_navigation && (sequence.map_function_nine || sequence.map_function_ten)
        && sequence.next_instruction == 0x73fe && sequence.next_target == 0x0ae3) {
        const auto cursor = prepare_millennium_dos_busy_cursor_position(game, sequence, memory);
        if (!cursor.accepted) { result.error = cursor.error; return result; }
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0x7401;
        result.checkpoint.next_target = 0x4bf7;
        result.effects = cursor.effects;
        result.accepted = true; result.error.clear(); return result;
    } else if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7306
        && sequence.cx == 0x7306 && !sequence.status_action_video && !sequence.map_navigation) {
        // F8's button calls $7306. The admitted Moon status selects the
        // three-byte list at $7acf, whose last entry is the high selector.
        if (!owned(0x7306, 0x37) || !owned(0x7b47, 0x2b) || !owned(0x7a9d, 0x0e)
            || !owned(0x7acf, 4) || read(0xda39) != 0x11 || read(0x6e2f) != 0
            || read(0x7acf) != 3 || read(0x7ad0) != 1
            || read(0x7ad1) != 2 || read(0x7ad2) != 0x89) return result;
        result.effects = {"millennium-map-f8-preflight-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t offset, std::uint8_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        store(0xda30, 0);
        store(0xda09, 1);
        store(0xda39, 0);
        store(0xda0a, 3);
        store(0xdb4b, 0);
        store(0xdb4c, 1);
        store(0xdb4d, 2);
        store(0xdb4e, 0x89);
        out.map_navigation = true;
        out.map_function_eight = true;
        out.ax = 0x89;
        out.next_instruction = 0x7a67;
        out.next_target = 0;
    } else if (sequence.map_navigation && sequence.map_function_eight
        && sequence.next_instruction == 0x7312 && sequence.next_target == 0x09fa) {
        if (!owned(0x7312, 8) || !owned(0x09fa, 0x51) || read(0x07d8) != 0) return result;
        const auto keyboard = read(0x07f9);
        if (!keyboard || *keyboard > 1) return result;
        bool held = false;
        if (*keyboard) {
            const auto first = read(0x2f23), last = read(0x2f36);
            if (!first || !last) return result;
            held = *first || *last;
        } else {
            if (read(0x07d9) != 1 || !mouse || mouse->buttons > 3) return result;
            held = mouse->buttons != 0;
        }
        if (!held) {
            out.map_function_eight = false;
            out.next_instruction = 0x76e9;
            out.next_target = 0x0b76;
        }
    } else if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x79fa
        && sequence.cx == 0x79fa && !sequence.status_action_video) {
        if (!owned(0x76dc, 0x14) || !owned(0x79fa, 0x3d)) return result;
        out.map_navigation = true;
        out.next_instruction = 0x79fa;
        out.next_target = 0;
    } else if (sequence.map_navigation && sequence.next_instruction == 0x79fa && !sequence.next_target) {
        if (!owned(0x79fa, 0x6d)) return result;
        const auto group = read(0xda06), index = read(0xda13);
        if (!group) return result;
        if (*group >= 9) {
            // $7a01 indexes the descriptor pointers with the action byte
            // minus eight. Admit only the twelve owned map descriptors.
            const auto action = read(0x75a9);
            if (!action || *action < 8 || *action >= 20 || !owned(0x7a01, 0x36)) return result;
            const auto entry = static_cast<std::uint16_t>(0x5f9aU + 2U * (*action - 8U));
            const auto lo = read(entry), hi = read(static_cast<std::uint16_t>(entry + 1U));
            if (!lo || !hi || !owned(entry, 2)) return result;
            const auto descriptor = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            if (descriptor > 0xfff7U) return result;
            const auto flag = read(static_cast<std::uint16_t>(descriptor + 8U));
            if (!flag) return result;
            if (!*flag || (*flag & 0xc0U)) {
                out.next_instruction = 0x76e9;
                out.next_target = 0x0b76;
            } else {
                // The admitted record-pointer table currently contains the
                // two status entries used by the bounded panel renderer.
                if (*flag > 2) return result;
                const auto record_entry = static_cast<std::uint16_t>(0x27c4U + 2U * (*flag - 1U));
                const auto record_lo = read(record_entry);
                const auto record_hi = read(static_cast<std::uint16_t>(record_entry + 1U));
                if (!record_lo || !record_hi || !owned(record_entry, 2)) return result;
                const auto record = static_cast<std::uint16_t>(*record_lo
                    | (static_cast<unsigned>(*record_hi) << 8U));
                result.effects = {"millennium-map-status-entry-" + std::to_string(sequence.generation)
                    + "-" + std::to_string(memory.revision()), true, {
                    {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda1f},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                        static_cast<std::uint16_t>(*flag - 1U)},
                    {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda20},
                        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, record}}};
                out.next_instruction = 0x7728;
                out.next_target = 0;
            }
        } else {
            if (!index || *index >= 10) return result;
            const auto selector = read(static_cast<std::uint16_t>(0x79a0U + 10U * *group + *index));
            if (!selector) return result;
            if (*selector == 0xff) {
                out.next_instruction = 0x76e9;
                out.next_target = 0x0b76;
            } else {
                const auto count = read(0xda0a);
                if (!count || *count == 0xff) return result;
                const auto next = static_cast<std::uint8_t>(*count + 1U);
                result.effects = {"millennium-map-local-select-" + std::to_string(sequence.generation)
                    + "-" + std::to_string(memory.revision()), true, {
                    {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda0a},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, next},
                    {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment,
                            static_cast<std::uint32_t>(0xdb4bU + next)},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *selector}}};
                out.ax = *selector;
                out.next_instruction = (*selector & 0x80U) ? 0x7a67 : 0x7948;
                out.next_target = 0;
            }
        }
    } else if (sequence.map_navigation && sequence.next_instruction == 0x7a67 && !sequence.next_target) {
        // The high-bit selector builds the temporary $7886 stream before
        // calling $7948 with AL=9. The original AX saved at $7a7a contains
        // the first table byte, which is used after the nested return.
        if (sequence.map_high_navigation || sequence.ax < 0x80 || sequence.ax > 0xa5
            || !owned(0x7a67, 0x35) || !owned(0x7892, 0x4c)
            || !owned(0x7887, 7) || !owned(0x7890, 1)) return result;
        const auto index = static_cast<unsigned>(sequence.ax & 0x7fU);
        const auto x = read(static_cast<std::uint16_t>(0x7892U + 2U * index));
        const auto y = read(static_cast<std::uint16_t>(0x7893U + 2U * index));
        if (!x || !y) return result;
        const auto adjusted = static_cast<std::uint8_t>(*y + 8U);
        result.effects = {"millennium-map-high-entry-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](const std::uint16_t offset, const MemoryTransferElementWidth width,
                             const std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                width, NativeRuntimeByteOrder::little_endian, value});
        };
        put(0x7886, MemoryTransferElementWidth::byte, *x);
        put(0x7891, MemoryTransferElementWidth::byte, adjusted);
        put(0x788e, MemoryTransferElementWidth::word, adjusted);
        out.map_high_navigation = true;
        out.ax = 9;
        out.next_instruction = 0x7948;
        out.next_target = 0;
    } else if (sequence.map_navigation && sequence.next_instruction == 0x7a89 && !sequence.next_target
        && sequence.map_high_navigation) {
        if (!owned(0x7a89, 0x14)) return result;
        const auto x = read(0x7886), mode = read(0x6e2f);
        if (!x || !mode) return result;
        out.ax = *mode ? *x : static_cast<std::uint16_t>(0x38U + (*x & 0x0fU));
        out.next_instruction = *mode ? 0x7a9c : 0x7a99;
        out.next_target = *mode ? 0 : 0x5b1f;
    } else if (sequence.map_navigation && sequence.map_function_nine && sequence.map_high_navigation
        && sequence.next_instruction == 0x7a9c && !sequence.next_target) {
        if (!owned(0x7a9c, 1) || read(0x6e2f) != 1 || read(0xda39) != 0
            || read(0xda09) != 0 || read(0xda06) != 9) return result;
        // The RET at $7a9c consumes the return address from $7b47's
        // tail jump through $7a9d, resuming F9's comparison at $7362.
        out.map_high_navigation = false;
        out.next_instruction = 0x7362;
        out.next_target = 0;
    } else if (sequence.map_navigation && sequence.next_instruction == 0x7948 && !sequence.next_target) {
        if (!owned(0x7948, 0x54) || !owned(0x7924, 0x24) || sequence.ax > 0x7f) return result;
        const auto selector = static_cast<std::uint8_t>(sequence.ax);
        const auto entry = static_cast<std::uint16_t>(0x78f4U + 2U * selector);
        const auto lo = read(entry), hi = read(entry + 1U), mode = read(0x6e2f);
        if (!lo || !hi || !mode) return result;
        result.effects = {"millennium-map-local-entry-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda09},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda06},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, selector}}};
        const auto stream = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        out.next_target = 0;
        if (*mode) {
            out.next_instruction = 0x799a;
        } else {
            if (stream > 0xfffaU) return result;
            const auto initial_lo = read(stream + 1U), initial_hi = read(stream + 2U);
            const auto count = read(stream + 3U);
            if (!read(stream) || !initial_lo || !initial_hi || !count) return result;
            out.ax = static_cast<std::uint16_t>(*initial_lo | (static_cast<unsigned>(*initial_hi) << 8U));
            out.remaining = *count;
            out.si = static_cast<std::uint16_t>(stream + 4U);
            out.next_instruction = 0x7985;
            if (*count) {
                const auto command = read(out.si);
                if (!command) return result;
                ++out.si;
                out.ax = static_cast<std::uint16_t>((out.ax & 0xff00U) | *command);
                if (*command & 0x80U) {
                    out.ax &= 0x3fU;
                    out.next_instruction = 0x7943;
                    out.next_target = 0x5b1f;
                } else {
                    out.next_instruction = 0x792a;
                    out.next_target = 0x4e80;
                }
            }
        }
    } else if (sequence.map_navigation && sequence.next_instruction == 0x76e9
        && sequence.next_target == 0x0b76) {
        const bool confirm_cursor = sequence.cx == 0x74c7 && read(0x75a6) == 0xe4
            && read(0x75a7) == 0x74 && read(0x07d8) == 1
            && owned(0x74cd, 0x17) && owned(0x75f3, 0x0b);
        if (!owned(0x76e9, 7) || !owned(0x0b76, 0x27) || (read(0x07d8) != 0 && !confirm_cursor))
            return result;
        const auto keyboard = read(0x07f9);
        if (!keyboard || *keyboard > 1) return result;
        bool held;
        if (*keyboard) {
            const auto a = read(0x2f36), b = read(0x2f23);
            if (!a || !b) return result;
            held = *a || *b;
        } else {
            if (read(0x07d9) != 1 || !mouse || mouse->buttons > 3) return result;
            held = mouse->buttons != 0;
        }
        if (!held) { out.next_instruction = 0x76ec; out.next_target = 0x0bdf; }
    } else {
        return result;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult resume_millennium_dos_mcga_analysis(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint& returned, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "MCGA analysis return lacks its owned video caller";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_analysis_panel || !sequence.map_navigation
        || sequence.next_instruction != 0x7e53 || sequence.next_target != 0x5b1f || sequence.ax != 0x0e
        || returned.generation != sequence.generation || returned.game_segment != sequence.game_segment
        || !returned.driver_segment || !returned.eon_owned || returned.original_interrupt_observed
        || returned.driver_boundary || returned.returned_ax != 0x100 || returned.next_address != 0xd52b
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (const auto& [start, size] : {std::pair{0x7e53U, 9U}, {0x5b82U, 0x13U}, {0x55b0U + 6U * 14U, 6U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo=memory.read_dos_owned_byte(sequence.game_segment, at);
        const auto hi=memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(at+1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    // $5b85 overwrites AX, then $5b88 compares the selected video word.
    // A changed word enters $d52c and needs a separate MCGA call frame.
    if (word(0x4109) != 1 || word(0x55ac) != word(0x4109)) return result;
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = 0x7e56;
    result.checkpoint.next_target = 0;
    result.checkpoint.ax = 1;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult resume_millennium_dos_post_gx_sequence(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* changed_video) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Post-GX sequence return lacks its admitted caller or owned code";
    if (sequence.generation && sequence.game_segment && sequence.eon_owned
        && !sequence.original_execution_observed && sequence.map_energy_panel && sequence.map_navigation
        && (sequence.energy_phase == 7 || sequence.energy_phase == 8)
        && sequence.next_instruction == 0x5b05 && sequence.next_target == 0x44a6
        && sequence.ax == (sequence.energy_phase == 7 ? 0x89 : 0x8a)
        && sequence.si == (sequence.energy_phase == 7 ? 0x5ae9 : 0x5aed)
        && returned.generation == sequence.generation && returned.game_segment == sequence.game_segment
        && returned.eon_owned && !returned.original_execution_observed && !returned.value_changed
        && returned.ax == 3 && returned.previous_value == 3 && returned.next_instruction == 0x5b94
        && game.size() == 54391 && to_hex(sha256(game))
            == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        for (const auto& [start, size] : {std::pair{0x5ae9U, 0x36U}, {0x5b3aU, 0x5bU}})
            for (unsigned i = 0; i < size; ++i)
                if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                    != game[start - 0x100U + i]) return result;
        result.checkpoint = sequence;
        if (sequence.energy_phase == 7) {
            // $5afd restores SI, $5afe adds four, and $5b01 loads $8a.
            result.checkpoint.energy_phase = 8; result.checkpoint.si = 0x5aed;
            result.checkpoint.ax = 0x8a;
        } else {
            // The second $5b04 is entered by fall-through. Its RET returns
            // directly to the caller of $5af1 at $8382.
            result.checkpoint.energy_phase = 9; result.checkpoint.next_instruction = 0x8382;
            result.checkpoint.next_target = 0;
        }
        result.accepted = true; result.error.clear(); return result;
    }
    if (sequence.generation && sequence.game_segment && sequence.eon_owned
        && !sequence.original_execution_observed && sequence.map_energy_panel && sequence.map_navigation
        && sequence.next_instruction == 0x8366 && sequence.next_target == 0x5b1f && sequence.ax == 0x0b
        && returned.generation == sequence.generation && returned.game_segment == sequence.game_segment
        && returned.eon_owned && !returned.original_execution_observed && returned.ax == 3
        && ((!returned.value_changed && returned.next_instruction == 0x5b94)
            || (returned.value_changed && returned.next_instruction == 0xd52c && changed_video
                && changed_video->eon_owned && !changed_video->original_interrupt_observed
                && changed_video->generation == sequence.generation
                && changed_video->game_segment == sequence.game_segment && !changed_video->driver_boundary
                && changed_video->returned_ax == 0x34 && changed_video->next_address == 0xd52b))
        && game.size() == 54391 && to_hex(sha256(game))
            == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        for (const auto& [start, size] : {std::pair{0x8366U, 8U}, {0x5b94U, 1U},
                 {0x55b0U + 6U * 11U, 6U}})
            for (unsigned i = 0; i < size; ++i)
                if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                    != game[start - 0x100U + i]) return result;
        const auto source = memory.read_dos_owned_byte(sequence.game_segment, 0x12e5);
        if (!source) return result;
        // $8369 restores the source byte saved before the GX call.
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0x836a;
        result.checkpoint.next_target = 0x82b7;
        result.checkpoint.ax = *source;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (sequence.generation && sequence.game_segment && sequence.eon_owned
        && !sequence.original_execution_observed && sequence.map_analysis_panel && sequence.map_navigation
        && sequence.next_instruction == 0x7e53 && sequence.next_target == 0x5b1f && sequence.ax == 0x0e
        && returned.generation == sequence.generation && returned.game_segment == sequence.game_segment
        && returned.eon_owned && !returned.original_execution_observed && returned.ax == 1
        && ((!returned.value_changed && returned.next_instruction == 0x5b94)
            || (returned.value_changed && returned.next_instruction == 0xd52c && changed_video
                && changed_video->eon_owned && !changed_video->original_interrupt_observed
                && changed_video->generation == sequence.generation
                && changed_video->game_segment == sequence.game_segment && !changed_video->driver_boundary
                && changed_video->returned_ax == 0x34 && changed_video->next_address == 0xd52b))
        && game.size() == 54391 && to_hex(sha256(game))
            == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        for (const auto& [start, size] : {std::pair{0x7e53U, 9U}, {0x5b94U, 1U}, {0x55b0U + 6U * 14U, 6U}})
            for (unsigned i = 0; i < size; ++i)
                if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                    != game[start - 0x100U + i]) return result;
        // The next instruction sets up the analysis panel's text position.
        // Its text and numeric data flow is a separate preservation boundary.
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0x7e56;
        result.checkpoint.next_target = 0;
        result.checkpoint.ax = 1;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (sequence.generation && sequence.game_segment && sequence.eon_owned
        && !sequence.original_execution_observed && sequence.next_instruction == 0x774d
        && sequence.next_target == 0x5b1f && (sequence.ax == 1 || sequence.ax == 0x6d)
        && returned.generation == sequence.generation && returned.game_segment == sequence.game_segment
        && returned.eon_owned && !returned.original_execution_observed && !returned.value_changed
        && returned.next_instruction == 0x5b94 && returned.ax == 3 && returned.previous_value == 3
        && game.size() == 54391 && to_hex(sha256(game))
            == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        for (const auto& [start, size] : {std::pair{0x774dU, 0x10U}, {0x5b94U, 1U}})
            for (unsigned i = 0; i < size; ++i)
                if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                    != game[start - 0x100U + i]) return result;
        // The unchanged $5b94 RET resumes the panel's call at $7750.
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0x7750;
        result.checkpoint.next_target = 0x7d60;
        result.checkpoint.ax = 0x40;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (sequence.generation && sequence.game_segment && sequence.eon_owned
        && !sequence.original_execution_observed && sequence.map_navigation && sequence.map_high_navigation
        && sequence.next_instruction == 0x7a99 && sequence.next_target == 0x5b1f
        && returned.generation == sequence.generation && returned.game_segment == sequence.game_segment
        && returned.eon_owned && !returned.original_execution_observed && !returned.value_changed
        && returned.next_instruction == 0x5b94 && game.size() == 54391
        && to_hex(sha256(game)) == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        for (const auto& [start, size] : {std::pair{0x7a99U, 3U}, {0x5b94U, 1U}, {0x76e8U, 2U}})
            for (unsigned i = 0; i < size; ++i)
                if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                    != game[start - 0x100U + i]) return result;
        // F9's nested $7b47 returns to $7362. F8 instead has the
        // intervening $7312 release poll.
        result.checkpoint = sequence;
        result.checkpoint.map_high_navigation = false;
        result.checkpoint.next_instruction = sequence.map_function_nine ? 0x7362
            : sequence.map_function_eight ? 0x7312 : 0x76e9;
        result.checkpoint.next_target = sequence.map_function_nine ? 0
            : sequence.map_function_eight ? 0x09fa : 0x0b76;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (sequence.generation && sequence.game_segment && sequence.eon_owned
        && !sequence.original_execution_observed && returned.generation == sequence.generation
        && returned.game_segment == sequence.game_segment && returned.eon_owned
        && !returned.original_execution_observed && !returned.value_changed
        && returned.next_instruction == 0x5b94 && game.size() == 54391
        && to_hex(sha256(game)) == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        && ((sequence.next_instruction == 0x7da8 && sequence.next_target == 0x5ac4)
            || (sequence.next_instruction == 0x7dca && sequence.next_target == 0x5ac4)
            || (sequence.next_instruction == 0x7df1 && sequence.next_target == 0x5ac4)
            || (sequence.next_instruction == 0x7e07 && sequence.next_target == 0x5ac4)
            || (sequence.next_instruction == 0x7e29 && sequence.next_target == 0x5ac4)
            || (sequence.next_instruction == 0x7e3e && sequence.next_target == 0x5ac4))) {
        const auto address = sequence.next_instruction;
        for (unsigned i = 0; i < 3; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(address + i))
                != game[address - 0x100U + i]) return result;
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = address == 0x7da8 ? 0x7dab : address == 0x7dca ? 0x7dcd
            : address == 0x7df1 ? 0x7df4 : address == 0x7e07 ? 0x7e0a
            : address == 0x7e29 ? 0x7e2c : 0x7e41;
        result.checkpoint.next_target = 0;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x7943
        || sequence.next_target != 0x5b1f || !sequence.remaining
        || returned.generation != sequence.generation || returned.game_segment != sequence.game_segment
        || !returned.eon_owned || returned.original_execution_observed
        || (returned.value_changed
            ? ((!sequence.map_function_ten && !sequence.map_function_nine) || returned.ax != 1 || returned.next_instruction != 0xd52c
                || !changed_video || !changed_video->eon_owned || changed_video->original_interrupt_observed
                || changed_video->generation != sequence.generation
                || changed_video->game_segment != sequence.game_segment || changed_video->driver_boundary
                || (changed_video->returned_ax != 0x34
                    && !(changed_video->returned_ax == 0x100
                        && memory.read_dos_owned_byte(sequence.game_segment, 0xda05) == 1))
                || changed_video->next_address != 0xd52b)
            : returned.next_instruction != 0x5b94) || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    for (const auto& [address, size] : {std::pair{0x793f, 9}, {0x797d, 8}, {0x7985, 1}}) {
        for (int i = 0; i < size; ++i) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                sequence.game_segment, static_cast<std::uint16_t>(address + i)});
            if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U
                    + static_cast<std::size_t>(i)]) return result;
        }
    }
    // For changed AX=1, $d52c branches directly to $d515. Its RET returns
    // to the same $7946 caller as the unchanged $5b94 RET.
    for (unsigned i = 0; returned.value_changed && i < 9; ++i)
        if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0xd52cU + i))
            != game[0xd42cU + i]) return result;
    // POP SI / RET restores the command cursor. POP CX / LOOP consumes the
    // final iteration and falls through to the next stream count at $7985.
    result.checkpoint = sequence;
    const auto returned_ax = returned.value_changed ? changed_video->returned_ax : returned.ax;
    result.checkpoint.ax = returned_ax;
    --result.checkpoint.remaining;
    if (result.checkpoint.remaining) {
        const auto command = memory.read_dos_owned_byte(sequence.game_segment, sequence.si);
        if (!command || sequence.si == 0xffffU) return result;
        ++result.checkpoint.si;
        result.checkpoint.ax = static_cast<std::uint16_t>((returned_ax & 0xff00U) | *command);
        if (*command & 0x80U) {
            result.checkpoint.ax &= 0x3fU;
            result.checkpoint.next_instruction = 0x7943;
            result.checkpoint.next_target = 0x5b1f;
        } else {
            result.checkpoint.next_instruction = 0x792a;
            result.checkpoint.next_target = 0x4e80;
        }
    } else {
        result.checkpoint.next_instruction = 0x7985;
        result.checkpoint.next_target = 0;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult next_millennium_dos_post_gx_stream(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Post-GX stream requires the owned sequence cursor and code";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x7985
        || sequence.next_target || sequence.remaining || sequence.si > 0xfffcU
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset});
    };
    for (unsigned i = 0; i < 13; ++i) {
        const auto value = read(static_cast<std::uint16_t>(0x7985U + i));
        if (!value || *value != game[0x7985U - 0x100U + i]) return result;
    }
    const auto count = read(sequence.si);
    if (!count) return result;
    auto& out = result.checkpoint;
    out = sequence;
    if (*count == 0) {
        out.next_instruction = 0x799a;
    } else {
        const auto low = read(static_cast<std::uint16_t>(sequence.si + 1U));
        const auto high = read(static_cast<std::uint16_t>(sequence.si + 2U));
        if (!low || !high) return result;
        out.ax = static_cast<std::uint16_t>(*low | (static_cast<unsigned>(*high) << 8U));
        out.si = static_cast<std::uint16_t>(sequence.si + 3U);
        out.remaining = *count;
        out.next_instruction = 0x798e;
        out.next_target = 0x0666;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_stream_helper(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Post-GX stream helper lacks owned code or table data";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || (sequence.next_instruction != 0x798e && !(sequence.next_instruction == 0x11b7 && sequence.status_input_stream)
            && !(sequence.map_hover_phase == 1 && sequence.next_instruction == 0x769d)
            && !(sequence.map_hover_phase == 2 && sequence.next_instruction == 0x76c9))
        || sequence.next_target != 0x0666 || !sequence.remaining || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(segment, offset), hi = byte(segment, offset + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 28; ++i) {
        const auto value = byte(sequence.game_segment, static_cast<std::uint16_t>(0x0666U + i));
        if (!value || *value != game[0x0666U - 0x100U + i]) return result;
    }
    const auto segment = word(sequence.game_segment, 0x0116);
    if (!segment || !*segment) return result;
    MillenniumDosSharedHelperSession helper(game, sequence.ax);
    helper.observe_runtime_word(0x0669, 0x0116, *segment);
    const auto boundary = helper.boundary();
    const auto selected = word(boundary.segment, boundary.address);
    if (!selected) return result;
    helper.observe_far_word(0x0678, boundary.segment, boundary.address, *selected);
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = 0x067b;
    result.checkpoint.next_target = 0x05f7;
    result.checkpoint.helper_segment = *segment;
    result.checkpoint.helper_offset = helper.selected_offset();
    result.effects = {"millennium-dos-post-gx-stream-helper-" + std::to_string(sequence.si)
        + "-" + std::to_string(sequence.remaining) + "-" + std::to_string(memory.revision()), true, {}};
    result.effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented,
        sequence.game_segment, 0x05c8}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0});
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_local_layout(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Local layout requires owned code and a bounded descriptor stream";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || !((sequence.file_slot_redraw_phase == 6 && sequence.next_instruction == 0x749e
                && sequence.next_target == 0x5bf5)
            || (sequence.next_instruction == 0x7997 && sequence.next_target == 0x5bf5)
            || (sequence.status_sprite_restore_phase == 3 && sequence.next_instruction == 0x6be7
                && sequence.next_target == 0x5bf5)) || sequence.remaining || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, size] : {std::pair{0x7997U, 5U}, {0x5bf5U, 0x89U}, {0x7915U, 15U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    if (sequence.file_slot_redraw_phase == 6)
        for (unsigned i = 0; i < 6; ++i)
            if (byte(static_cast<std::uint16_t>(0x749eU + i)) != game[0x739eU + i]) return result;
    const auto selector = byte(0xda06);
    if (!selector || (sequence.file_slot_redraw_phase == 6 && *selector != 1)) return result;
    const auto stream = word(static_cast<std::uint16_t>(0x78f4U + 2U * *selector));
    if (!stream || *stream > 0xfffaU) return result;
    auto cursor = static_cast<std::uint32_t>(*stream) + 3U;
    const auto take = [&]() -> std::optional<std::uint8_t> {
        if (cursor > 0xffffU) return std::nullopt;
        return byte(static_cast<std::uint16_t>(cursor++));
    };
    const auto first = take();
    if (!first) return result;
    cursor += *first;
    const auto second = take();
    if (!second) return result;
    cursor += 2U * *second;
    const auto count = take();
    if (!count || 0x5b95U + 8U * *count + 8U > 0x5c2cU) return result;
    NativeRuntimeEffectBatch effects{"millennium-local-layout-" + std::to_string(sequence.generation)
        + "-" + std::to_string(sequence.si) + "-" + std::to_string(memory.revision()), true, {}};
    std::uint16_t output = 0x5b95;
    const auto put = [&](const std::uint16_t address, const MemoryTransferElementWidth width,
                         const std::uint16_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, address},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto output_end = 0x5b95U + 8U * *count + 8U;
    const auto overlaps_output = [&](const std::uint32_t address, const unsigned size) {
        return address < output_end && address + size > 0x5b95U;
    };
    for (unsigned i = 0; i < *count; ++i) {
        if (overlaps_output(cursor, 1)) return result;
        const auto index = take();
        if (!index) return result;
        const auto table = 0x5fe6U + 4U * *index;
        const auto a = word(static_cast<std::uint16_t>(table));
        const auto b = word(static_cast<std::uint16_t>(table + 2U));
        if (!a || !b || overlaps_output(table, 4)) return result;
        const auto x = static_cast<std::uint8_t>(*a >> 3U);
        const auto y = static_cast<std::uint8_t>(*b);
        put(output, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(x | (static_cast<unsigned>(static_cast<std::uint8_t>(x + 1U)) << 8U)));
        put(static_cast<std::uint16_t>(output + 2U), MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(static_cast<std::uint8_t>(y - 6U)
                | (static_cast<unsigned>(static_cast<std::uint8_t>(y + 2U)) << 8U)));
        put(static_cast<std::uint16_t>(output + 4U), MemoryTransferElementWidth::byte,
            static_cast<std::uint8_t>(*index + 8U));
        put(static_cast<std::uint16_t>(output + 5U), MemoryTransferElementWidth::byte, static_cast<std::uint8_t>(i));
        put(static_cast<std::uint16_t>(output + 6U), MemoryTransferElementWidth::word, 0x79fa);
        output = static_cast<std::uint16_t>(output + 8U);
    }
    if (overlaps_output(cursor, 1)) return result;
    const auto tail = take();
    if (!tail) return result;
    put(output, MemoryTransferElementWidth::word, 0x2a25);
    put(static_cast<std::uint16_t>(output + 2U), MemoryTransferElementWidth::word, 0x7664);
    put(static_cast<std::uint16_t>(output + 4U), MemoryTransferElementWidth::byte, *tail);
    put(static_cast<std::uint16_t>(output + 5U), MemoryTransferElementWidth::byte, *count);
    put(static_cast<std::uint16_t>(output + 6U), MemoryTransferElementWidth::word, 0x79fa);
    put(0x75a6, MemoryTransferElementWidth::word, 0x5b95);
    put(0x75a8, MemoryTransferElementWidth::byte, static_cast<std::uint8_t>(*count + 1U));
    result.effects = std::move(effects);
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = *selector == 9 ? 0x5cb5 : 0x799a;
    result.checkpoint.next_target = 0;
    result.checkpoint.helper_segment = sequence.game_segment;
    result.checkpoint.helper_offset = 0x5b95;
    result.checkpoint.ax = *selector;
    result.checkpoint.cx = *tail;
    if (sequence.file_slot_redraw_phase == 6) {
        result.checkpoint.file_slot_redraw_phase = 7;
        result.checkpoint.next_instruction = 0x74a1;
        result.checkpoint.next_target = 0x0eea;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_post_gx_layout_special(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Layout special case requires owned translation and object records";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x5cb5
        || sequence.next_target || sequence.remaining || sequence.ax != 9 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    const auto game_byte = [&](const std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    for (unsigned i = 0; i < 0x68U; ++i)
        if (game_byte(static_cast<std::uint16_t>(0x5cb5U + i)) != game[0x5bb5U + i]) return result;
    const auto physical = [](const std::uint16_t segment, const std::uint16_t offset) {
        return static_cast<std::uint32_t>(segment) * 16U + offset;
    };
    std::map<std::uint32_t, std::uint8_t> pending;
    NativeRuntimeEffectBatch effects{"millennium-layout-special-" + std::to_string(sequence.generation)
        + "-" + std::to_string(sequence.si) + "-" + std::to_string(memory.revision()), true, {}};
    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset)
        -> std::optional<std::uint8_t> {
        const auto found = pending.find(physical(segment, offset));
        if (found != pending.end()) return found->second;
        return memory.read_dos_owned_byte(segment, offset);
    };
    const auto write_byte = [&](const std::uint16_t offset, const std::uint8_t value) {
        if (!pending.emplace(physical(sequence.game_segment, offset), value).second) return false;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        return true;
    };
    const auto index = static_cast<std::uint8_t>(sequence.cx - 8U);
    const auto translated = read(sequence.game_segment, static_cast<std::uint16_t>(0xdb1cU + index));
    if (!translated || !write_byte(0x75ae, *translated)) return result;
    auto next = sequence;
    next.next_target = 0;
    if (!*translated) {
        next.next_instruction = 0x799a;
        next.ax = 0;
    } else {
        if (!write_byte(0x5cae, *translated) || !write_byte(0x75ac, 0xc7)
            || !write_byte(0x75ad, 0x31)) return result;
        const auto lo = read(sequence.game_segment, 0x0112);
        const auto hi = read(sequence.game_segment, 0x0113);
        const auto sl = read(sequence.game_segment, 0x0114);
        const auto sh = read(sequence.game_segment, 0x0115);
        if (!lo || !hi || !sl || !sh) return result;
        auto cursor = static_cast<std::uint32_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        const auto segment = static_cast<std::uint16_t>(*sl | (static_cast<unsigned>(*sh) << 8U));
        std::uint16_t matched = 0;
        for (unsigned scanned = 0; scanned < 819U && matched < *translated; ++scanned, cursor += 0x50U) {
            if (cursor + 0x1aU > 0xffffU) return result;
            const auto dh = read(segment, static_cast<std::uint16_t>(cursor));
            if (!dh) return result;
            if (!*dh) continue;
            const auto category = read(segment, static_cast<std::uint16_t>(cursor + 0x0eU));
            if (!category) return result;
            if (*category != (*translated & 0x3fU)) continue;
            const auto type = read(segment, static_cast<std::uint16_t>(cursor + 0x1aU));
            if (!type) return result;
            if (*type != 6 && *type != 8 && *type != 1 && *type != 0x0e) continue;
            const auto out = static_cast<std::uint16_t>(0x8ce9U + 2U * matched);
            if (!write_byte(out, static_cast<std::uint8_t>(cursor))
                || !write_byte(static_cast<std::uint16_t>(out + 1U), static_cast<std::uint8_t>(cursor >> 8U))
                || !write_byte(static_cast<std::uint16_t>(0x31cbU + 8U * matched),
                    static_cast<std::uint8_t>(0x41U + *dh))) return result;
            ++matched;
            next.ax = static_cast<std::uint16_t>((cursor & 0xff00U) | static_cast<std::uint8_t>(0x41U + *dh));
            next.helper_offset = static_cast<std::uint16_t>(cursor);
        }
        if (matched != *translated) return result;
        next.next_instruction = 0x5d1d;
        next.helper_segment = segment;
        next.cx = *translated;
    }
    result.effects = std::move(effects);
    result.checkpoint = next;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_special_sprite(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Special sprite requires owned layout words and code";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || (sequence.next_instruction != 0x5d1d && sequence.next_instruction != 0x5d2e)
        || sequence.next_target || sequence.remaining || !sequence.cx || sequence.cx > 255U
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    for (unsigned i = 0; i < 0x1eU; ++i)
        if (byte(static_cast<std::uint16_t>(0x5d1dU + i)) != game[0x5c1dU + i]) return result;
    const auto cursor = sequence.special_cursor ? sequence.special_cursor : std::uint16_t{0x5c7e};
    if (cursor > 0xfffbU) return result;
    const auto lo = byte(cursor), hi = byte(static_cast<std::uint16_t>(cursor + 1U));
    const auto lo2 = byte(static_cast<std::uint16_t>(cursor + 2U));
    const auto hi2 = byte(static_cast<std::uint16_t>(cursor + 3U));
    if (!lo || !hi || !lo2 || !hi2 || !byte(0x0107) || !byte(0x0108)) return result;
    result.effects = {"millennium-special-sprite-prefix-" + std::to_string(sequence.generation)
        + "-" + std::to_string(cursor) + "-" + std::to_string(memory.revision()), true, {}};
    if (sequence.next_instruction == 0x5d1d)
        result.effects.effects.push_back({1,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x6a74},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 2});
    result.checkpoint = sequence;
    auto& next = result.checkpoint;
    next.next_instruction = 0x5d38;
    next.next_target = 0x3ff4;
    next.cx = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    next.dx = static_cast<std::uint16_t>(next.cx >> 1U);
    next.ax = static_cast<std::uint16_t>(*lo2 | (static_cast<unsigned>(*hi2) << 8U));
    next.remaining = static_cast<std::uint8_t>(sequence.cx);
    next.helper_segment = sequence.game_segment;
    next.helper_offset = static_cast<std::uint16_t>(cursor + 4U);
    next.special_cursor = next.helper_offset;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_special_text(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Special text requires owned layout, object string and code";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || (sequence.next_instruction != 0x5d86 && sequence.next_instruction != 0x5d94)
        || sequence.next_target || sequence.remaining || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(segment, offset), hi = byte(segment, static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = sequence.game_segment;
    for (unsigned i = 0; i < 0x3fU; ++i)
        if (byte(cs, static_cast<std::uint16_t>(0x5d86U + i)) != game[0x5c86U + i]) return result;
    const auto total = byte(cs, 0x5cae);
    const auto index = sequence.next_instruction == 0x5d86 ? 0U : sequence.special_text_index;
    if (!total || index >= *total) return result;
    const auto layout = word(cs, static_cast<std::uint16_t>(0x5c9eU + index * 2U));
    const auto object = word(cs, static_cast<std::uint16_t>(0x8ce9U + index * 2U));
    const auto segment = word(cs, 0x0114);
    if (!layout || !object || !segment || *object == 0xffffU) return result;
    const auto start = static_cast<std::uint16_t>(*object + 1U);
    unsigned length = 0;
    for (; length < 65536U - start; ++length) {
        const auto c = byte(*segment, static_cast<std::uint16_t>(start + length));
        if (!c) return result;
        if (!*c) break;
    }
    if (length == 65536U - start) return result;
    // The original increments DL for each byte including the terminator.
    const auto half = static_cast<std::uint8_t>(length + 1U) >> 1U;
    const auto position = static_cast<std::uint16_t>((*layout & 0xff00U)
        | static_cast<std::uint8_t>(*layout - half));
    result.effects = {"millennium-special-text-position-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x5cb2}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, position}}};
    result.checkpoint = sequence;
    auto& next = result.checkpoint;
    next.next_instruction = 0x5dc2;
    next.next_target = 0x05f1;
    next.helper_segment = cs;
    next.helper_offset = 0x5caf;
    next.special_cursor = 0;
    next.special_text_index = static_cast<std::uint16_t>(index);
    next.special_text_remaining = static_cast<std::uint16_t>(*total - index);
    next.special_text_phase = 1;
    next.special_text_segment = *segment;
    next.special_text_offset = start;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_console_poll(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::optional<std::uint8_t> console_byte) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Console poll requires an admitted key and game-loop code";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0xd3db
        || sequence.next_target != 0x0f05 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (const auto& [start, size] : {std::pair{0x0f05U, 7U}, {0xd3dbU, 0x31U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    if (console_byte == 0xff || console_byte == 0x0c) return result;
    result.checkpoint = sequence;
    const auto key = console_byte.value_or(0);
    result.checkpoint.ax = key;
    if (key == 0x0b) {
        if (memory.read_dos_owned_byte(sequence.game_segment, 0x07f9).value_or(2) > 1) return result;
        result.checkpoint.next_instruction = 0xd3c6;
        result.checkpoint.next_target = 0x11a4;
        result.checkpoint.console_toggle_stream = true;
    } else if (key >= 0x3b && key < 0x45) {
        if (memory.read_dos_owned_byte(sequence.game_segment, 0xda3a) != 0) return result;
        result.checkpoint.si = static_cast<std::uint16_t>(0x2fbfU + (key - 0x3bU) * 8U);
        result.checkpoint.next_instruction = 0xd40c;
        result.checkpoint.next_target = 0x76f0;
    } else {
        result.checkpoint.next_instruction = 0xd3d2;
        result.checkpoint.next_target = 0x0ebb;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

static MillenniumDosPostGxSequenceResult finish_millennium_dos_status_selector_one_impl(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::optional<std::uint16_t> saved_da20,
    const bool stop_at_object_scan = false) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status selector one requires owned bounded record updates";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.status_update_dispatch
        || !sequence.status_update_selector_one
        || (!saved_da20 && sequence.status_sprite_restore_phase == 4)
        || (saved_da20 ? sequence.next_instruction != 0x86e2 || sequence.next_target != 0
                       : sequence.next_instruction != 0x7b75 || sequence.next_target != 0x6bc2)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, size] : {std::pair{0x7b75U, 10U}, {0x6bc2U, 8U},
             {0x86b6U, 0x11U}, {0x86d0U, 0x104U}, {0x87d4U, 0x49U},
             {0x8846U, 0x5fU}, {0xb290U, 0x24U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return result;
    const auto count = byte(0xda26);
    const auto event_index = word(0x12fa), next_index = word(0x1302);
    if (!event_index || !next_index) return result;
    if (saved_da20 && (word(0x86b4) != 1 || word(0xda20) != 0x12cc || word(0xda22) != 0x12cc))
        return result;
    struct EventUpdate {
        std::uint16_t entry;
        std::uint8_t fraction;
        std::optional<std::uint8_t> counter;
    };
    std::optional<EventUpdate> event_update;
    if (!saved_da20 && *event_index) {
        if (*event_index > 256U) return result;
        const auto entry = static_cast<std::uint16_t>(0x281bU + *event_index);
        const auto counter = byte(static_cast<std::uint16_t>(entry + 7U));
        if (!counter) return result;
        if (*counter) {
            const auto flags = byte(static_cast<std::uint16_t>(entry + 1U));
            const auto fraction = byte(static_cast<std::uint16_t>(entry + 0x19U));
            if (!flags || !fraction) return result;
            const auto increment = (*flags & 0x40U) ? std::optional<std::uint8_t>{0}
                : byte(static_cast<std::uint16_t>(entry + 0x18U));
            if (!increment) return result;
            const unsigned sum = static_cast<unsigned>(*increment) + *fraction;
            std::optional<std::uint8_t> updated;
            if (sum > 255U && *counter < 100U) {
                if (*counter == 99U) return result; // $bcf4 completion is unproven.
                updated = static_cast<std::uint8_t>(*counter + 1U);
            }
            event_update = EventUpdate{entry, static_cast<std::uint8_t>(sum), updated};
        }
    }
    bool reset_event = false;
    std::optional<EventUpdate> second_event;
    if (!saved_da20 && *next_index) {
        const auto active = byte(0x1300), mode = byte(0x1301);
        if (!active || !mode) return result;
        if (!*active || *mode >= 3) {
            const auto value = word(0x12dc);
            if (!value || *value >= 7) return result;
            reset_event = true;
        } else {
            const auto value = word(0x12dc);
            if (!value || *value < 7 || *next_index > 256U) return result;
            const auto entry = static_cast<std::uint16_t>(0x281bU + *next_index);
            const auto after_first_event = [&](std::uint16_t address) -> std::optional<std::uint8_t> {
                if (event_update) {
                    if (address == event_update->entry + 0x19U) return event_update->fraction;
                    if (event_update->counter && address == event_update->entry + 7U)
                        return *event_update->counter;
                }
                return byte(address);
            };
            const auto increment = after_first_event(static_cast<std::uint16_t>(entry + 0x18U));
            const auto fraction = after_first_event(static_cast<std::uint16_t>(entry + 0x19U));
            const auto counter = after_first_event(static_cast<std::uint16_t>(entry + 6U));
            if (!increment || !fraction || !counter) return result;
            const unsigned sum = static_cast<unsigned>(*increment) + *fraction;
            std::optional<std::uint8_t> updated;
            if (sum > 255U && *counter != 100U) {
                const auto next = static_cast<std::uint8_t>(*counter + 1U);
                if (next >= 100U) return result; // Further dispatch requires separate evidence.
                updated = next;
            }
            second_event = EventUpdate{entry, static_cast<std::uint8_t>(sum), updated};
        }
    }
    const auto allocated = word(0xda27);
    if (stop_at_object_scan) {
        if (!saved_da20 || !allocated || !*allocated || *allocated > 32) return result;
        unsigned bits = 0;
        for (unsigned i = 0; i < 4; ++i) {
            const auto bitmap = byte(static_cast<std::uint16_t>(0x93bbU + i));
            if (!bitmap) return result;
            bits += static_cast<unsigned>(std::popcount(static_cast<unsigned>(*bitmap)));
        }
        if (bits != *allocated) return result;
    }
    if (byte(0xda09) != (sequence.status_sprite_restore_phase == 4 ? 1 : 0)
        || !count || !*count || *count > 2 || (!stop_at_object_scan && allocated != 0)
        || word(0x27c4) != 0x12cc || !byte(0xdb44)
        || !word(0xda20)) return result;
    result.effects = {"millennium-status-selector-one-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto store = [&](unsigned offset, MemoryTransferElementWidth width, std::uint16_t data) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
            width, NativeRuntimeByteOrder::little_endian, data});
    };
    const auto w = MemoryTransferElementWidth::word, b = MemoryTransferElementWidth::byte;
    const auto store_event_byte = [&](unsigned offset, std::uint8_t value) {
        for (auto& effect : result.effects.effects) {
            if (effect.width == b && effect.location.address_space == NativeRuntimeAddressSpace::dos_segmented
                && effect.location.segment == sequence.game_segment && effect.location.offset == offset) {
                effect.value = value;
                return;
            }
        }
        store(offset, b, value);
    };
    std::uint16_t total = 0, last_record = 0;
    if (saved_da20) store(0xda20, w, *saved_da20);
    else store(0x86b4, w, 1);
    if (event_update) {
        store_event_byte(event_update->entry + 0x19U, event_update->fraction);
        if (event_update->counter) {
            store_event_byte(event_update->entry + 7U, *event_update->counter);
            store_event_byte(0x12ff, *event_update->counter);
        }
    }
    if (reset_event) store(0x1300, w, 0x0701);
    if (second_event) {
        store_event_byte(second_event->entry + 0x19U, second_event->fraction);
        if (second_event->counter) {
            store_event_byte(second_event->entry + 6U, *second_event->counter);
            store_event_byte(0x1306, *second_event->counter);
        }
    }
    for (unsigned index = 0; index < *count; ++index) {
        const auto record = word(static_cast<std::uint16_t>(0x27c4U + index * 2U));
        if (!record || *record != (index ? 0x1384 : 0x12cc)) return result;
        last_record = *record;
        const auto field = [&](unsigned offset) { return static_cast<std::uint16_t>(*record + offset); };
        const auto flag = byte(field(0x2b));
        const auto value = word(field(0x10)), digits = word(field(0x0c));
        if (!flag || !value || !digits) return result;
        if (*flag && *value >= 50) {
            // $8710 updates fifteen paired counters before the main record.
            for (unsigned part = 0; part < 15; ++part) {
                const auto source = field(0x5eU + part * 2U);
                const auto target = field(0x3eU + part * 2U);
                const auto input = word(source), prior = word(target);
                if (!input || !prior) return result;
                const unsigned sum = ((*input & 255U) >> 2U) + (*input >> 8U);
                store(static_cast<unsigned>(source) + 1U, b, static_cast<std::uint8_t>(sum));
                const auto carry = sum >> 8U;
                const auto updated = static_cast<std::uint16_t>(*prior + carry);
                if (carry && updated < 0xc351U) store(target, w, updated);
            }
        }
        const unsigned sum = (*digits & 255U) + (*digits >> 8U);
        auto next_value = *value;
        std::optional<std::uint8_t> next_flag;
        bool clear_auxiliary = false;
        if (sum > 255U) {
            const auto mode = byte(field(0x0e));
            if (!mode) return result;
            if (*mode) {
                const auto auxiliary = word(field(4));
                if (!auxiliary) return result;
                clear_auxiliary = *auxiliary != 0;
                next_flag = clear_auxiliary ? 0 : 1;
                if (next_value >= 7) --next_value;
            } else {
                const auto kind = byte(field(9)), scale = byte(field(8));
                if (!kind || !scale) return result;
                const auto limit = *kind == 1 ? static_cast<unsigned>(*scale) * 100U : 2000U;
                if (next_value >= 3 && next_value < limit) ++next_value;
            }
        }
        if (*flag && *value < 50) store(field(0x2b), b, 0);
        store(field(0x0d), b, static_cast<std::uint8_t>(sum));
        if (next_flag) store(field(0x0e), b, *next_flag);
        if (clear_auxiliary) store(field(4), w, 0);
        if (next_value != *value) store(field(0x10), w, next_value);
        total = static_cast<std::uint16_t>(total + next_value);
    }
    store(0xda22, w, last_record); store(0xda35, w, total);
    store(0xb28c, w, 0); store(0xb28e, w, 0x100);
    // $87bb tests the low byte of $db44 after the base loop. Its
    // $87d0 tail call queues sound 11; $be1e resolves the pending word
    // through the owned table. This queues a descriptor, it does not
    // assert that a sample was played.
    if (*byte(0xdb44)) {
        for (const auto& [start, size] : {std::pair{0xbcadU, 0x18U}, {0xbcc5U, 0x2fU},
                 {0xbcf4U, 0x38U}, {0xbd2cU, 0x19U}, {0xbe1eU, 0x0aU}})
            for (unsigned i = 0; i < size; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                    return result;
        const auto pending = word(0xdb44), table = word(0x0116);
        const auto cursor = byte(0xdad7), enabled = byte(0xda41);
        if (!pending || *pending > 0x7fffU || !table || !*table
            || !cursor || *cursor > 7 || !enabled
            || word(0xbcc3) != 0xbe1e || word(0xbd27) != 0xbd2c) return result;
        const auto lo = memory.read_dos_owned_byte(*table, static_cast<std::uint16_t>(*pending * 2U));
        const auto hi = memory.read_dos_owned_byte(*table, static_cast<std::uint16_t>(*pending * 2U + 1U));
        if (!lo || !hi) return result;
        std::array<std::uint8_t, 0x2a> queue{};
        for (unsigned i = 0; i < queue.size(); ++i) {
            const auto v = byte(static_cast<std::uint16_t>(0xda6fU + i));
            if (!v) return result;
            queue[i] = *v;
        }
        store(0xda2e, w, *pending); store(0xdb44, w, 0);
        store(0xda41, b, 1);
        if (*cursor < 7) store(0xdad7, b, static_cast<std::uint8_t>(*cursor + 1U));
        for (unsigned i = 0; i < queue.size(); ++i) store(0xda75U + i, b, queue[i]);
        store(0xda46, w, 0x0b); store(0xda48, w, static_cast<std::uint16_t>(*lo | (*hi << 8U)));
        store(0xda4a, w, 0x15a);
    }
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = stop_at_object_scan ? 0xb2b4 : 0x7be2;
    result.checkpoint.next_target = 0;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult finish_millennium_dos_status_selector_one(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    return finish_millennium_dos_status_selector_one_impl(game, sequence, memory, std::nullopt);
}

MillenniumDosPostGxSequenceResult finish_millennium_dos_status_selector_one_after_events(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::uint16_t saved_da20) {
    return finish_millennium_dos_status_selector_one_impl(game, sequence, memory, saved_da20);
}

MillenniumDosPostGxSequenceResult finish_millennium_dos_status_before_object_scan(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::uint16_t saved_da20) {
    return finish_millennium_dos_status_selector_one_impl(game, sequence, memory, saved_da20, true);
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_status_update_idle(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& input,
    const NativeRuntimeMemory& memory) {
    auto sequence = input;
    MillenniumDosPostGxSequenceResult result;
    if ((sequence.next_instruction == 0xa367 || sequence.next_instruction == 0x7bf9) && !sequence.next_target)
        return finish_millennium_dos_status_callsite(game, sequence, memory);
    result.error = "Status update requires the owned inactive update path";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || !((sequence.next_instruction == 0xd3d8 && sequence.next_target == 0x7bcb)
            || ((sequence.map_function_ten || sequence.map_function_nine) && sequence.next_instruction == 0x73cc
                && sequence.next_target == 0x7bcb)
            || (sequence.next_instruction == 0x7be2 && !sequence.next_target && sequence.status_update_dispatch)
            || (sequence.next_instruction == 0x7bf6 && sequence.next_target == 0xa337
                && sequence.status_update_dispatch && !sequence.calendar_display_active)
            || (sequence.next_instruction == 0xa344 && sequence.next_target == 0xa553
                && sequence.status_update_dispatch))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    if ((sequence.next_instruction == 0xd3d8 || sequence.next_instruction == 0x73cc)
        && sequence.next_target == 0x7bcb) {
        const auto call = sequence.next_instruction;
        for (unsigned i = 0; i < 3; ++i)
            if (byte(static_cast<std::uint16_t>(call + i)) != game[call - 0x100U + i]) return result;
        sequence.status_callsite = call == 0x73cc ? MillenniumDosStatusCallsite::map_loop
                                                  : MillenniumDosStatusCallsite::main_loop;
    }
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (sequence.next_instruction == 0xa344) {
        result.error = "Active status reset requires owned zero-duration state";
        for (const auto& [start, size] : {std::pair{0xa341U, 0x1fU}, {0xa553U, 0x47U}})
            for (unsigned i = 0; i < size; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                    return result;
        const auto index = word(0xda31);
        const auto date_low = byte(0xda16), date_high = byte(0xda17);
        if (word(0xa19e) != 0 || !byte(0xa1a0).value_or(0) || byte(0xda30) != 1
            || !index || *index > 1 || !date_low || !date_high) return result;
        const auto record = word(static_cast<std::uint16_t>(0x27c4U + *index * 2U));
        if (!record || !*record || *record > 0xff50U) return result;
        result.effects = {"millennium-active-status-record-reset-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, at},
                width, NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        // $a553 clears duration and active flag, then updates the selected
        // record's date and counters. No sound calls occur for zero duration.
        put(0xa19e, W::word, 0); put(0xa1a0, W::byte, 0);
        put(*record + 0x1aU, W::byte, 3);
        put(*record + 0xa8U, W::byte, *date_low); put(*record + 0xa9U, W::byte, *date_high);
        for (unsigned i = 0; i < 3; ++i) put(*record + 0xaaU + 2U * i, W::word, 0);
        result.checkpoint = sequence;
        // $a347 sees the busy flag and requests cursor hide at $a34f.
        result.checkpoint.next_instruction = 0xa352;
        result.checkpoint.next_target = 0x0bd7;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    result.error = "Status update requires matching owned code";
    for (const auto& [start, size] : {std::pair{0xd3d8U, 6U}, {0x7bcbU, 0x2fU},
        {0xa337U, 0x0aU}, {0xa370U, 7U}, {0xa386U, 9U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                result.error += " at " + std::to_string(start + i);
                return result;
            }
    const bool map_call = (sequence.map_function_nine != sequence.map_function_ten)
        && sequence.map_navigation && sequence.next_instruction == 0x73cc
        && sequence.next_target == 0x7bcb;
    if (map_call)
        for (unsigned i = 0; i < 3; ++i)
            if (byte(static_cast<std::uint16_t>(0x73ccU + i)) != game[0x72ccU + i]) return result;
    const auto selector = byte(0xda1d);
    if ((sequence.next_instruction == 0xd3d8 || map_call)
        && selector && (*selector == 1 || *selector == 2 || *selector == 3)) {
        const auto entry = static_cast<std::uint16_t>(0x7bc3U + *selector * 2U);
        for (const auto& [start, size] : {std::pair{static_cast<unsigned>(entry), 2U}, {0x7bcfU, 0x13U}})
            for (unsigned i = 0; i < size; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                    return result;
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0x7be1;
        result.checkpoint.next_target = *selector == 1 ? 0x7b72 : *selector == 2 ? 0x7b7f : 0x7b86;
        result.checkpoint.status_update_dispatch = true;
        result.checkpoint.status_update_selector_one = *selector == 1;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    // $7bd0 jumps directly to $7be2 when no selector is pending.
    // A timer callback can leave the calendar dirty until the following
    // interrupt sets $da03. The enclosing $7bee then calls $4f26.
    if ((map_call || sequence.next_instruction == 0xd3d8)
        && selector == 0 && byte(0xda03) == 1 && byte(0xda1b) == 1) {
        for (const auto& [start, size] : {std::pair{0x7be2U, 0x18U}, {0x4f26U, 0x1fU}})
            for (unsigned i = 0; i < size; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                    return result;
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0x7be2;
        result.checkpoint.next_target = 0;
        result.checkpoint.status_update_dispatch = true;
        result.checkpoint.status_update_selector_one = false;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    const auto pending_clock = byte(0xda03);
    const auto pending_selector = byte(0xda1d);
    const bool calendar_return = sequence.next_instruction == 0x7bf6;
    if (calendar_return) {
        // $7bf6 calls $a337 after $4f26 cleared the calendar flags.
        // Admit the inactive branch through the same $a386 counter handling.
        result.error = "Calendar status return requires matching owned caller";
        for (unsigned i = 0; i < 4; ++i)
            if (byte(static_cast<std::uint16_t>(0x7bf6U + i)) != game[0x7af6U + i]) return result;
        const auto flag_text = [](std::optional<std::uint8_t> v) {
            return v ? std::to_string(*v) : std::string("unowned");
        };
        result.error = "Calendar status return requires cleared flags: selector="
            + flag_text(selector) + " clock=" + flag_text(pending_clock)
            + " calendar=" + flag_text(byte(0xda1b));
        if (selector != 0 || pending_clock != 0 || byte(0xda1b) != 0) return result;
    }
    const bool expected_selector = calendar_return ? selector == 0 : sequence.next_instruction == 0x7be2
        ? (sequence.status_update_selector_one ? pending_selector == 1
            : pending_selector == 2 || pending_selector == 3)
        : pending_selector == 0;
    // The active $a337 branch first resets the timer through $4111,
    // then calls $a553. Its sound service and subsequent drawing are
    // separate boundaries. Never skip them to enter the animation step.
    const auto active = byte(0xa1a0);
    // $a370 calls $a43e while the status panel is busy. Phase two
    // calls $ad4c and returns to the text setup at $a37a.
    if (expected_selector && pending_clock == 0 && active == 0
        && byte(0xda30) == 1 && word(0x40f9) == 0x0102) {
        auto caller = sequence;
        caller.status_update_dispatch = true;
        caller.status_update_selector_one = false;
        caller.next_instruction = 0xa456;
        caller.next_target = 0xad4c;
        auto phase = advance_millennium_dos_status_animation_step(game, caller, memory);
        if (!phase.accepted) return phase;
        for (const auto offset : {0xda1dU, 0xda03U})
            phase.effects.effects.push_back({phase.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
        phase.checkpoint.si = 0xa368;
        return phase;
    }
    if (expected_selector && pending_clock && active && *active && byte(0xda30) != 0) {
        result.error = "Active status update requires owned timer reset";
        if (*pending_clock || byte(0xda30) != 1) return result;
        for (const auto& [start, size] : {std::pair{0xa341U, 0x1fU}, {0x4111U, 0x13U},
                 {0x4193U, 0x17U}, {0xa553U, 0x47U}})
            for (unsigned i = 0; i < size; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                    return result;
        const auto tick = word(0x40f5), first = word(0x40d9), second = word(0x40db);
        const auto duration = word(0xa19e);
        if (!tick || !first || !second || !duration) return result;
        result.effects = {"millennium-active-status-reset-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, at},
                width, NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        put(0xda1d, W::byte, 0); put(0xda03, W::byte, 0);
        put(0x4037, W::byte, 0); put(0x40fb, W::byte, 0);
        put(0x40ef, W::word, *tick); put(0x40f1, W::word, *first); put(0x40f3, W::word, *second);
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0xa344;
        result.checkpoint.next_target = 0xa553;
        result.checkpoint.status_update_dispatch = true;
        result.checkpoint.status_update_selector_one = false;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    result.error = "Status update requires matching selector and inactive flags";
    if (!expected_selector
        || !pending_clock || byte(0xa1a0) != 0 || byte(0xda30) != 0)
        return result;
    if (*pending_clock) {
        // $7bee calls $4f26 before clearing AL. With $da1b clear,
        // the routine restores its saved registers without calling $52f9.
        if (byte(0xda1b) != 0) return result;
        for (unsigned i = 0; i < 0x12U; ++i)
            if (byte(static_cast<std::uint16_t>(0x4f26U + i)) != game[0x4e26U + i])
                return result;
    }
    const auto lo = byte(0x40f7), hi = byte(0x40f8);
    result.error = "Status update requires owned counter";
    if (!lo || !hi) return result;
    const bool reset_counter = *hi || *lo >= 10;
    std::optional<std::uint8_t> next_animation;
    NativeRuntimeEffectBatch animation_effects;
    std::uint16_t returned_ax = *lo;
    if (reset_counter) {
        const auto animation = byte(0xa1a1);
        result.error = "Status update requires owned animation";
        if (!animation) return result;
        result.error = "Status update requires matching owned counter code";
        for (unsigned i = 0; i < 0x0eU; ++i)
            if (byte(static_cast<std::uint16_t>(0xa38fU + i)) != game[0xa28fU + i])
                return result;
        returned_ax = static_cast<std::uint16_t>(*hi << 8U);
        if (*animation == 5) {
            result.error = "Status animation requires owned reset code";
            const auto duration = word(0xa19e);
            if (!duration) return result;
            for (const auto& [start, size] : {std::pair{0xa3b7U, 0x20U}, {0xa3f3U, 0x0fU},
                {0x4111U, 0x13U}, {0x4193U, 0x17U}, {0x4241U, 0x14U},
                {0xa553U, 0x19U}, {0xa595U, 0x3aU}, {0xa347U, 8U}})
                for (unsigned i = 0; i < size; ++i)
                    if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                        return result;
            const auto tick = word(0x40f5), source = word(0x40d9), source2 = word(0x40db);
            result.error = "Status animation requires owned lookup data";
            const auto lookup = word(0x40ed), table_offset = word(0x1046), table_segment = word(0x1048);
            if (!tick || !source || !source2 || !lookup || !table_offset || !table_segment) return result;
            const auto table_pos = static_cast<std::uint16_t>(*table_offset + (*lookup & 0x3ffU));
            const auto sample_lo = memory.read_dos_owned_byte(*table_segment, table_pos);
            const auto sample_hi = memory.read_dos_owned_byte(*table_segment, static_cast<std::uint16_t>(table_pos + 1U));
            if (!sample_lo || !sample_hi) return result;
            const auto store = [&](unsigned offset, MemoryTransferElementWidth width, std::uint16_t value) {
                animation_effects.effects.push_back({animation_effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    width, NativeRuntimeByteOrder::little_endian, value});
            };
            const auto w = MemoryTransferElementWidth::word, b = MemoryTransferElementWidth::byte;
            const auto sample = static_cast<std::uint16_t>(*sample_lo | (static_cast<unsigned>(*sample_hi) << 8U));
            const auto step = std::min<unsigned>(*duration, (sample & 7U) + 3U);
            const auto remaining = static_cast<std::uint16_t>(*duration - step);
            if (remaining) {
                result.error = "Status animation requires owned duration state";
                const auto mode = byte(0xda05);
                const auto source3 = word(0x40e9), source4 = word(0x40eb);
                if (!mode || (*mode != 4 && *mode != 1) || !source3 || !source4) return result;
                result.error = "Status animation requires owned duration code";
                for (const auto& [start, size] : {std::pair{0xa402U, 0x3cU}, {0xabe6U, 0x1fU},
                         {0xacc9U, 0x2dU}, {0x415cU, 0x25U}})
                    for (unsigned i = 0; i < size; ++i)
                        if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                            return result;
                store(0xa1a1, b, 0); store(0xa19e, w, remaining);
                std::array<std::uint8_t, 512> background{};
                if (*mode == 1) {
                    const auto mcga = millennium_dos_mcga_timed_status_background(game, memory,
                        sequence.game_segment, remaining);
                    if (!mcga) return result;
                    background = *mcga;
                } else if (remaining >= 11) {
                    for (unsigned i = 0; i < 256; ++i) {
                        const auto value = byte(static_cast<std::uint16_t>(0xa742U + i));
                        if (!value) return result;
                        background[i] = *value;
                    }
                } else {
                    for (unsigned i = 0; i < 0x38U; ++i)
                        if (byte(static_cast<std::uint16_t>(0xac63U + i)) != game[0xab63U + i])
                            return result;
                    for (unsigned row = 0; row < remaining; ++row) {
                        const auto index = word(static_cast<std::uint16_t>(0xa684U + row * 6U));
                        const auto left = word(static_cast<std::uint16_t>(0xa686U + row * 6U));
                        const auto right = word(static_cast<std::uint16_t>(0xa688U + row * 6U));
                        if (!index || *index > 79 || !left || !right) return result;
                        const unsigned dest = 0x80U + *index * 4U;
                        for (const unsigned base : {dest, dest + 0x40U}) {
                            background[base] |= static_cast<std::uint8_t>(*left >> 8U);
                            background[base + 1U] |= static_cast<std::uint8_t>(*left);
                            background[base + 2U] |= static_cast<std::uint8_t>(*right >> 8U);
                            background[base + 3U] |= static_cast<std::uint8_t>(*right);
                        }
                    }
                }
                for (unsigned i = 0; i < 512; ++i) {
                    store(0xa9c2U + i, b, background[i]);
                }
                store(0x4037, b, 0); store(0x40f5, w, *tick);
                store(0x40f9, w, 0); store(0xda1b, b, 0); store(0x40fb, b, 1);
                store(0x40ef, w, 2); store(0x40f1, w, *source3); store(0x40f3, w, *source4);
                returned_ax = 2;
            } else {
            const auto record_index = word(0xda31);
            const auto month = byte(0xda16), day = byte(0xda17);
            if (!record_index || *record_index > 1 || !month || !day) return result;
            const auto record = word(static_cast<std::uint16_t>(0x27c4U + *record_index * 2U));
            if (!record || *record > 0xff50U) return result;
            store(0x4037, b, 0); store(0x40fb, b, 0);
            store(0x40ef, w, *tick); store(0x40f1, w, *source); store(0x40f3, w, *source2);
            store(0xa1a1, b, 0); store(0xa19e, w, 0);
            store(*record + 0x1aU, b, 3);
            store(*record + 0xa8U, b, *month); store(*record + 0xa9U, b, *day);
            for (unsigned i = 0; i < 3; ++i) store(*record + 0xaaU + i * 2U, w, 0);
            returned_ax = 0;
            }
        } else if (*animation) {
            for (unsigned i = 0; i < 0x1aU; ++i)
                if (byte(static_cast<std::uint16_t>(0xa39dU + i)) != game[0xa29dU + i])
                    return result;
            next_animation = static_cast<std::uint8_t>(*animation + 1U);
            returned_ax = static_cast<std::uint16_t>(0xc9U + (*next_animation & 15U));
        }
    }
    result.effects = {"millennium-status-update-idle-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto offset : {0xda1dU, 0xda03U})
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    if (reset_counter)
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x40f7},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0});
    if (next_animation)
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xa1a1},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *next_animation});
    for (auto effect : animation_effects.effects) {
        effect.order = result.effects.effects.size() + 1U;
        result.effects.effects.push_back(effect);
    }
    result.checkpoint = sequence;
    result.checkpoint.status_update_dispatch = false;
    result.checkpoint.status_update_selector_one = false;
    result.checkpoint.ax = returned_ax;
    if (sequence.status_callsite == MillenniumDosStatusCallsite::none) {
        result.accepted = false;
        result.error = "Status return lacks the saved caller";
        return result;
    }
    const bool map_return = sequence.status_callsite == MillenniumDosStatusCallsite::map_loop;
    result.checkpoint.status_callsite = MillenniumDosStatusCallsite::none;
    result.checkpoint.next_instruction = map_return ? 0x73cf : 0xd3db;
    result.checkpoint.next_target = map_return ? 0xa2a0 : 0x0f05;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_map_input_idle(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Map input requires an idle owned pointer outside the action rectangles";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x760f
        || sequence.next_target != 0x7610 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](unsigned offset) -> std::optional<std::uint8_t> {
        if (offset > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(offset));
    };
    for (const auto& [start, size] : {std::pair{0x7610U, 0xbfU}, {0x75c8U, 0x2bU},
        {0x09faU, 0x51U}, {0x0a4bU, 0x98U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return result;
    const auto keyboard = byte(0x07f9);
    const auto map_mode = byte(0xda3a), second_count = byte(0x75a8), third_count = byte(0x75ae);
    const auto mouse_enabled = byte(0x07d9);
    if (!mouse_enabled || *mouse_enabled > 1 || !keyboard || *keyboard > 1 || !map_mode || !second_count
        || !third_count) return result;
    if (*mouse_enabled && !*keyboard && (!mouse || mouse->buttons > 3)) return result;
    const auto xlo = byte(0x07da), xhi = byte(0x07db), y = byte(0x07dc);
    if (!xlo || !xhi || !y) return result;
    std::uint16_t pointer_x = static_cast<std::uint16_t>(*xlo | (static_cast<unsigned>(*xhi) << 8U));
    std::uint16_t pointer_y = *y;
    bool fire = false;
    result.effects = {"millennium-map-input-idle-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    if (!*mouse_enabled) {
        // $09fa returns the displayed coordinates with BX=0 while disabled.
    } else if (*keyboard) {
        const auto rlo = byte(0x09f0), rhi = byte(0x09f1), flags = byte(0x41aa);
        const auto first = byte(0x2f23), last = byte(0x2f36);
        const auto xlo_key = byte(0x07de), xhi_key = byte(0x07df);
        const auto ylo_key = byte(0x07e0), yhi_key = byte(0x07e1);
        if (!rlo || !rhi || !flags || !first || !last || !xlo_key || !xhi_key || !ylo_key || !yhi_key)
            return result;
        pointer_x = static_cast<std::uint16_t>(*xlo_key | (static_cast<unsigned>(*xhi_key) << 8U));
        pointer_y = static_cast<std::uint16_t>(*ylo_key | (static_cast<unsigned>(*yhi_key) << 8U));
        const unsigned repeat = *rlo | (static_cast<unsigned>(*rhi) << 8U);
        const auto next_repeat = static_cast<std::uint16_t>(repeat ? repeat - 1U : ((*flags & 3U) ? 0U : 4U));
        if (repeat) {
            // $0a31 combines Space and keypad 5 while the repeat counter runs.
            fire = *first || *last;
        } else {
            // $0a4b samples the direction masks and returns the fire bit in BL.
            unsigned directions = *first ? 0x10U : 0U;
            for (unsigned i = 0; i < 13; ++i) {
                const auto key = byte(static_cast<std::uint16_t>(0x2f31U + i));
                const auto mask = byte(static_cast<std::uint16_t>(0x07ecU + i));
                if (!key || !mask) return result;
                if (*key) directions |= *mask;
            }
            if (directions & 1U) --pointer_y;
            if (directions & 2U) ++pointer_y;
            // $0a9f subtracts one and adds it back on unsigned borrow.
            if ((directions & 4U) && pointer_x) --pointer_x;
            if (directions & 8U) ++pointer_x;
            fire = (directions & 0x10U) != 0;
            const auto word = [&](unsigned offset) -> std::optional<std::uint16_t> {
                const auto lo = byte(offset), hi = byte(offset + 1U);
                if (!lo || !hi) return std::nullopt;
                return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            };
            const auto xmin = word(0x07e2), xmax = word(0x07e4);
            const auto ymin = word(0x07e6), ymax = word(0x07e8);
            if (!xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax) return result;
            pointer_x = std::clamp(pointer_x, *xmin, *xmax);
            pointer_y = std::clamp(pointer_y, *ymin, *ymax);
            for (const auto& [offset, value] : {std::pair{0x07deU, pointer_x}, {0x07e0U, pointer_y}})
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
        }
        result.effects.effects.push_back({1,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x09f0},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, next_repeat});
        for (std::size_t i = 0; i < result.effects.effects.size(); ++i)
            result.effects.effects[i].order = i + 1U;
    } else {
        fire = (mouse->buttons & 1U) != 0;
        const auto xmin = [&]() -> std::optional<std::uint16_t> {
            const auto lo = byte(0x07e2), hi = byte(0x07e3);
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        }();
        const auto word = [&](unsigned offset) -> std::optional<std::uint16_t> {
            const auto lo = byte(offset), hi = byte(offset + 1U);
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        const auto xmax = word(0x07e4), ymin = word(0x07e6), ymax = word(0x07e8);
        if (!xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax) return result;
        // $09fa calls INT 33h function 3 and stores the sampled coordinates.
        for (const auto& [offset, value] : {std::pair{0x07deU, std::clamp(mouse->x, *xmin, *xmax)},
            {0x07e0U, std::clamp(mouse->y, *ymin, *ymax)}})
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    }
    result.checkpoint = sequence;
    result.checkpoint.target_order_map_alias = false;
    // The first SHR tests the left button and jumps to $76cf.
    // The second SHR tests the right button only while both mode
    // flags are clear. The pushed action address follows the same cursor
    // hide and video request path as a left-button action.
    if (fire) {
        const auto lo = byte(0x75aa), hi = byte(0x75ab);
        if (!lo || !hi) return result;
        const auto target = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        if (target == 0x7339 && sequence.target_order_map_alias && byte(0xda1e) == 7 && *map_mode == 0
            && byte(0x07e6) == 8 && byte(0x07e7) == 0
            && byte(0x07e8) == 0xbc && byte(0x07e9) == 0) {
            result.checkpoint.map_navigation = false;
        }
        result.checkpoint.next_instruction = target ? 0x76dc : 0xd3d8;
        result.checkpoint.next_target = target ? 0x0bd7 : 0x7bcb;
        result.checkpoint.cx = target;
        result.checkpoint.target_order_map_alias = sequence.target_order_map_alias && target == 0xb886;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (*mouse_enabled && !*keyboard && (mouse->buttons & 2U) && !*map_mode) {
        const auto busy = byte(0xda30);
        if (!busy) return result;
        if (!*busy) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda1f},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda20},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x12cc});
            result.checkpoint = sequence;
            result.checkpoint.target_order_map_alias = false;
            result.checkpoint.cx = 0x7f75;
            result.checkpoint.next_instruction = 0x76dc;
            result.checkpoint.next_target = 0x0bd7;
            result.accepted = true;
            result.error.clear();
            return result;
        }
    }
    // $75c8 reads the displayed cursor, independently of the coordinates
    // returned by $09fa. Keyboard movement becomes visible after cursor draw.
    const unsigned x = ((static_cast<unsigned>(*xlo) | (static_cast<unsigned>(*xhi) << 8U)) >> 2U) & 0xffU;
    std::optional<unsigned> hit;
    const auto search = [&](unsigned base, unsigned count) {
        for (unsigned i = 0; i < count; ++i) {
            const unsigned record = base + i * 8U;
            if (record > 0xfff8U) return false;
            std::array<std::uint8_t, 4> bounds{};
            for (unsigned j = 0; j < bounds.size(); ++j) {
                const auto v = byte(record + j);
                if (!v) return false;
                bounds[j] = *v;
            }
            if (x >= bounds[0] && x < bounds[1] && *y >= bounds[2] && *y < bounds[3]) {
                hit = record + 4U;
                break;
            }
        }
        return true;
    };
    if (!*map_mode && !search(0x2fbfU, 10)) return result;
    for (const auto& [count, pointer] : {std::pair{*second_count, 0x75a6U}, {*third_count, 0x75acU}}) {
        if (hit || !count) continue;
        const auto lo = byte(pointer), hi = byte(pointer + 1U);
        if (!lo || !hi || !search(*lo | (static_cast<unsigned>(*hi) << 8U), count)) return result;
    }
    const auto previous = byte(0x75a9);
    const auto action = hit ? byte(*hit) : std::optional<std::uint8_t>{0};
    if (!previous || !action || *action == 0xff) return result;
    if (*action != *previous) {
        const auto store = [&](unsigned offset, MemoryTransferElementWidth width, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                width, NativeRuntimeByteOrder::little_endian, value});
        };
        store(0x75a9, MemoryTransferElementWidth::byte, *action);
        std::uint16_t parameter = 0;
        if (hit) {
            const auto context = byte(*hit + 1U), lo = byte(*hit + 2U), hi = byte(*hit + 3U);
            if (!context || !lo || !hi) return result;
            parameter = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            store(0xda13, MemoryTransferElementWidth::byte, *context);
        }
        store(0x75aa, MemoryTransferElementWidth::word, parameter);
        result.checkpoint.ax = 0x2f;
        result.checkpoint.remaining = 1;
        result.checkpoint.map_hover_phase = 1;
        result.checkpoint.next_instruction = 0x769d;
        result.checkpoint.next_target = 0x0666;
    } else {
        result.checkpoint.next_instruction = 0xd3d8;
        result.checkpoint.next_target = 0x7bcb;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult dispatch_millennium_dos_game_state(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Game state dispatch requires an owned index and admitted table entry";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0xd3d5
        || sequence.next_target != 0x7601 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    for (const auto& [start, size] : {std::pair{0xd3d5U, 3U}, {0x7601U, 0x0fU}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    const auto index = byte(0xda1e);
    // The right-reset handler $7f98 tail-jumps to $7728. Its panel
    // initialization and poll clear the selector before the saved
    // $76da return is consumed. $76ef then returns to $d3d8.
    // The following helper starts at $75c8, bounding the pointer table.
    if (!index || *index >= 12) return result;
    const auto entry = static_cast<std::uint16_t>(0x75afU + *index * 2U);
    const auto lo = byte(entry), hi = byte(static_cast<std::uint16_t>(entry + 1U));
    if (!lo || !hi || *lo != game[entry - 0x100U] || *hi != game[entry - 0xffU]) return result;
    result.checkpoint = sequence;
    result.checkpoint.ax = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    result.checkpoint.next_instruction = 0x760f;
    result.checkpoint.next_target = result.checkpoint.ax;
    if (result.checkpoint.next_target == 0xafdd) {
        result.checkpoint.remaining = 0;
        return advance_millennium_dos_map_input_alias(game, result.checkpoint, memory);
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_mouse_poll(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Mouse polling requires an unchanged owned cursor position";
    const bool initial = sequence.next_instruction == 0xd3cf && sequence.next_target == 0x0b5b;
    const bool repeat_poll = sequence.next_instruction == 0xd3d2 && sequence.next_target == 0x0ebb;
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || (!initial && !repeat_poll)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, size] : {std::pair{0xd3cfU, 9U}, {0x0b5bU, 0x0cU},
        {0x0ebbU, 0x1fU}, {0x09faU, 0x51U}, {0x0a4bU, 0x98U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    const auto keyboard = byte(0x07f9);
    auto x = word(0x07de), y = word(0x07e0);
    const auto drawn_x = word(0x07da), drawn_y = word(0x07dc);
    if (!keyboard || *keyboard > 1 || !x || !y || !drawn_x || !drawn_y
        || (initial && ((*x >> 1U) != *drawn_x || *y != *drawn_y))) return result;
    if (!*keyboard) {
        if (!mouse || mouse->buttons > 3) return result;
        const auto xmin = word(0x07e2), xmax = word(0x07e4);
        const auto ymin = word(0x07e6), ymax = word(0x07e8);
        if (!xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax) return result;
        const auto next_x = std::clamp(mouse->x, *xmin, *xmax);
        const auto next_y = std::clamp(mouse->y, *ymin, *ymax);
        if (repeat_poll && ((next_x >> 1U) != *drawn_x || next_y != *drawn_y)) {
            // $0ebb compares the half-resolution cursor position before
            // calling the video setup and toggling the saved cursor twice.
            result.effects = {"millennium-mouse-position-" + std::to_string(sequence.generation)
                + "-" + std::to_string(memory.revision()), true, {}};
            for (const auto& [offset, value] : {std::pair{0x07deU, next_x}, {0x07e0U, next_y}})
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
            result.checkpoint = sequence;
            result.checkpoint.next_instruction = 0x0ecd;
            result.checkpoint.next_target = 0x0124;
            result.accepted = true;
            result.error.clear();
            return result;
        }
    }
    if (*keyboard) {
        const auto repeat = word(0x09f0);
        if (!repeat) return result;
        std::uint16_t next_repeat;
        if (*repeat) next_repeat = static_cast<std::uint16_t>(*repeat - 1U);
        else {
            const auto flags = byte(0x41aa), first = byte(0x2f23);
            const auto xmin = word(0x07e2), xmax = word(0x07e4);
            const auto ymin = word(0x07e6), ymax = word(0x07e8);
            if (!flags || !first || !xmin || !xmax || !ymin || !ymax
                || *xmin > *xmax || *ymin > *ymax) return result;
            next_repeat = (*flags & 3U) ? 0 : 4;
            unsigned directions = *first ? 0x10U : 0U;
            for (unsigned i = 0; i < 13; ++i) {
                const auto key = byte(static_cast<std::uint16_t>(0x2f31U + i));
                const auto mask = byte(static_cast<std::uint16_t>(0x07ecU + i));
                if (!key || !mask) return result;
                if (*key) directions |= *mask;
            }
            auto next_x = *x, next_y = *y;
            if (directions & 1U) --next_y;
            if (directions & 2U) ++next_y;
            if ((directions & 4U) && next_x) --next_x;
            if (directions & 8U) ++next_x;
            x = std::clamp(next_x, *xmin, *xmax);
            y = std::clamp(next_y, *ymin, *ymax);
        }
        result.effects = {"millennium-mouse-poll-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x09f0},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            next_repeat}}};
        if (repeat_poll && ((*x >> 1U) != *drawn_x || *y != *drawn_y)) {
            for (const auto& [offset, value] : {std::pair{0x07deU, *x}, {0x07e0U, *y}})
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
            result.checkpoint = sequence;
            result.checkpoint.next_instruction = 0x0ecd;
            result.checkpoint.next_target = 0x0124;
            result.accepted = true;
            result.error.clear();
            return result;
        }
    }
    // Sensitivity function $0f has no guest-visible output used here.
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = 0xd3d5;
    result.checkpoint.next_target = 0x7601;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosCursorResult draw_millennium_dos_status_cursor(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosCursorResult result;
    result.error = "Cursor requires owned mode code, input and display";
    const bool initialize = sequence.next_instruction == 0xd3cc && sequence.next_target == 0x0ea4;
    const bool move = sequence.next_instruction == 0xd40c && sequence.next_target == 0x76f0;
    const bool pointer_move = sequence.next_instruction == 0x0ecd && sequence.next_target == 0x0124;
    const bool f4_select_hide = sequence.f4_cancel_phase == 4 && sequence.next_instruction == 0xba98
        && sequence.next_target == 0x4d36;
    const bool f4_hide = sequence.f4_cancel_phase == 1 && sequence.next_instruction == 0x9ebf
        && sequence.next_target == 0x0bd7;
    const bool research_hide = sequence.map_research_list && sequence.research_list_selection_phase == 1
        && sequence.next_instruction == 0x9ebf && sequence.next_target == 0x0bd7;
    const bool target_hide = sequence.target_list_active && sequence.next_instruction == 0xb075
        && sequence.next_target == 0x9ebc;
    // The Research panel wrapper uses the cursor ABI at $7fcd/$7fd0.
    // Its caller is distinct from the map's $76dc cursor invocation.
    const bool panel_hide = sequence.map_research_panel && sequence.next_instruction == 0x76dc
        && sequence.next_target == 0x0bd7 && sequence.cx == 0x7fb0;
    const bool active_status_hide = sequence.status_update_dispatch && sequence.next_instruction == 0xa352
        && sequence.next_target == 0x0bd7;
    const bool hide = (sequence.next_instruction == 0x76dc && sequence.next_target == 0x0bd7) || target_hide
        || f4_hide || f4_select_hide || research_hide || active_status_hide;
    const bool analysis_show = sequence.map_analysis_panel && sequence.analysis_phase == 9
        && sequence.next_instruction == 0x7f72 && sequence.next_target == 0x0bdf;
    const bool energy_show = sequence.map_energy_panel && sequence.energy_phase == 9
        && sequence.energy_number_stage == 8 && sequence.next_instruction == 0x8439
        && sequence.next_target == 0x0bdf;
    const bool planet_show = sequence.map_planet_panel && sequence.planet_decimal_field == 2
        && sequence.next_instruction == 0x8514 && sequence.next_target == 0x0bdf;
    const bool resource_show = sequence.map_resource_panel && sequence.resource_phase == 4
        && sequence.next_instruction == 0x8230 && sequence.next_target == 0x0bdf;
    const bool panel_show = sequence.map_research_panel && sequence.next_instruction == 0x76ec
        && sequence.next_target == 0x0bdf;
    const bool slot_show = sequence.file_slot_redraw_phase == 8
        && sequence.next_instruction == 0x74a7 && sequence.next_target == 0x0bdf;
    const bool file_confirm_show = sequence.cx == 0x74c7
        && sequence.next_instruction == 0x74e1 && sequence.next_target == 0x0bdf;
    const bool show = slot_show || file_confirm_show || (sequence.map_navigation && (energy_show || analysis_show || planet_show || resource_show
        || (sequence.next_instruction == 0x76ec && sequence.next_target == 0x0bdf)));
    result.error += " ip=" + std::to_string(sequence.next_instruction)
        + " video_segment=" + std::to_string(sequence.status_video_segment)
        + " mode=" + std::to_string(vga.current_mode);
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || (!initialize && !move && !pointer_move && !hide && !show)
        || sequence.status_video_segment != 0xa000
        || vga.generation != sequence.generation || !vga.function_zero_complete
        || (vga.current_mode != 0x0e && vga.current_mode != 0x13) || vga.original_bios_observed
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    const bool mcga = vga.current_mode == 0x13;
    if (!mcga && ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff)) return result;
    const auto cs = sequence.game_segment;
    const auto byte = [&](unsigned offset) -> std::optional<std::uint8_t> {
        if (offset > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(offset));
    };
    const auto word = [&](unsigned offset) -> std::optional<std::uint16_t> {
        const auto lo = byte(offset), hi = byte(offset + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto show_byte = [&](unsigned offset) {
        const auto value = byte(offset);
        return value ? std::to_string(*value) : std::string("unknown");
    };
    const auto show_return = [&](MillenniumDosPostGxSequenceCheckpoint& next) {
        if (slot_show) {
            next.file_slot_redraw_phase = 9;
            next.next_instruction = 0x74aa;
            next.next_target = 0;
        } else if (energy_show) {
            // $8439 tail-jumps to cursor show. Its RET consumes the $76e9
            // continuation saved by $76da, after the energy action target.
            next.map_energy_panel = false;
            next.energy_phase = next.energy_number_stage = 0;
            next.next_instruction = 0x76e9; next.next_target = 0x0b76;
        } else if (file_confirm_show) {
            next.map_navigation = true;
            next.next_instruction = 0x76e9; next.next_target = 0x0b76;
        } else if (planet_show || resource_show) {
            // $8514 tail-jumps to cursor show. Its RET consumes $76e9.
            next.next_instruction = 0x76e9; next.next_target = 0x0b76;
        } else if (analysis_show) {
            next.analysis_phase = 10;
            next.next_instruction = 0x76e9; next.next_target = 0x0b76;
        } else if (sequence.secondary_list_active) {
            next.next_instruction = 0x760f; next.next_target = 0x9fe1;
            next.ax = 0x9fe1;
        } else {
            if (sequence.map_analysis_panel && sequence.analysis_phase == 11) next.analysis_phase = 12;
            next.next_instruction = 0x76ef; next.next_target = 0;
        }
    };
    result.error += " game_mode=" + show_byte(0xda05) + " mouse=" + show_byte(0x07d9)
        + " keyboard=" + show_byte(0x07f9) + " visible=" + show_byte(0x07d8)
        + " screen=" + (word(0x0107) ? std::to_string(*word(0x0107)) : std::string("unknown"));
    for (const auto& [start, size] : {std::pair{0xd3ccU, 3U}, {0x0ea4U, 0x16U},
        {0x0ae3U, 0x1aU}, {0x0ef7U, 9U}, {0x0bdfU, 0x72U},
        {0x09faU, 0x12U}, {0x0a0cU, 0xd7U}, {0x04efU, 0x2aU},
        {0x0caaU, 10U}, {0x0d68U, 0xc1U}}) {
        for (unsigned i = 0; i < size; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return result;
    }
    if (move) {
        for (const auto& [start, size] : {std::pair{0xd3ffU, 0x0dU}, {0x76f0U, 0x2dU}, {0x0bd7U, 8U}})
            for (unsigned i = 0; i < size; ++i)
                if (byte(start + i) != game[start - 0x100U + i]) return result;
    }
    if (pointer_move)
        for (unsigned i = 0; i < 0x0dU; ++i)
            if (byte(0x0ecdU + i) != game[0x0dcdU + i]) return result;
    if (byte(0xda05) != (mcga ? 1 : 4) || byte(0x07d9) != 1 || word(0x0107) != 0xa000) return result;
    if (show && !slot_show) {
        if (file_confirm_show) {
            for (const auto& [start, count] : {std::pair{0x74cdU,0x17U},{0x75f3U,0x0bU}})
                for (unsigned i=0;i<count;++i)
                    if (byte(start+i)!=game[start-0x100U+i]) return result;
            if (word(0x75a6)!=0x74e4 || byte(0xda1e)!=0 || byte(0x75a9)!=0 || word(0x75aa)!=0)
                return result;
        } else for (unsigned i = 0; i < (panel_show ? 8U : 7U); ++i) {
            const unsigned start = panel_show ? 0x8142U : 0x76ecU;
            if (byte(start + i) != game[start - 0x100U + i]) return result;
        }
        if (analysis_show)
            for (unsigned i = 0; i < 3; ++i)
                if (byte(0x7f72U + i) != game[0x7f72U - 0x100U + i]) return result;
        if (energy_show)
            for (const auto& [start, count] : {std::pair{0x8439U, 3U}, {0x834eU, 0x1bU},
                     {0x76d7U, 0x19U}})
                for (unsigned i = 0; i < count; ++i)
                    if (byte(start + i) != game[start - 0x100U + i]) return result;
        if (planet_show) {
            for (const auto& [start, count] : {std::pair{0x8506U, 0x11U}, {0x843cU, 6U},
                     {0x76d7U, 0x19U}})
                for (unsigned i = 0; i < count; ++i)
                    if (byte(start + i) != game[start - 0x100U + i]) return result;
            if (byte(0x75a9) != 0 || word(0x75aa) != 0x843c) return result;
        }
        if (resource_show) {
            for (unsigned i = 0; i < 0x26; ++i)
                if (byte(0x820dU + i) != game[0x810dU + i]) return result;
            if (byte(0x75a9) != 0 || (word(0x75aa) != 0x8180 && word(0x75aa) != 0x8233
                    && word(0x75aa) != 0x833c)) return result;
        }
        if (energy_show && (byte(0x75a9) != 0 || word(0x75aa) != 0x834e))
            return result;
    }
    if (show) {
        if (slot_show)
            for (unsigned i = 0; i < 0x0a; ++i)
                if (byte(0x74a1U + i) != game[0x74a1U - 0x100U + i]) return result;
        const auto visible = byte(0x07d8);
        if (!visible || *visible > 1 || word(0x07d6) != 0x08ea) return result;
        if (*visible) {
            // $0bdf returns immediately for an already visible cursor.
            result.checkpoint = sequence;
            show_return(result.checkpoint);
            result.accepted = true; result.error.clear();
            return result;
        }
    }
    if (hide) {
        for (const auto& [start, size] : {std::pair{active_status_hide ? 0xa34fU : panel_hide ? 0x7fcdU : target_hide ? 0xb075U : f4_select_hide ? 0x4d36U : (f4_hide || research_hide) ? 0x9ebcU : 0x76cfU,
                 active_status_hide ? 0x19U : panel_hide ? 0x0cU : target_hide ? 3U : f4_select_hide ? 5U : (f4_hide || research_hide) ? 0x12U : 0x20U}, {0x0bd7U, 8U}})
            for (unsigned i = 0; i < size; ++i)
                if (byte(start + i) != game[start - 0x100U + i]) return result;
        const auto visible = byte(0x07d8);
        if (!visible || *visible > 1 || (!sequence.cx && !active_status_hide)) return result;
        if (!*visible) {
            // $0bde returns immediately when the cursor is already hidden.
            result.checkpoint = sequence;
            result.checkpoint.next_instruction = active_status_hide ? 0xa355 : target_hide ? 0x9ec2 : f4_select_hide ? 0x4d3a : (f4_hide || research_hide) ? 0x9ec2 : 0x76e5;
            result.checkpoint.next_target = active_status_hide ? 0x0b0c : target_hide ? 0x0b0c : f4_select_hide ? 0x0bd7 : (f4_hide || research_hide) ? 0x0b0c : 0xd104;
            result.accepted = true;
            result.error.clear();
            return result;
        }
        const auto old_x = word(0x07da), old_y = word(0x07dc);
        if (!old_x || !old_y) return result;
        if (mcga) {
            const auto dest = static_cast<unsigned>(*old_y) * 320U + *old_x;
            if (dest + 15U * 320U + 7U > 0xffffU) return result;
            result.effects = {"millennium-mcga-cursor-hide-" + std::to_string(sequence.generation)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto store = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::little_endian, value});
            };
            for (unsigned row = 0; row < 16; ++row)
                for (unsigned col = 0; col < 8; ++col) {
                    const auto saved = byte(0x07faU + row * 8U + col);
                    if (!saved) return result;
                    store(0xa000, static_cast<std::uint16_t>(dest + row * 320U + col), *saved);
                }
            store(cs, 0x07d8, 0);
            result.checkpoint = sequence;
            result.checkpoint.next_instruction = active_status_hide ? 0xa355 : (target_hide || research_hide) ? 0x9ec2 : 0x76e5;
            result.checkpoint.next_target = active_status_hide ? 0x0b0c : (target_hide || research_hide) ? 0x0b0c : 0xd104;
            result.accepted = true; result.error.clear();
            return result;
        }
        const unsigned dest = static_cast<unsigned>(*old_y) * 80U + (*old_x >> 2U);
        if (dest + 15U * 80U + 2U >= 0x10000U) return result;
        result.effects = {"millennium-status-cursor-hide-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned row = 0; row < 16; ++row)
                for (unsigned col = 0; col < 3; ++col) {
                    const auto saved = byte(0x07faU + plane * 48U + row * 3U + col);
                    if (!saved) return result;
                    result.effects.effects.push_back({result.effects.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), dest + row * 80U + col},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *saved});
                }
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = active_status_hide ? 0xa355 : target_hide ? 0x9ec2 : f4_select_hide ? 0x4d3a : (f4_hide || research_hide) ? 0x9ec2 : 0x76e5;
        result.checkpoint.next_target = active_status_hide ? 0x0b0c : target_hide ? 0x0b0c : f4_select_hide ? 0x0bd7 : (f4_hide || research_hide) ? 0x0b0c : 0xd104;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return result;
    unsigned x = 300, y = 80;
    if (show) {
        if (*keyboard) {
            const auto saved_x = word(0x07de), saved_y = word(0x07e0);
            if (!saved_x || !saved_y) return result;
            x = *saved_x; y = *saved_y;
        } else {
            // $0a0c obtains mouse coordinates through INT 33h function 3.
            if (!mouse || mouse->buttons > 3) return result;
            x = mouse->x; y = mouse->y;
        }
    }
    if (pointer_move) {
        const auto pointer_x = word(0x07de), pointer_y = word(0x07e0);
        const auto visible = byte(0x07d8);
        if (!pointer_x || !pointer_y || !visible || *visible > 1) return result;
        x = *pointer_x;
        y = *pointer_y;
    }
    if (move) {
        const auto left = byte(sequence.si), right = byte(static_cast<unsigned>(sequence.si) + 1U);
        const auto top = byte(static_cast<unsigned>(sequence.si) + 2U), bottom = byte(static_cast<unsigned>(sequence.si) + 3U);
        if (!left || !right || !top || !bottom || *right < *left || *bottom < *top
            || sequence.si < 0x2fbf || sequence.si > 0x3007 || (sequence.si - 0x2fbfU) % 8U
            || byte(0x07d8) != 1) return result;
        x = static_cast<unsigned>(*left) * 8U + (static_cast<unsigned>(*right - *left) * 8U) / 2U;
        y = static_cast<unsigned>(*top) + (*bottom - *top) / 2U;
    }
    std::optional<std::uint16_t> repeat;
    bool keyboard_sampled = false;
    if (*keyboard && !pointer_move) {
        repeat = word(0x09f0);
        if (!repeat) return result;
        if (move) {
            // Moving to a function-key rectangle requires no held direction.
            if (byte(0x2f23) != 0) return result;
            for (unsigned i = 0; i < 13; ++i) if (byte(0x2f31U + i) != 0) return result;
        }
        if (!*repeat) {
            keyboard_sampled = true;
            const auto flags = byte(0x41aa), first = byte(0x2f23);
            if (!flags || !first) return result;
            repeat = (*flags & 3U) ? 0 : 4;
            unsigned directions = *first ? 0x10U : 0U;
            for (unsigned i = 0; i < 13; ++i) {
                const auto key = byte(0x2f31U + i), mask = byte(0x07ecU + i);
                if (!key || !mask) return result;
                if (*key) directions |= *mask;
            }
            if (directions & 1U) --y;
            if (directions & 2U) ++y;
            if ((directions & 4U) && x) --x;
            if (directions & 8U) ++x;
        } else {
            --*repeat;
        }
    }
    const auto xmin = word(0x07e2), xmax = word(0x07e4), ymin = word(0x07e6), ymax = word(0x07e8);
    if (!xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax) return result;
    if (!show || !*keyboard || keyboard_sampled) {
        x = std::clamp(x, static_cast<unsigned>(*xmin), static_cast<unsigned>(*xmax));
        y = std::clamp(y, static_cast<unsigned>(*ymin), static_cast<unsigned>(*ymax));
    }
    const unsigned half_x = x >> 1U;
    if (mcga) {
        const bool hidden_pointer_move = pointer_move && byte(0x07d8) == 0;
        const auto dest = y * 320U + half_x;
        if (dest + 15U * 320U + 7U > 0xffffU) return result;
        std::map<NativeRuntimeLocation, std::uint8_t> pixels;
        result.effects = {"millennium-mcga-cursor-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U, loc, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto screen = [](unsigned offset) {
            return NativeRuntimeLocation{NativeRuntimeAddressSpace::dos_segmented, 0xa000, offset};
        };
        const auto prior = [&](unsigned offset) -> std::optional<std::uint8_t> {
            const auto loc = screen(offset);
            const auto found = pixels.find(loc);
            return found == pixels.end() ? memory.read_dos_owned_byte(0xa000, static_cast<std::uint16_t>(offset))
                                         : std::optional<std::uint8_t>{found->second};
        };
        if (move || (pointer_move && !hidden_pointer_move)) {
            const auto old_x = word(0x07da), old_y = word(0x07dc);
            if (!old_x || !old_y) return result;
            const unsigned old = *old_y * 320U + *old_x;
            if (old + 15U * 320U + 7U > 0xffffU) return result;
            for (unsigned row = 0; row < 16; ++row)
                for (unsigned col = 0; col < 8; ++col) {
                    const auto saved = byte(0x07faU + row * 8U + col);
                    if (!saved) return result;
                    pixels[screen(old + row * 320U + col)] = *saved;
                }
        }
        for (unsigned row = 0; row < 16; ++row)
            for (unsigned col = 0; col < 8; ++col) {
                const auto offset = dest + row * 320U + col;
                const auto old = prior(offset), ink = byte(0x08eaU + row * 8U + col);
                if (!old || !ink) return result;
                store({NativeRuntimeAddressSpace::dos_segmented, cs, 0x07faU + row * 8U + col},
                    MemoryTransferElementWidth::byte, *old);
                pixels[screen(offset)] = *ink ? *ink : *old;
            }
        // $0ecd calls $0be7 twice. A hidden cursor is drawn and then
        // restored at the new position. Only the saved background survives.
        if (!hidden_pointer_move)
            for (const auto& [loc, value] : pixels) store(loc, MemoryTransferElementWidth::byte, value);
        const auto dos_word = [&](unsigned offset, unsigned value) {
            store({NativeRuntimeAddressSpace::dos_segmented, cs, offset}, MemoryTransferElementWidth::word,
                static_cast<std::uint16_t>(value));
        };
        if (repeat) dos_word(0x09f0, *repeat);
        dos_word(0x07de, x); dos_word(0x07e0, y);
        dos_word(0x07da, half_x); dos_word(0x07dc, y); dos_word(0x07d6, 0x08ea);
        store({NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d8}, MemoryTransferElementWidth::byte,
            hidden_pointer_move ? 0 : 1);
        store({NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d9}, MemoryTransferElementWidth::byte, 1);
        result.checkpoint = sequence;
        if (show) show_return(result.checkpoint);
        else {
            result.checkpoint.next_instruction = move || pointer_move ? 0xd3d2 : 0xd3cf;
            result.checkpoint.next_target = move || pointer_move ? 0x0ebb : 0x0b5b;
        }
        result.accepted = true; result.error.clear();
        return result;
    }
    const unsigned dest = y * 80U + (half_x >> 2U);
    if (dest + 15U * 80U + 2U >= 0x10000U) return result;
    const unsigned shift = (half_x & 3U) * 2U;
    result.effects = {"millennium-status-cursor-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto store = [&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U, loc, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos_word = [&](unsigned offset, unsigned value) {
        store({NativeRuntimeAddressSpace::dos_segmented, cs, offset}, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(value));
    };
    std::map<NativeRuntimeLocation, std::uint8_t> screen;
    const bool hidden_pointer_move = pointer_move && byte(0x07d8) == 0;
    if (move || (pointer_move && !hidden_pointer_move)) {
        const auto old_x = word(0x07da), old_y = word(0x07dc);
        if (!old_x || !old_y) return result;
        const unsigned old_dest = static_cast<unsigned>(*old_y) * 80U + (*old_x >> 2U);
        if (old_dest + 15U * 80U + 2U >= 0x10000U) return result;
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned row = 0; row < 16; ++row)
                for (unsigned col = 0; col < 3; ++col) {
                    const auto saved = byte(0x07faU + plane * 48U + row * 3U + col);
                    if (!saved) return result;
                    screen[{NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                        old_dest + row * 80U + col}] = *saved;
                }
    }
    for (unsigned plane = 0; plane < 4; ++plane) {
        for (unsigned row = 0; row < 16; ++row) {
            const unsigned offset = dest + row * 80U;
            // The plane loop restores SI before drawing each plane.
            const auto image = word(0x09a2U + row * 2U);
            const auto mask = word(0x09c2U + row * 2U);
            if (!image || !mask) return result;
            std::uint16_t m = *mask, bits = *image;
            std::uint8_t mt = 0xff, bt = 0;
            for (unsigned s = 0; s < shift; ++s) {
                const auto mc = m & 1U, bc = bits & 1U;
                m = static_cast<std::uint16_t>((m >> 1U) | 0x8000U);
                bits >>= 1U;
                mt = static_cast<std::uint8_t>((mt >> 1U) | (mc << 7U));
                bt = static_cast<std::uint8_t>((bt >> 1U) | (bc << 7U));
            }
            m = static_cast<std::uint16_t>((m << 8U) | (m >> 8U));
            bits = static_cast<std::uint16_t>((bits << 8U) | (bits >> 8U));
            for (unsigned col = 0; col < 3; ++col) {
                const NativeRuntimeLocation loc{NativeRuntimeAddressSpace::ega_planar,
                    static_cast<std::uint16_t>(plane), offset + col};
                const auto found = screen.find(loc);
                const auto prior = found == screen.end() ? memory.read_byte(loc) : std::optional{found->second};
                if (!prior) return result;
                const auto saved = 0x07faU + plane * 48U + row * 3U + col;
                store({NativeRuntimeAddressSpace::dos_segmented, cs, saved}, MemoryTransferElementWidth::byte, *prior);
                const auto keep = col == 2 ? mt : static_cast<std::uint8_t>(m >> (col * 8U));
                const auto ink = col == 2 ? bt : static_cast<std::uint8_t>(bits >> (col * 8U));
                screen[loc] = static_cast<std::uint8_t>((*prior & keep) | ink);
            }
        }
    }
    // $0ecd calls $0be7 twice. With a hidden cursor the first call saves
    // and draws at the new location and the second restores those same
    // bytes. No final aperture writes survive the pair.
    if (!hidden_pointer_move)
        for (const auto& [loc, value] : screen) store(loc, MemoryTransferElementWidth::byte, value);
    if (repeat) dos_word(0x09f0, *repeat);
    dos_word(0x07de, x); dos_word(0x07e0, y);
    dos_word(0x07da, half_x); dos_word(0x07dc, y);
    dos_word(0x07d6, 0x08ea); dos_word(0x07ea, half_x & 3U);
    store({NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d8}, MemoryTransferElementWidth::byte,
        hidden_pointer_move ? 0 : 1);
    store({NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d9}, MemoryTransferElementWidth::byte, 1);
    result.checkpoint = sequence;
    if (show) show_return(result.checkpoint);
    else {
        result.checkpoint.next_instruction = move || pointer_move ? 0xd3d2 : 0xd3cf;
        result.checkpoint.next_target = move || pointer_move ? 0x0ebb : 0x0b5b;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_mouse_bounds(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Mouse bounds require owned caller and driver wrapper code";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || (sequence.next_instruction != 0xa355 && sequence.next_instruction != 0xd3c9 && sequence.next_instruction != 0x777f
            && sequence.next_instruction != 0x7f88)
        || sequence.next_target != 0x0b0c || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const bool panel = sequence.next_instruction == 0x777f;
    const bool right = sequence.next_instruction == 0x7f88;
    const bool active = sequence.status_update_dispatch && sequence.next_instruction == 0xa355;
    if (sequence.next_instruction == 0xa355 && !active) return result;
    for (const auto& [start, size] : {std::pair{active ? 0xa352U : right ? 0x7f88U : panel ? 0x777fU : 0xd3c9U, 3U}, {0x0b0cU, 0x2fU}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    // INT $33 functions 8 and 7 set the logical vertical and horizontal
    // limits. Their return registers are unused by this caller.
    result.effects = {"millennium-mouse-bounds-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [offset, value] : {std::pair{0x07e6U, 8U}, {0x07e8U, 0xbcU},
        {0x07e2U, 0U}, {0x07e4U, 0x270U}})
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = active ? 0xa358 : right ? 0x7f8b : panel ? 0x7782 : 0xd3cc;
    result.checkpoint.next_target = active ? 0xacfe : right ? 0 : panel ? 0x09fa : 0x0ea4;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_status_panel_poll(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::optional<MillenniumDosMouseState> host_mouse) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status panel poll requires owned mouse or keyboard state";
    const bool panel = sequence.next_instruction == 0x7782;
    const bool caller = sequence.next_instruction == 0x6fa2;
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || (!panel && !caller)
        || sequence.next_target != 0x09fa || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, size] : {std::pair{0x7782U, 8U}, {0x09faU, 0x51U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    if (caller)
        for (unsigned i = 0; i < 0x10U; ++i)
            if (byte(static_cast<std::uint16_t>(0x6f9aU + i)) != game[0x6e9aU + i])
                return result;
    const auto mouse = byte(0x07d9);
    if (!mouse || *mouse > 1) return result;
    std::uint16_t bx = 0;
    std::optional<std::uint16_t> x, y;
    result.effects = {"millennium-panel-poll-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    if (!*mouse) {
        x = word(0x07da);
        y = word(0x07dc);
    } else {
        const auto keyboard = byte(0x07f9);
        if (!keyboard || *keyboard > 1) return result;
        if (!*keyboard) {
            if (!host_mouse || host_mouse->buttons > 3) return result;
            const auto xmin = word(0x07e2), xmax = word(0x07e4);
            const auto ymin = word(0x07e6), ymax = word(0x07e8);
            if (!xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax)
                return result;
            x = std::clamp(host_mouse->x, *xmin, *xmax);
            y = std::clamp(host_mouse->y, *ymin, *ymax);
            bx = host_mouse->buttons;
            for (const auto& [offset, value] : {std::pair{0x07deU, *x}, {0x07e0U, *y}})
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
        } else {
            const auto repeat = word(0x09f0);
            const auto first = byte(0x2f23);
            x = word(0x07de);
            y = word(0x07e0);
            if (!repeat || !first || !x || !y) return result;
            std::uint16_t next_repeat;
            if (*repeat) {
                const auto last = byte(0x2f36);
                if (!last) return result;
                bx = (*first | *last) ? 1 : 0;
                next_repeat = static_cast<std::uint16_t>(*repeat - 1U);
            } else {
                for (unsigned i = 0; i < 0x98U; ++i)
                    if (byte(static_cast<std::uint16_t>(0x0a4bU + i)) != game[0x094bU + i])
                        return result;
                const auto flags = byte(0x41aa);
                const auto xmin = word(0x07e2), xmax = word(0x07e4);
                const auto ymin = word(0x07e6), ymax = word(0x07e8);
                if (!flags || !xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax)
                    return result;
                next_repeat = (*flags & 3U) ? 0 : 4;
                unsigned directions = *first ? 0x10U : 0U;
                for (unsigned i = 0; i < 13; ++i) {
                    const auto key = byte(static_cast<std::uint16_t>(0x2f31U + i));
                    const auto mask = byte(static_cast<std::uint16_t>(0x07ecU + i));
                    if (!key || !mask) return result;
                    if (*key) directions |= *mask;
                }
                auto next_x = *x, next_y = *y;
                if (directions & 1U) --next_y;
                if (directions & 2U) ++next_y;
                if ((directions & 4U) && next_x) --next_x;
                if (directions & 8U) ++next_x;
                bx = (directions >> 4U) & 1U;
                x = std::clamp(next_x, *xmin, *xmax);
                y = std::clamp(next_y, *ymin, *ymax);
                for (const auto& [offset, value] : {std::pair{0x07deU, *x}, {0x07e0U, *y}})
                    result.effects.effects.push_back({result.effects.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
            }
            result.effects.effects.insert(result.effects.effects.begin(), {1,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x09f0},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                next_repeat});
            for (std::size_t i = 0; i < result.effects.effects.size(); ++i)
                result.effects.effects[i].order = i + 1U;
        }
    }
    if (!x || !y) return result;
    result.checkpoint = sequence;
    result.checkpoint.cx = *x;
    result.checkpoint.dx = *y;
    // SHR BL,1 sets carry from bit zero, then JB repeats the poll.
    result.checkpoint.next_instruction = bx & 1U ? sequence.next_instruction : panel ? 0x7789 : 0x6fa9;
    result.checkpoint.next_target = bx & 1U ? 0x09fa : 0;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult return_millennium_dos_status_panel(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status panel return requires the owned first-function caller";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x7789
        || sequence.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (const auto& [start, size] : {std::pair{0x6f9aU, 0x10U}, {0x777fU, 0x0bU}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    result.checkpoint = sequence;
    if (!sequence.map_navigation)
        result.checkpoint.status_action_return = true;
    result.checkpoint.next_instruction = sequence.map_navigation ? 0x76e9 : 0x6fa2;
    result.checkpoint.next_target = sequence.map_navigation ? 0x0b76 : 0x09fa;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult finish_millennium_dos_status_action(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status action return requires the owned hidden-cursor release path";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.status_action_return
        || sequence.next_instruction != 0x6fa9 || sequence.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    for (const auto& [start, size] : {std::pair{0x6f9aU, 0x10U}, {0x76e9U, 7U},
             {0x0b76U, 0x27U}, {0x0bdfU, 8U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return result;
    // The pushed $76e9 continuation waits for release before calling $0bdf.
    // The nonzero panel selector can already have shown the cursor at $7771.
    // $0bdf returns immediately for that owned visible state.
    const auto visible = byte(0x07d8);
    if (!visible || *visible > 1) return result;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return result;
    bool held = false;
    if (*keyboard) {
        const auto first = byte(0x2f36), second = byte(0x2f23);
        if (!first || !second) return result;
        held = *first || *second;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return result;
        held = mouse->buttons != 0;
    }
    result.checkpoint = sequence;
    if (!held) {
        result.checkpoint.next_instruction = 0x76ef;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult return_millennium_dos_status_action(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status action requires the owned game-state dispatch caller";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || (!sequence.status_action_return && !sequence.map_navigation)
        || sequence.next_instruction != 0x76ef || sequence.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    for (const auto& [start, size] : {std::pair{0xd3d5U, 3U}, {0x7601U, 15U},
             {0x7610U, 10U}, {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return result;
    const auto index = byte(0xda1e);
    if (!index || *index >= 12) return result;
    const auto entry = static_cast<std::uint16_t>(0x75afU + *index * 2U);
    // $7617 tail-jumps to $76cf. A completed F4 action changes the
    // *next* dispatch index to 9, while the saved return still points
    // back to $d3d8. The dispatch table no longer describes the caller.
    const bool f4_return = sequence.map_navigation
        && sequence.f4_draw.call == MillenniumDosF4DrawCall::complete && *index == 9;
    const bool research_return = sequence.map_navigation && sequence.map_research_list
        && sequence.f4_draw.call == MillenniumDosF4DrawCall::complete && *index == 1;
    // The panel can change the next dispatch index. Its saved return still
    // belongs to the $d3d5 call, after the $8142 action clear.
    const bool research_panel_return = sequence.map_navigation && sequence.map_research_panel
        && byte(0x75a9) == 0;
    if (research_panel_return) {
        for (const auto& [start, count] : {std::pair{0x7fcdU, 0x10U}, {0x8142U, 8U},
                 {0x76e9U, 7U}, {0x76cfU, 0x21U}, {0xd3d5U, 6U}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                    return result;
    }
    const bool command_queue_return = sequence.map_navigation && sequence.cx == 0x6faa
        && *index == 8 && byte(0x75a9) == 0 && byte(0x75aa) == 0 && byte(0x75ab) == 0
        && byte(0x75bf) == 0x41 && byte(0x75c0) == 0x70;
    // $7617 dispatches $7f75 directly on right-click. $7f8b clears
    // the list, $7728 redraws the global panel and $787a clears
    // the map index. The saved $d3d5 caller still returns via $76ef.
    // The global redraw may leave the dispatch index or the handler in CX.
    const bool f9_return = sequence.map_navigation && (sequence.cx == 0x0a || sequence.cx == 7
            || sequence.cx == 0x7339)
        && !sequence.map_function_nine && *index == 7
        && byte(0xda13) == 8 && byte(0xda30) == 0 && byte(0x75a9) == 0x38
        && byte(0x75aa) == 0x39 && byte(0x75ab) == 0x73
        && (sequence.cx == 7 || sequence.cx == 0x7339
            || (byte(0x75a6) == 0x95 && byte(0x75a7) == 0x5b && byte(0x75a8) == 2))
        && byte(0x07e6) == 8 && byte(0x07e7) == 0 && byte(0x07e8) == 0xbc && byte(0x07e9) == 0;
    // F10 can redraw the global panel and change the dispatch index while
    // the original $76cf caller is still on the stack.
    const bool f10_global_return = sequence.map_navigation && !sequence.map_function_ten
        && sequence.cx == 7 && *index == 7 && byte(0x75aa) == 0x84 && byte(0x75ab) == 0x73
        && byte(0x07e6) == 8 && byte(0x07e7) == 0 && byte(0x07e8) == 0xbc && byte(0x07e9) == 0;
    if (f10_global_return) {
        for (const auto& [start, count] : {std::pair{0x7384U, 0x48U}, {0x76cfU, 0x21U},
                 {0x7610U, 0x0aU}, {0xd3d5U, 6U}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    }
    if (f9_return) {
        for (const auto& [start, count] : {std::pair{0x7339U, 0x48U}, {0x737eU, 6U},
                 {0x73ccU, 0x20U}, {0xd3d5U, 6U}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    }
    const bool right_reset_return = sequence.map_navigation
        && (!sequence.cx || (sequence.cx == 0x0a && !sequence.map_function_nine
            && byte(0x75aa) == 0x39 && byte(0x75ab) == 0x73)) && *index == 7
        && (byte(0xda13) == 0 || (sequence.cx == 0x0a && byte(0xda13) == 8))
        && byte(0xda30) == 0 && byte(0x75a9) == 0
        && ((!sequence.cx && byte(0x75aa) == 0 && byte(0x75ab) == 0)
            || (sequence.cx == 0x0a && byte(0x75aa) == 0x39 && byte(0x75ab) == 0x73))
        && byte(0x75a6) == 0x0f && byte(0x75a7) == 0x30 && byte(0x75a8) == 7
        && byte(0x07e6) == 8 && byte(0x07e7) == 0 && byte(0x07e8) == 0xbc && byte(0x07e9) == 0;
    if (right_reset_return) {
        for (const auto& [start, count] : {std::pair{0x7f75U, 0x23U}, {0x7728U, 0x67U},
                 {0x76cfU, 0x31U}, {0x7610U, 0x0aU}, {0xd3d5U, 6U}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    }
    if (research_panel_return || right_reset_return || f9_return || f10_global_return ? false : f4_return ? (byte(entry) != 0x77 || byte(entry + 1U) != 0xba)
        : research_return ? (byte(entry) != 0xce || byte(entry + 1U) != 0x9e)
        : !command_queue_return && (byte(entry) != 0x10 || byte(entry + 1U) != 0x76)) return result;
    if (sequence.map_planet_panel && (byte(0x75a9) != 0 || byte(0x75aa) != 0x3c
            || byte(0x75ab) != 0x84 || sequence.planet_decimal_field != 2)) return result;
    if (sequence.map_resource_panel && (byte(0x75a9) != 0
            || !((byte(0x75aa) == 0x80 && byte(0x75ab) == 0x81)
                || (byte(0x75aa) == 0x33 && byte(0x75ab) == 0x82)
                || (byte(0x75aa) == 0x3c && byte(0x75ab) == 0x83)) || sequence.resource_phase != 4)) return result;
    // $7617 jumps to $76cf. Its saved $76e9 continuation ends at
    // $76ef, whose return address was pushed by the call at $d3d5.
    result.checkpoint = sequence;
    result.checkpoint.status_action_return = false;
    result.checkpoint.map_navigation = false;
    if (right_reset_return || f9_return) {
        result.checkpoint.remaining = 0;
        result.checkpoint.target_order_map_alias = false;
        result.checkpoint.cx = 0;
    }
    if (sequence.map_research_panel) {
        // $8142 clears only the action byte. The saved return through
        // $76ef does not dereference the callback pointer at $75aa.
        if (byte(0x75a9) != 0) return {};
        result.checkpoint.map_research_panel = false;
    }
    if (sequence.map_resource_panel) {
        result.checkpoint.map_resource_panel = false;
        result.checkpoint.resource_phase = result.checkpoint.resource_row = result.checkpoint.resource_stage = 0;
        result.checkpoint.resource_glyph = result.checkpoint.resource_format = result.checkpoint.resource_foreground = 0;
        result.checkpoint.resource_drawn = {}; result.checkpoint.resource_background = {};
        result.checkpoint.resource_status_index = result.checkpoint.resource_status_drawn = 0;
        result.checkpoint.resource_status_foreground = 0; result.checkpoint.resource_status_background.clear();
    }
    if (sequence.map_planet_panel) {
        result.checkpoint.map_planet_panel = false;
        result.checkpoint.planet_decimal_field = 0;
        result.checkpoint.planet_indexed_drawn = {};
        result.checkpoint.planet_life_index = 0;
        result.checkpoint.planet_indexed_background = {};
        result.checkpoint.planet_indexed_second_background = {};
        result.checkpoint.planet_text_phase = result.checkpoint.planet_label = result.checkpoint.planet_glyph = 0;
        result.checkpoint.planet_drawn = {};
        result.checkpoint.planet_background = {};
    }
    if (sequence.map_analysis_panel && sequence.analysis_phase == 12) {
        result.checkpoint.map_analysis_panel = false;
        result.checkpoint.analysis_phase = 0;
        result.checkpoint.analysis_research = false;
        result.checkpoint.analysis_background = {};
        result.checkpoint.analysis_drawn = {};
    }
    result.checkpoint.next_instruction = 0xd3d8;
    result.checkpoint.next_target = 0x7bcb;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_panel_decoration(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::span<const std::uint8_t> driver,
    const std::uint16_t driver_segment) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Panel decoration requires owned graphics setup and the installed colour driver";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x7771
        || sequence.next_target != 0x4d36 || sequence.ax != 0x1f || !driver_segment
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(segment, offset), hi = byte(segment, offset + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = sequence.game_segment;
    for (const auto& [start, size] : {std::pair{0x7771U, 3U}, {0x4d36U, 0x40U},
        {0x06cfU, 0x0cU}, {0x0131U, 13U}, {0x4e17U, 0x38U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(cs, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return result;
    if (byte(cs, 0x07d8) != 0 || byte(cs, 0xda05) != 4
        || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment) return result;
    constexpr std::uint16_t table = 0x4982U + 0x1fU * 12U;
    for (unsigned i = 0; i < 12; ++i)
        if (byte(cs, static_cast<std::uint16_t>(table + i)) != game[table - 0x100U + i])
            return result;
    const auto colour = word(cs, table + 8U), border = word(cs, table + 10U);
    if (!colour || *colour > 15 || !border || *border) return result;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto handler = session.profile().handler_offsets[5];
        if (handler >= driver.size()) return result;
        for (unsigned i = 0; i < 17 && handler + i < driver.size(); ++i)
            if (byte(driver_segment, static_cast<std::uint16_t>(handler + i)) != driver[handler + i])
                return result;
        const auto outcome = session.observe_call({1, driver_segment, handler, 5,
            static_cast<std::uint8_t>(*colour), 0, 0, 0});
        result.effects = {"millennium-panel-decoration-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t segment, std::uint16_t offset,
                               MemoryTransferElementWidth width, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        store(cs, 0x011f, MemoryTransferElementWidth::byte, *colour);
        for (const auto& write : outcome.writes)
            store(write.segment, write.offset, write.width_bytes == 1
                ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, write.value);
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = 0x4e17;
        result.checkpoint.next_target = 0;
        result.accepted = true;
        result.error.clear();
    } catch (const std::exception&) {
        return result;
    }
    return result;
}

MillenniumDosPostGxSequenceResult render_millennium_dos_panel_rectangle(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::span<const std::uint8_t> driver,
    const std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Panel rectangle requires the owned aligned EGA geometry";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x4e17
        || sequence.next_target || !driver_segment || vga.generation != sequence.generation
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    try { static_cast<void>(parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return result; }
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(segment, offset), hi = byte(segment, offset + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = sequence.game_segment;
    if (word(0, 0x0244) != 0 || word(0, 0x0246) != driver_segment || byte(cs, 0x07d8) != 0
        || byte(cs, 0xda05) != 4 || byte(cs, 0x4d28) != 7 || byte(cs, 0x4d2a) != 15)
        return result;
    for (const auto& [start, count] : {std::pair{0x4e17U, 0x38U}, {0x04d8U, 0x16U},
        {0x0498U, 0x20U}, {0x4af6U, 12U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return result;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
        {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U},
        {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(driver_segment, static_cast<std::uint16_t>(start + i)) != driver[start + i])
                return result;
    const auto y = word(cs, 0x4af6), x = word(cs, 0x4af8);
    const auto height = word(cs, 0x4afa), width = word(cs, 0x4afc);
    if (y != 158 || x != 24 || height != 26 || width != 256
        || word(driver_segment, 0x0082) != 0 || word(driver_segment, 0x0084) != 0
        || word(driver_segment, 0x0086) != 199 || word(driver_segment, 0x0088) != 319
        || byte(driver_segment, 0x0099) != 7 || !byte(driver_segment, 0x008d))
        return result;
    // $4e17 expands the table rectangle by four pixels on each edge.
    // Function $0c patterns the area, then function $07 overwrites the
    // complete aligned rectangle with colour 7. Every output byte is known.
    result.effects = {"millennium-panel-rectangle-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto store = [&](NativeRuntimeLocation location, MemoryTransferElementWidth width,
                           std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U, location, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [offset, value] : {std::pair{0x4d20U, 154U}, {0x4d22U, 20U},
             {0x4d24U, 34U}, {0x4d26U, 264U}})
        store({NativeRuntimeAddressSpace::dos_segmented, cs, offset}, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>(value));
    for (const auto& [offset, value] : {std::pair{0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}})
        store({NativeRuntimeAddressSpace::dos_segmented, cs, offset}, MemoryTransferElementWidth::byte,
            static_cast<std::uint16_t>(value));
    store({NativeRuntimeAddressSpace::dos_segmented, driver_segment, 0x008d},
        MemoryTransferElementWidth::byte, 0);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 154; row < 188; ++row)
            for (unsigned col = 5; col < 71; ++col)
                store({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                    row * 80U + col}, MemoryTransferElementWidth::byte, plane < 3 ? 255 : 0);
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = 0x7774;
    result.checkpoint.next_target = 0;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_panel_decoration_stream(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Panel decoration stream requires the owned caller";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x7774
        || sequence.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (unsigned i = 0; i < 0x0bU; ++i)
        if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x7774U + i))
            != game[0x7674U + i]) return result;
    return begin_status_panel_stream(game, sequence, memory, 0x15c, 3);
}

MillenniumDosPostGxSequenceResult finish_millennium_dos_status_sprite_restore(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status sprite restoration requires the owned hidden-cursor return";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.status_sprite_restore_phase != 3
        || sequence.next_instruction != 0x6bea || sequence.next_target != 0x0eea
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) { return memory.read_dos_owned_byte(sequence.game_segment, offset); };
    for (const auto& [start, size] : {std::pair{0x6beaU, 8U}, {0x0eeaU, 0x16U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    const bool selector_three_mcga = sequence.status_update_dispatch && !sequence.status_update_selector_one
        && byte(0xda1d) == 3 && byte(0xda05) == 1;
    if ((!selector_three_mcga && byte(0x0eda) != 0) || byte(0x07d8) != 0 || byte(0x07d9) != 0) return result;
    result.effects = {"millennium-status-sprite-restore-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x07d9},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    result.checkpoint = sequence;
    auto& next = result.checkpoint;
    next.si = sequence.status_sprite_restore_si;
    next.status_sprite_restore_phase = 0;
    next.status_sprite_restore_si = 0;
    if (sequence.status_update_selector_one) {
        // $6bc2 returns to $7b75 before the $86d0 timer call.
        next.status_sprite_restore_phase = 4;
        next.next_instruction = 0x7b75;
        next.next_target = 0x6bc2;
    } else {
        next.next_instruction = sequence.status_update_dispatch ? 0x7be2 : 0xd3c6;
        next.next_target = sequence.status_update_dispatch ? 0 : 0x11a4;
    }
    if (!sequence.status_update_dispatch) next.ax = 0xffff;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_status_input(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const bool eon_mouse_present) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status input requires the owned reset and selector state";
    const bool reset = sequence.next_instruction == 0x7b82 && sequence.next_target == 0x6bc2;
    const bool selector = sequence.next_instruction == 0xd3c6 && sequence.next_target == 0x11a4;
    const bool selector_one = sequence.next_instruction == 0x7b75 && sequence.next_target == 0x6bc2
        && sequence.status_update_dispatch && sequence.status_update_selector_one
        && !sequence.status_sprite_restore_phase;
    if ((!reset && !selector && !selector_one) || !sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !eon_mouse_present || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto read = [&](std::uint16_t offset) { return memory.read_dos_owned_byte(sequence.game_segment, offset); };
    for (const auto& [start, size] : {std::pair{0x7b82U, 4U}, {0x6bc2U, 8U}, {0xd3b4U, 0x12U},
        {0x09e4U, 6U}, {0x11a4U, 0x1eU}})
        for (unsigned i = 0; i < size; ++i)
            if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    if (selector_one)
        for (unsigned i = 0; i < 10; ++i)
            if (read(static_cast<std::uint16_t>(0x7b75U + i)) != game[0x7a75U + i]) return result;
    const auto mouse_gate = read(0xda09);
    if (!mouse_gate || *mouse_gate > 1) return result;
    result.checkpoint = sequence;
    if (reset || selector_one) {
        if (*mouse_gate != 0) {
            // The caller's saved registers are restored by the balanced
            // PUSH/POP sequence at $6bca..$6bf1. Keep them symbolic.
            for (const auto& [start, size] : {std::pair{0x6bcaU, 0x28U}, {0x0edbU, 0x0fU}, {0x0eeaU, 0x16U}}) {
                for (unsigned i = 0; i < size; ++i)
                    if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                        return result;
            }
            const auto lo = read(0xda07), hi = read(0xda08);
            if (!lo || !hi || read(0x07d8) != 0) return result;
            result.checkpoint.status_sprite_restore_phase = 1;
            result.checkpoint.status_sprite_restore_si = sequence.si;
            result.checkpoint.si = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            result.checkpoint.next_instruction = 0x6bca;
            result.checkpoint.next_target = 0;
            result.checkpoint.ax = static_cast<std::uint16_t>(
                (sequence.ax & 0xff00U) | *mouse_gate);
            result.accepted = true;
            result.error.clear();
            return result;
        }
        if (selector_one) return result;
        if (sequence.status_update_dispatch) {
            result.checkpoint.next_instruction = 0x7be2;
            result.checkpoint.next_target = 0;
            result.accepted = true;
            result.error.clear();
            return result;
        }
        // Eon's logical mouse reset reports two buttons, as in the title host.
        result.checkpoint.ax = 0xffff;
        result.checkpoint.next_instruction = 0xd3c6;
        result.checkpoint.next_target = 0x11a4;
    } else {
        const auto flag = read(0x07f9);
        if (!flag) return result;
        const auto toggled = static_cast<std::uint8_t>(*flag ^ 1U);
        result.effects = {"millennium-status-input-selector-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x07f9},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, toggled}}};
        result.checkpoint.ax = static_cast<std::uint16_t>(*flag ? 0x018e : 0x018f);
        result.checkpoint.next_instruction = 0x11b7;
        result.checkpoint.next_target = 0x0666;
        result.checkpoint.remaining = 1;
        result.checkpoint.status_input_stream = true;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosStatusAnimationCallResult prepare_millennium_dos_status_animation(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosStatusAnimationCallResult result;
    result.error = "Status animation requires owned table code and records";
    const bool dispatched = sequence.next_instruction == 0x7be1
        && (sequence.next_target == 0x7b7f || sequence.next_target == 0x7b72);
    const bool selector_one = dispatched && sequence.next_target == 0x7b72;
    const bool first = (sequence.next_instruction == 0xd3b1 && sequence.next_target == 0x7b7f) || dispatched;
    const bool second = sequence.next_instruction == 0x61a9 && !sequence.next_target;
    if ((!first && !second) || !sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto read = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    if (dispatched) {
        const auto entry = selector_one ? 0x7bc5U : 0x7bc7U;
        if (read(0xda1d) != (selector_one ? 1 : 2) || read(static_cast<std::uint16_t>(entry))
                != (selector_one ? 0x72 : 0x7f) || read(static_cast<std::uint16_t>(entry + 1U)) != 0x7b)
            return result;
        for (unsigned i = 0; i < 0x17U; ++i)
            if (read(static_cast<std::uint16_t>(0x7bcbU + i)) != game[0x7acbU + i])
                return result;
        if (selector_one)
            for (unsigned i = 0; i < 13; ++i)
                if (read(static_cast<std::uint16_t>(0x7b72U + i)) != game[0x7a72U + i])
                    return result;
    }
    for (const auto& [start, size] : {std::pair{0x7b7fU, 6U}, {0x61a6U, 6U}, {0x619eU, 8U},
        {0x6189U, 0x15U}, {0x6178U, 0x11U}, {0x6baaU, 0x18U}})
        for (unsigned i = 0; i < size; ++i)
            if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    if (first) {
        result.effects = {"millennium-status-animation-copy-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        for (unsigned i = 0; i < 0xa0U; ++i) {
            const auto value = read(static_cast<std::uint16_t>(0x5fe6U + i));
            if (!value) return result;
            result.effects.effects.push_back({i + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x6092U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
        }
    }
    auto& out = result.checkpoint;
    out.generation = sequence.generation;
    out.game_segment = out.ds = out.saved_ds = sequence.game_segment;
    out.ax = sequence.ax;
    out.status_animation_phase = first ? 1 : 2;
    out.status_update_dispatch = dispatched || sequence.status_update_dispatch;
    out.status_update_selector_one = selector_one || sequence.status_update_selector_one;
    out.si = first ? 0x5fac : 0x5f9a;
    out.bx = first ? 0x600a : 0x5fe6;
    out.cx = first ? 29 : 9;
    out.next_call = first ? 0x6196 : 0x6184;
    result.accepted = true;
    result.error.clear();
    return result;
}

std::optional<MillenniumDosMcgaStatusGeometry> millennium_dos_mcga_status_geometry(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || (sequence.calendar_display_active
            ? (!sequence.status_update_dispatch || sequence.next_instruction != 0x4f3b)
            : ((sequence.map_function_five || sequence.busy_bulletin_active)
                ? sequence.next_instruction != 0xbe2b : sequence.next_instruction != 0xd3ae))
        || sequence.next_target != 0x52f9 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    const unsigned caller = sequence.calendar_display_active ? 0x4f38U : 0xd3aeU;
    for (const auto& [start, size] : {std::pair{caller, 3U}, {0x52f9U, 0x24U}, {0x540fU, 0x45U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return std::nullopt;
    if (byte(0xda05) != 1) return std::nullopt;
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto x = word(0x52c1), y = word(0x52c3), segment = word(0x0107);
    if (!x || !y || !segment) return std::nullopt;
    return MillenniumDosMcgaStatusGeometry{
        static_cast<std::uint16_t>(static_cast<unsigned>(*y) * 0x140U + *x), *segment};
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_status_setup(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const std::span<const std::uint8_t> sound_driver,
    const std::uint16_t sound_segment, const std::span<const std::uint8_t> video_driver,
    const std::uint16_t video_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status setup requires admitted video and sound state";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || (sequence.calendar_display_active
            ? (!sequence.status_update_dispatch || sequence.next_instruction != 0x4f3b)
            : ((sequence.map_function_five || sequence.busy_bulletin_active)
                ? sequence.next_instruction != 0xbe2b : sequence.next_instruction != 0xd3ae))
        || sequence.next_target != 0x52f9 || !sound_segment || !video_segment
        || vga.generation != sequence.generation || !vga.function_zero_complete
        || (vga.current_mode != 0x0e && vga.current_mode != 0x13) || vga.original_bios_observed
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(sound_driver)) != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1"
        || to_hex(sha256(video_driver)) != (vga.current_mode == 0x13
            ? "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228"
            : "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a")) return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, size] : {std::pair{0x52f9U, 0x24U}, {0xd0c9U, 0x5fU},
        {0xcfd4U, 9U}, {0xcf8fU, 0x10U}, {0x0edbU, 0x0fU}, {0x0bd7U, 8U},
        {0x0498U, 0x20U}, {0x540fU, 0x45U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    if (sequence.map_function_five || sequence.busy_bulletin_active) for (unsigned i = 0; i < 6; ++i)
        if (byte(static_cast<std::uint16_t>(0xbe28U + i)) != game[0xbe28U - 0x100U + i]) return result;
    if (sequence.calendar_display_active) {
        for (const auto& [start, size] : {std::pair{0x4f26U, 0x1fU}, {0x7be2U, 0x18U}})
            for (unsigned i = 0; i < size; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
        if (byte(0xda1b) != 1 || byte(0xda03) != 1) return result;
    }
    const auto matches_driver = [&](std::uint16_t segment, std::span<const std::uint8_t> driver,
                                    unsigned start, unsigned size) {
        if (start + size > driver.size()) return false;
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(start + i)) != driver[start + i])
                return false;
        return true;
    };
    const auto mode = byte(0xda05), disabled = byte(0x0121), playing = byte(0x07d8);
    const auto sound = word(0xd0c7), x = word(0x52c1), y = word(0x52c3), es = word(0x0107);
    const bool mcga = vga.current_mode == 0x13;
    if ((!mcga && (!matches_driver(video_segment, video_driver, 0x0127, 3)
            || !matches_driver(video_segment, video_driver, 0x0d37, 13)))
        || !mode || *mode != (mcga ? 1 : 4) || !disabled
        || !playing || *playing > 1 || (*playing && !(mcga && sequence.calendar_display_active))
        || !sound || *sound
        || !x || !y || !es) return result;
    if (*playing) {
        // The MCGA cursor has a saved 8 by 16 background and an ink mask.
        const auto cursor_x = word(0x07da), cursor_y = word(0x07dc);
        if (!cursor_x || !cursor_y || *cursor_x > 312 || *cursor_y > 184) return result;
        for (unsigned i = 0; i < 128; ++i)
            if (!byte(0x07faU + i) || !byte(0x08eaU + i)) return result;
    }
    const auto mcga_geometry = mcga ? millennium_dos_mcga_status_geometry(game, sequence, memory)
                                    : std::optional<MillenniumDosMcgaStatusGeometry>{};
    if (mcga && !mcga_geometry) return result;
    if (!*disabled) {
        // SIBM function $10 returns AX=0 without touching device state.
        if (!matches_driver(sound_segment, sound_driver, 0, 0x14)
            || !matches_driver(sound_segment, sound_driver, 0x40, 2)
            || !matches_driver(sound_segment, sound_driver, 0xb33, 4)
            || sound_driver[0x40] != 0x33 || sound_driver[0x41] != 0x0b) return result;
        try {
            if (mcga) {
                if (!matches_driver(video_segment, video_driver, 0x0127, 3)
                    || !matches_driver(video_segment, video_driver, 0x0908, 10)) return result;
                const auto flag = memory.read_dos_owned_byte(video_segment, 0x01e5);
                if (!flag || *flag) return result;
                MillenniumDosVideoFunction13InterruptSession retrace(
                    video_driver, MillenniumDosVideoDriverKind::mcga, video_segment);
                retrace.observe_interrupt_request({1, 0x0127, 0x0013, 0x0129, sequence.game_segment, 0x0202});
                retrace.observe_port_read({2, 0x0908, 0x03da, 0});
                retrace.observe_port_read({3, 0x090d, 0x03da, 8});
                retrace.observe_mcga_postlude_byte({4, 0x001a, video_segment, 0x01e5, *flag});
                retrace.execute_iret(5, 0x0020);
                if (!retrace.outcome()) return result;
            } else {
            MillenniumDosVideoFunction13InterruptSession retrace(
                video_driver, MillenniumDosVideoDriverKind::ega640, video_segment);
            retrace.observe_interrupt_request({1, 0x0127, 0x0013, 0x0129, sequence.game_segment, 0x0202});
            // Eon's virtual display supplies a clear/set retrace pair.
            retrace.observe_port_read({2, 0x0d3a, 0x03da, 0});
            retrace.observe_port_read({3, 0x0d3f, 0x03da, 8});
            retrace.execute_iret(4, 0x0012);
            }
        } catch (const std::exception&) { return result; }
    }
    result.effects = {"millennium-status-setup-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t offset, MemoryTransferElementWidth width, std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0xd0c7, MemoryTransferElementWidth::word, 0);
    for (const auto offset : {0x0eda, 0x07d9, 0x4f07}) put(static_cast<std::uint16_t>(offset), MemoryTransferElementWidth::byte, 0);
    for (const auto offset : {0xda02, 0x011e}) put(static_cast<std::uint16_t>(offset), MemoryTransferElementWidth::byte, 0x0f);
    if (!mcga) put(0x540e, MemoryTransferElementWidth::byte, *x & 3U);
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = 0x531d;
    result.checkpoint.next_target = 0;
    result.checkpoint.status_destination = mcga ? mcga_geometry->destination
        : static_cast<std::uint16_t>(*y * 80U + (*x >> 2U));
    result.checkpoint.status_pixel_shift = static_cast<std::uint8_t>(*x & 3U);
    result.checkpoint.status_video_segment = *es;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult render_millennium_dos_status(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Status drawing requires owned glyphs, coordinates and destination bytes";
    if (!sequence.generation || !sequence.game_segment || !sequence.status_video_segment
        || !sequence.eon_owned || sequence.original_execution_observed
        || sequence.next_instruction != 0x531d || sequence.next_target
        || vga.generation != sequence.generation || !vga.function_zero_complete
        || (vga.current_mode != 0x0e && vga.current_mode != 0x13) || vga.original_bios_observed
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto cs = sequence.game_segment;
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(segment, offset), hi = byte(segment, static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    result.error = "Status drawing code differs from owned image";
    for (const auto& [start, size] : {std::pair{0x531dU, 0xf1U}, {0x540fU, 0x45U},
        {0x5480U, 0x79U}, {0x5505U, 0x5dU}, {0x0eeaU, 0x15U}, {0x0498U, 0x20U},
        {0xd3aeU, 6U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(cs, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                result.error += " at " + std::to_string(start + i);
                return result;
            }
    const auto mode = byte(cs, 0xda05), saved = byte(cs, 0x0eda);
    const auto a = byte(cs, 0xda14), b = byte(cs, 0xda15), c = byte(cs, 0xda16), index = byte(cs, 0xda17);
    const auto number = word(cs, 0xda18), names = word(cs, 0x0116);
    result.error = "Status drawing state is not owned";
    if (!mode || !((*mode == 4 && vga.current_mode == 0x0e)
            || (*mode == 1 && vga.current_mode == 0x13))
        || !saved || *saved || !a || !b || !c || !index || !number || !names) {
        result.error += " mode=" + std::to_string(mode.value_or(255))
            + " saved=" + std::to_string(saved.value_or(255))
            + " index=" + std::to_string(index.value_or(255));
        return result;
    }
    const auto name_pointer = word(*names, static_cast<std::uint16_t>((0x1a2U + *index) * 2U));
    result.error = "Status drawing name pointer is not owned";
    if (!name_pointer || *name_pointer > 0xfffdU) return result;
    const auto name = word(*names, *name_pointer);
    const auto suffix = byte(*names, static_cast<std::uint16_t>(*name_pointer + 2U));
    if (!name || !suffix) return result;
    result.error = "Status drawing destination or glyph is not owned";
    const std::array<std::uint8_t, 14> glyphs{
        static_cast<std::uint8_t>(*a / 10U), static_cast<std::uint8_t>(*a % 10U), 0x23,
        static_cast<std::uint8_t>(*b / 10U), static_cast<std::uint8_t>(*b % 10U),
        static_cast<std::uint8_t>(*c / 10U), static_cast<std::uint8_t>(*c % 10U),
        static_cast<std::uint8_t>(*name - 0x37U), static_cast<std::uint8_t>((*name >> 8U) - 0x37U),
        static_cast<std::uint8_t>(*suffix - 0x37U), static_cast<std::uint8_t>(*number / 1000U),
        static_cast<std::uint8_t>((*number % 1000U) / 100U),
        static_cast<std::uint8_t>((*number % 100U) / 10U), static_cast<std::uint8_t>(*number % 10U)};
    if (*mode == 1) {
        std::map<NativeRuntimeLocation, std::uint8_t> pixels;
        for (unsigned n = 0; n < glyphs.size(); ++n) {
            const auto x = word(cs, static_cast<std::uint16_t>(0x52c1U + n * 4U));
            const auto y = word(cs, static_cast<std::uint16_t>(0x52c3U + n * 4U));
            if (!x || !y) return result;
            const auto dest = static_cast<std::uint16_t>(*y * 320U + *x);
            if (!n && dest != sequence.status_destination) return result;
            for (unsigned row = 0; row < 7; ++row) {
                const auto source = 0x4fcdU + static_cast<unsigned>(glyphs[n]) * 7U + row;
                const auto address = static_cast<unsigned>(dest) + row * 320U;
                if (source > 0xffffU || address + 6U > 0xffffU) return result;
                const auto bits = byte(cs, static_cast<std::uint16_t>(source));
                if (!bits) return result;
                for (unsigned col = 0; col < 7; ++col)
                    pixels[{NativeRuntimeAddressSpace::dos_segmented, sequence.status_video_segment,
                        address + col}] = (*bits & (0x80U >> col)) ? 0x0c : 0;
            }
        }
        result.effects = {"millennium-mcga-status-draw-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        if (sequence.calendar_display_active && byte(cs, 0x07d8) == 1) {
            const auto cx = word(cs, 0x07da), cy = word(cs, 0x07dc);
            if (!cx || !cy || *cx > 312 || *cy > 184) return result;
            const unsigned origin = *cy * 320U + *cx;
            for (unsigned row = 0; row < 16; ++row) for (unsigned col = 0; col < 8; ++col) {
                const unsigned index = row * 8U + col;
                const NativeRuntimeLocation loc{NativeRuntimeAddressSpace::dos_segmented,
                    sequence.status_video_segment, origin + row * 320U + col};
                const auto found = pixels.find(loc);
                if (found == pixels.end()) continue;
                const auto ink = byte(cs, 0x08eaU + index);
                if (!ink || !byte(cs, 0x07faU + index)) return result;
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, cs, 0x07faU + index},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, found->second});
                if (*ink) found->second = *ink;
            }
        }
        for (const auto& [loc, value] : pixels)
            result.effects.effects.push_back({result.effects.effects.size() + 1U, loc,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        for (const auto offset : {0x4f07U, 0x07d9U})
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1});
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = sequence.calendar_display_active ? 0x4f3b
            : (sequence.map_function_five || sequence.busy_bulletin_active) ? 0xbe2b : 0xd3b1;
        result.checkpoint.next_target = sequence.calendar_display_active ? 0
            : (sequence.map_function_five || sequence.busy_bulletin_active) ? 0xbeaf : 0x7b7f;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    const bool aperture = sequence.status_video_segment == 0xa000;
    if (aperture) {
        constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 4U) | (1U << 5U) | (1U << 8U);
        const auto& gc = vga.ega_mode_graphics_controller_registers;
        if ((vga.ega_mode_graphics_controller_known_mask & required) != required
            || gc[1] || gc[3] || gc[4] > 3 || (gc[5] & 0x0bU) || gc[8] != 0xff
            || !(vga.ega_sequencer_known_mask & 4U) || vga.ega_sequencer_registers[2] != 0x0f) {
            result.error = "Status drawing EGA registers differ: mask="
                + std::to_string(vga.ega_mode_graphics_controller_known_mask)
                + " gc=" + std::to_string(gc[1]) + "/" + std::to_string(gc[3]) + "/"
                + std::to_string(gc[4]) + "/" + std::to_string(gc[5]) + "/" + std::to_string(gc[8])
                + " seq=" + std::to_string(vga.ega_sequencer_registers[2]);
            return result;
        }
    } else {
        // Keep the off-screen destination separate from the code and name segments.
        const auto overlaps = [](std::uint16_t lhs, std::uint16_t rhs) {
            const auto l = static_cast<unsigned>(lhs) * 16U, r = static_cast<unsigned>(rhs) * 16U;
            return l < r + 0x10000U && r < l + 0x10000U;
        };
        if (overlaps(sequence.status_video_segment, cs) || overlaps(sequence.status_video_segment, *names)) {
            result.error = "Status drawing buffer overlaps code or names: video="
                + std::to_string(sequence.status_video_segment) + " code=" + std::to_string(cs)
                + " names=" + std::to_string(*names);
            return result;
        }
    }
    std::map<NativeRuntimeLocation, std::uint8_t> pending;
    const auto location = [&](unsigned plane, std::uint16_t offset) -> NativeRuntimeLocation {
        if (aperture) return {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), offset};
        return {NativeRuntimeAddressSpace::dos_segmented, sequence.status_video_segment, offset};
    };
    const auto pixel = [&](std::uint16_t offset) -> std::optional<std::uint8_t> {
        // $54e1 reads the selected EGA read-map plane before $54ef
        // writes the masked word to every enabled plane.
        const auto plane = aperture ? vga.ega_mode_graphics_controller_registers[4] : 0U;
        const auto loc = location(plane, offset);
        const auto found = pending.find(loc);
        if (found != pending.end()) return found->second;
        return aperture ? memory.read_byte(loc) : byte(sequence.status_video_segment, offset);
    };
    const auto store_pixel = [&](std::uint16_t offset, std::uint8_t value) {
        for (unsigned plane = 0; plane < (aperture ? 4U : 1U); ++plane) pending[location(plane, offset)] = value;
    };
    std::uint8_t last_shift = 0;
    for (unsigned n = 0; n < glyphs.size(); ++n) {
        const auto x = word(cs, static_cast<std::uint16_t>(0x52c1U + n * 4U));
        const auto y = word(cs, static_cast<std::uint16_t>(0x52c3U + n * 4U));
        if (!x || !y) { result.error = "Status drawing coordinates are not owned"; return result; }
        const auto dest = static_cast<std::uint16_t>(*y * 80U + (*x >> 2U));
        last_shift = static_cast<std::uint8_t>(*x & 3U);
        if (!n && (dest != sequence.status_destination || last_shift != sequence.status_pixel_shift)) {
            result.error = "Status drawing initial geometry differs: actual=" + std::to_string(dest)
                + "/" + std::to_string(last_shift) + " expected=" + std::to_string(sequence.status_destination)
                + "/" + std::to_string(sequence.status_pixel_shift);
            return result;
        }
        const auto mask_address = static_cast<std::uint16_t>(0x54f9U + last_shift * 3U);
        const auto mask = word(cs, mask_address);
        const auto tail_mask = byte(cs, static_cast<std::uint16_t>(mask_address + 2U));
            if (!mask || !tail_mask) { result.error = "Status drawing mask is not owned"; return result; }
        for (unsigned row = 0; row < 7; ++row) {
            const auto source_offset = 0x50c9U + static_cast<unsigned>(glyphs[n]) * 14U + row * 2U;
            if (source_offset > 0xfffeU) return result;
            const auto source = word(cs, static_cast<std::uint16_t>(source_offset));
            const auto address = static_cast<unsigned>(dest) + row * 0x50U;
            if (!source || address > 0xfffdU) {
                result.error = "Status drawing glyph is not owned: glyph=" + std::to_string(glyphs[n])
                    + " offset=" + std::to_string(source_offset);
                return result;
            }
            auto bits = *source;
            std::uint8_t tail = 0;
            for (unsigned shift = 0; shift < last_shift * 2U; ++shift) {
                const auto carry = static_cast<std::uint8_t>(bits & 1U);
                bits >>= 1U;
                tail = static_cast<std::uint8_t>((tail >> 1U) | (carry << 7U));
            }
            bits = static_cast<std::uint16_t>((bits << 8U) | (bits >> 8U));
            const auto lo = pixel(static_cast<std::uint16_t>(address));
            const auto hi = pixel(static_cast<std::uint16_t>(address + 1U));
            const auto end = pixel(static_cast<std::uint16_t>(address + 2U));
            if (!lo || !hi || !end) {
                result.error = "Status drawing framebuffer is not owned: offset=" + std::to_string(address);
                return result;
            }
            const auto prior = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            const auto value = static_cast<std::uint16_t>((prior & *mask) | bits);
            store_pixel(static_cast<std::uint16_t>(address), static_cast<std::uint8_t>(value));
            store_pixel(static_cast<std::uint16_t>(address + 1U), static_cast<std::uint8_t>(value >> 8U));
            if (tail) store_pixel(static_cast<std::uint16_t>(address + 2U), static_cast<std::uint8_t>((*end & *tail_mask) | tail));
        }
    }
    result.effects = {"millennium-status-draw-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [loc, value] : pending)
        result.effects.effects.push_back({result.effects.effects.size() + 1U, loc,
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    for (const auto& [offset, value] : {std::pair{0x540eU, last_shift}, {0x4f07U, std::uint8_t{1}},
        {0x07d9U, std::uint8_t{1}}})
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, offset}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = sequence.calendar_display_active ? 0x4f3b
        : (sequence.map_function_five || sequence.busy_bulletin_active) ? 0xbe2b : 0xd3b1;
    result.checkpoint.next_target = sequence.calendar_display_active ? 0
        : (sequence.map_function_five || sequence.busy_bulletin_active) ? 0xbeaf : 0x7b7f;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult resume_millennium_dos_post_gx_caller(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Post-GX caller return lacks admitted code";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x799a
        || sequence.next_target || sequence.remaining || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (const auto& [start, size] : {std::pair{0x799aU, 2U}, {0x799cU, 4U}, {0xd3abU, 6U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    // The enclosing caller sets DS to CS before calling $799c. The two
    // near returns resume at $d3ae; its next callee initializes AX itself.
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = sequence.status_sprite_restore_phase == 3 ? 0x6bea
        : sequence.map_high_navigation ? 0x7a89
        : sequence.map_function_nine ? 0x737e : sequence.map_function_ten ? 0x73c9 : sequence.map_navigation ? 0x76e9
        : 0xd3ae;
    result.checkpoint.next_target = sequence.status_sprite_restore_phase == 3 ? 0x0eea
        : sequence.map_high_navigation ? 0
        : sequence.map_function_nine ? 0x4124 : sequence.map_function_ten ? 0x4140 : sequence.map_navigation ? 0x0b76
        : 0x52f9;
    result.checkpoint.helper_segment = 0;
    result.checkpoint.helper_offset = 0;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult finish_millennium_dos_post_gx_special_layout(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Special layout return lacks owned code";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x5dd1
        || sequence.next_target || sequence.special_text_remaining || sequence.special_text_phase
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (const auto& [start, size] : {std::pair{0x5dd1U, 1U}, {0x7997U, 3U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = 0x799a;
    result.checkpoint.special_text_index = 0;
    result.checkpoint.special_text_segment = 0;
    result.checkpoint.special_text_offset = 0;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult enter_millennium_dos_post_gx_special_text(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Special text entry lacks owned code or stream";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_target != 0x05f1
        || !sequence.special_text_remaining || !sequence.helper_segment
        || (sequence.special_text_phase != 1 && sequence.special_text_phase != 2)
        || sequence.next_instruction != (sequence.special_text_phase == 1 ? 0x5dc2 : 0x5dc7)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    for (const auto& [start, size] : {std::pair{0x05f1U, 6U}, {0x5dc2U, 0x0fU}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return result;
    if (!memory.read_dos_owned_byte(sequence.helper_segment, sequence.helper_offset)) return result;
    result.effects = {"millennium-special-text-entry-" + std::to_string(sequence.generation)
        + "-" + std::to_string(sequence.special_text_index) + "-" + std::to_string(sequence.special_text_phase)
        + "-" + std::to_string(memory.revision()),
        true, {{1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05c8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = 0x067b;
    result.checkpoint.next_target = 0x05f7;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult transform_millennium_dos_post_gx_special_sprite(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Special sprite transform requires owned lookup tables and code";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x5d38
        || sequence.next_target != 0x3ff4 || !sequence.remaining || !sequence.special_cursor
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, size] : {std::pair{0x3d8aU, 0x1fU}, {0x3da9U, 0x1fU},
            {0x3ff4U, 0x42U}, {0x5d3bU, 0x47U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    const auto high = static_cast<std::uint8_t>(sequence.ax >> 8U);
    const auto low = static_cast<std::uint8_t>(sequence.ax);
    const auto first_index = static_cast<std::uint8_t>((high & 1U) ? 0xffU - low : low);
    const auto second_index = static_cast<std::uint8_t>((high & 1U) ? low : 0xffU - low);
    const auto first = word(static_cast<std::uint16_t>(0x3368U + 2U * first_index));
    const auto second = word(static_cast<std::uint16_t>(0x3368U + 2U * second_index));
    const auto mode = byte(0xda05);
    if (!first || !second || !mode) return result;
    const auto rounded_product = [](std::uint16_t a, std::uint16_t b) {
        const auto product = static_cast<std::uint32_t>(a) * b;
        return static_cast<std::uint16_t>((product >> 16U) + ((product >> 15U) & 1U));
    };
    auto x = rounded_product(*first, sequence.cx);
    if (high >= 2U) x = static_cast<std::uint16_t>(0U - x);
    auto y = rounded_product(*second, sequence.dx);
    if ((std::popcount(high) & 1) == 0) y = static_cast<std::uint16_t>(0U - y);
    const auto target = *mode == 1 ? 0x66b6U : *mode == 3 ? 0x6376U : *mode == 2 ? 0x66feU : 0x6656U;
    result.effects = {"millennium-special-transform-" + std::to_string(sequence.generation)
        + "-" + std::to_string(sequence.special_cursor) + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t address, std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, address},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x3ec9, x);
    put(0x6a68, static_cast<std::uint16_t>(y + 0x6fU));
    put(0x6a6a, static_cast<std::uint16_t>(static_cast<std::uint16_t>(x + 0x138U) >> 1U));
    put(0x6a5a, static_cast<std::uint16_t>(target));
    result.checkpoint = sequence;
    result.checkpoint.next_instruction = 0x5d7f;
    result.checkpoint.next_target = 0x0124;
    result.checkpoint.ax = 6;
    result.checkpoint.helper_segment = sequence.game_segment;
    result.checkpoint.helper_offset = 0x6a62;
    result.accepted = true;
    result.error.clear();
    return result;
}

static MillenniumDosPostGxSequenceResult resume_millennium_dos_post_gx_sprite_owned(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const bool owned_copy) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Sprite return lacks owned code, copy or stream";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.next_instruction != 0x09fd
        || !sequence.remaining || !owned_copy || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    if (sequence.special_cursor) {
        for (unsigned i = 0; i < 4U; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x5d82U + i))
                != game[0x5c82U + i]) return result;
        result.checkpoint = sequence;
        auto& next = result.checkpoint;
        --next.remaining;
        next.cx = next.remaining;
        next.next_instruction = next.remaining ? 0x5d2e : 0x5d86;
        next.next_target = 0;
        next.helper_segment = next.game_segment;
        next.helper_offset = next.special_cursor;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, size] : {std::pair{0x6b12U, 7U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    const auto count = byte(sequence.si);
    if (!count || sequence.remaining > *count) return result;
    auto& next = result.checkpoint;
    next = sequence;
    --next.remaining;
    next.helper_segment = 0;
    next.helper_offset = 0;
    if (!next.remaining) {
        if (next.file_slot_redraw_phase == 5) {
            next.file_slot_redraw_phase = 6;
            next.next_instruction = 0x749e;
            next.next_target = 0x5bf5;
        } else if (next.file_slot_redraw_phase == 3) {
            next.file_slot_redraw_phase = 4;
            next.next_instruction = 0x7480;
            next.next_target = 0;
        } else if (next.status_sprite_restore_phase == 1 || next.status_sprite_restore_phase == 2)
            finish_status_sprite_pass(next);
        else {
            next.next_instruction = 0x7997;
            next.next_target = 0x5bf5;
        }
    } else {
        const auto index_offset = static_cast<std::uint32_t>(sequence.si) + 1U + *count - next.remaining;
        if (index_offset > 0xffffU) return result;
        const auto index = byte(static_cast<std::uint16_t>(index_offset));
        if (!index) return result;
        const auto descriptor = word(static_cast<std::uint16_t>(0x5f9aU + 2U * *index));
        const auto width = word(static_cast<std::uint16_t>(0x5fe6U + 2U * *index));
        const auto height = word(static_cast<std::uint16_t>(0x5fe8U + 2U * *index));
        const auto mask = word(0x6138), multiplier = word(0x6136), base = word(0x6134);
        if (!descriptor || !width || !height || !mask || !multiplier || !base) return result;
        const auto kind = byte(static_cast<std::uint16_t>(*descriptor + 7U));
        if (!kind) return result;
        const auto scale = word(static_cast<std::uint16_t>(0x6a36U + 2U * *kind));
        if (!scale) return result;
        result.effects = {"millennium-sprite-next-" + std::to_string(sequence.si)
            + "-" + std::to_string(next.remaining) + "-" + std::to_string(sequence.status_sprite_restore_phase)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t offset, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
        };
        put(0x6a68, static_cast<std::uint16_t>(*height - 4U));
        put(0x6a6a, static_cast<std::uint16_t>(((*width >> 1U) - 4U) & *mask));
        put(0x6a5a, static_cast<std::uint16_t>((*scale & 0xffU) * (*multiplier & 0xffU) + *base));
        put(0x6a5c, sequence.game_segment);
        put(0x6a64, sequence.game_segment);
        next.next_instruction = 0x6b0f;
        next.next_target = 0x0124;
        next.helper_segment = sequence.game_segment;
        next.helper_offset = 0x6a62;
        next.ax = 6;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult resume_millennium_dos_post_gx_sprite(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxEgaCopyCheckpoint& copy, const NativeRuntimeMemory& memory) {
    return resume_millennium_dos_post_gx_sprite_owned(game, sequence, memory,
        copy.eon_owned && !copy.original_execution_observed && copy.generation == sequence.generation
        && copy.game_segment == sequence.game_segment && copy.next_instruction == 0x09fd);
}

MillenniumDosPostGxSequenceResult resume_millennium_dos_post_gx_mcga_sprite(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const MillenniumDosPostGxMcgaCopy& copy, const NativeRuntimeMemory& memory) {
    auto returned = sequence;
    const bool owned = copy.generation == sequence.generation && copy.game_segment == sequence.game_segment
        && ((sequence.next_instruction == 0x6b0f && copy.return_ip == 0x6b12)
            || (sequence.next_instruction == 0x5d7f && copy.return_ip == 0x5d82));
    returned.next_instruction = 0x09fd;
    return resume_millennium_dos_post_gx_sprite_owned(game, returned, memory, owned);
}

static void finish_status_sprite_pass(MillenniumDosPostGxSequenceCheckpoint& next) {
    next.helper_segment = next.helper_offset = 0;
    next.next_target = 0;
    if (next.status_sprite_restore_phase == 1) {
        next.status_sprite_restore_phase = 2;
        next.next_instruction = 0x6bde;
    } else {
        next.status_sprite_restore_phase = 3;
        next.next_instruction = 0x6be7;
        next.next_target = 0x5bf5;
    }
}

MillenniumDosPostGxSequenceResult prepare_millennium_dos_post_gx_sprite_postlude(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Post-GX sprite postlude lacks owned code or descriptor data";
    const bool restoring = (sequence.status_sprite_restore_phase == 1 && sequence.next_instruction == 0x6bca)
        || (sequence.status_sprite_restore_phase == 2 && sequence.next_instruction == 0x6bde);
    const bool slot_restore = (sequence.file_slot_redraw_phase == 3 && sequence.next_instruction == 0x747d)
        || (sequence.file_slot_redraw_phase == 5 && sequence.next_instruction == 0x749b);
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || (!restoring && !slot_restore && sequence.next_instruction != 0x7994)
        || (slot_restore ? sequence.next_target != 0x6a85
            : restoring ? sequence.next_target != 0 : sequence.next_target != 0x6a76)
        || sequence.remaining || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return result;
    const auto byte = [&](std::uint16_t offset) {
        return memory.read_dos_owned_byte(sequence.game_segment, offset);
    };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffff) return std::nullopt;
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, size] : {std::pair{slot_restore ? 0x747dU : restoring ? 0x6bcaU : 0x7994U,
             slot_restore ? 3U : restoring ? 0x28U : 6U}, {0x6a76U, 0x9cU}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return result;
    const auto count = byte(sequence.si);
    if (!count) return result;
    auto& effects = result.effects;
    effects = {"millennium-dos-post-gx-sprite-prefix-" + std::to_string(sequence.si)
        + "-" + std::to_string(sequence.status_sprite_restore_phase)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto store = [&](std::uint16_t offset, MemoryTransferElementWidth width, std::uint16_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    if (!restoring && !slot_restore) {
        store(0xda07, Width::word, sequence.si);
        store(0xda09, Width::byte, 1);
    } else if (sequence.status_sprite_restore_phase == 1) {
        // $0edb saved the visible cursor before hiding it. Preserve that
        // receipt for the matching $0eea show on the MCGA selector-three path.
        if (!(sequence.status_update_dispatch && !sequence.status_update_selector_one
            && byte(0xda1d) == 3 && byte(0xda05) == 1)) store(0x0eda, Width::byte, 0);
        store(0x07d9, Width::byte, 0);
    }
    store(0x6132, Width::word, (slot_restore && sequence.file_slot_redraw_phase == 3)
        || (restoring && sequence.status_sprite_restore_phase == 1)
        ? 0x6092 : 0x5fe6);
    store(0x6a74, Width::byte, 3);
    auto& next = result.checkpoint;
    next = sequence;
    if (!*count && slot_restore) {
        if (sequence.file_slot_redraw_phase == 3) {
            next.file_slot_redraw_phase = 4;
            next.next_instruction = 0x7480;
            next.next_target = 0;
        } else {
            next.file_slot_redraw_phase = 6;
            next.next_instruction = 0x749e;
            next.next_target = 0x5bf5;
        }
    } else if (!*count && restoring) {
        finish_status_sprite_pass(next);
    } else if (!*count) {
        next.next_instruction = 0x7997;
        next.next_target = 0x5bf5;
    } else {
        const auto index = byte(static_cast<std::uint16_t>(sequence.si + 1U));
        const auto es = word(0x0107);
        if (!index || !es) return MillenniumDosPostGxSequenceResult{};
        const auto descriptor = word(static_cast<std::uint16_t>(0x5f9aU + 2U * *index));
        if (!descriptor) return MillenniumDosPostGxSequenceResult{};
        const auto kind = byte(static_cast<std::uint16_t>(*descriptor + 7U));
        const auto width = word(static_cast<std::uint16_t>(0x5fe6U + 2U * *index));
        const auto height = word(static_cast<std::uint16_t>(0x5fe8U + 2U * *index));
        const auto mask = word(0x6138), multiplier = word(0x6136), base = word(0x6134);
        if (!kind || !width || !height || !mask || !multiplier || !base)
            return MillenniumDosPostGxSequenceResult{};
        const auto scale = word(static_cast<std::uint16_t>(0x6a36U + 2U * *kind));
        if (!scale) return MillenniumDosPostGxSequenceResult{};
        store(0x6a68, Width::word, static_cast<std::uint16_t>(*height - 4U));
        store(0x6a6a, Width::word, static_cast<std::uint16_t>(((*width >> 1U) - 4U) & *mask));
        store(0x6a5a, Width::word, static_cast<std::uint16_t>(
            (*scale & 0xffU) * (*multiplier & 0xffU) + *base));
        store(0x6a5c, Width::word, sequence.game_segment);
        store(0x6a64, Width::word, sequence.game_segment);
        next.next_instruction = 0x6b0f;
        next.next_target = 0x0124;
        // The temporary ES loaded at $6aa0 is replaced by CS at $6af6.
        // The $0124 call therefore receives ES:BX = CS:$6a62.
        next.helper_segment = sequence.game_segment;
        next.helper_offset = 0x6a62;
        next.remaining = *count;
        next.ax = 6;
    }
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosPostGxSequenceResult advance_millennium_dos_post_gx_stream(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory,
    const std::span<const std::uint8_t> driver, const std::uint16_t driver_segment,
    const MillenniumDosVirtualVgaEonCheckpoint* vga) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "Post-GX helper requires an owned supported stream command";
    if (!sequence.generation || !sequence.game_segment || !sequence.helper_segment
        || !sequence.eon_owned || sequence.original_execution_observed
        || sequence.next_instruction != 0x067b || sequence.next_target != 0x05f7
        || (!sequence.remaining && !sequence.special_text_phase) || game.size() != 54391
        || to_hex(sha256(game)) !=
            "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return result;
    for (unsigned i = 0; i < 27; ++i) {
        const auto byte = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            sequence.game_segment, 0x05f7U + i});
        if (!byte || *byte != game[0x05f7U - 0x100U + i]) return result;
    }
    const auto stream_byte = [&](unsigned displacement) {
        return memory.read_dos_owned_byte(sequence.helper_segment,
            static_cast<std::uint16_t>(sequence.helper_offset + displacement));
    };
    const auto opcode = stream_byte(0);
    if (!opcode) return result;
    result.error = "Post-GX stream boundary at " + std::to_string(sequence.helper_segment)
        + ":" + std::to_string(sequence.helper_offset) + " opcode " + std::to_string(*opcode)
        + " panel phase " + std::to_string(sequence.status_panel_init_phase)
        + " text phase " + std::to_string(sequence.special_text_phase);
    if (*opcode == 0x1a) {
        // $7bd consumes a big-endian index, calls a nested $5f7 stream,
        // then restores the outer DS:SI and AX.
        if (sequence.stream_call_depth >= sequence.stream_return_frames.size()) return result;
        for (unsigned i = 0; i < 0x19U; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x07bdU + i))
                != game[0x06bdU + i]) return result;
        const auto high = stream_byte(1), low = stream_byte(2);
        const auto segment_lo = memory.read_dos_owned_byte(sequence.game_segment, 0x0116);
        const auto segment_hi = memory.read_dos_owned_byte(sequence.game_segment, 0x0117);
        if (!high || !low || !segment_lo || !segment_hi) return result;
        const auto segment = static_cast<std::uint16_t>(*segment_lo | (static_cast<unsigned>(*segment_hi) << 8U));
        const auto index = static_cast<std::uint16_t>((static_cast<unsigned>(*high) << 8U) | *low);
        const auto table_offset = static_cast<std::uint16_t>(index * 2U);
        const auto target_lo = memory.read_dos_owned_byte(segment, table_offset);
        const auto target_hi = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(table_offset + 1U));
        if (!segment || !target_lo || !target_hi) return result;
        const auto target = static_cast<std::uint16_t>(*target_lo | (static_cast<unsigned>(*target_hi) << 8U));
        if (!memory.read_dos_owned_byte(segment, target)) return result;
        result.checkpoint = sequence;
        auto& next = result.checkpoint;
        next.stream_return_frames[next.stream_call_depth++] = (static_cast<std::uint32_t>(sequence.helper_segment) << 16U)
            | static_cast<std::uint16_t>(sequence.helper_offset + 3U);
        next.helper_segment = segment;
        next.helper_offset = target;
        result.accepted = true; result.error.clear();
        return result;
    }
    if (!*opcode && sequence.stream_call_depth) {
        if (sequence.stream_call_depth > sequence.stream_return_frames.size()) return result;
        const auto frame = sequence.stream_return_frames[sequence.stream_call_depth - 1U];
        const auto segment = static_cast<std::uint16_t>(frame >> 16U);
        const auto offset = static_cast<std::uint16_t>(frame);
        if (!segment || !memory.read_dos_owned_byte(segment, offset)) return result;
        result.effects = {"millennium-nested-stream-return-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(sequence.helper_offset + 1U)},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05cc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, sequence.helper_segment}}};
        result.checkpoint = sequence;
        auto& next = result.checkpoint;
        next.stream_return_frames[--next.stream_call_depth] = 0;
        next.helper_segment = segment;
        next.helper_offset = offset;
        result.accepted = true; result.error.clear();
        return result;
    }
    if (!*opcode && sequence.f4_cancel_phase == 3 && sequence.f4_navigation_active) {
        if (sequence.remaining != 1 || sequence.ax != 0x2f) return result;
        result.effects = {"millennium-f4-cancel-stream-return-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(sequence.helper_offset + 1U)},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05cc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, sequence.helper_segment}}};
        result.checkpoint = sequence;
        auto& next = result.checkpoint;
        next.f4_cancel_phase = 0; next.f4_navigation_active = false;
        next.helper_segment = next.helper_offset = 0; next.remaining = 0;
        next.next_instruction = 0x76ec; next.next_target = 0x0bdf;
        result.accepted = true; result.error.clear(); return result;
    }
    if (!*opcode && sequence.f4_navigation_active) {
        const auto draw = advance_millennium_dos_f4_navigation_draw(sequence.f4_navigation_draw,
            sequence.f4_navigation_draw.target, sequence.f4_navigation_draw.return_instruction);
        if (!draw || sequence.remaining != 1) return result;
        result.effects = {"millennium-f4-navigation-return-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(sequence.helper_offset + 1U)},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05cc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, sequence.helper_segment}}};
        result.checkpoint = sequence;
        auto& next = result.checkpoint;
        next.f4_navigation_draw = *draw;
        next.helper_segment = next.helper_offset = 0;
        next.remaining = 0;
        if (draw->target) {
            if (!start_millennium_f4_navigation_stream(next, memory, draw->argument)) return result;
            result.effects.effects.push_back({3,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05c8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
        } else {
            next.f4_navigation_active = false;
            next.next_instruction = (sequence.target_list_active || sequence.secondary_list_active) ? 0x760f : 0xd3d8;
            next.next_target = sequence.secondary_list_active ? 0x9fe1 : sequence.target_list_active ? 0xb06b : 0x7bcb;
            if (sequence.secondary_list_active) next.ax = 0x9fe1;
        }
        result.accepted = true; result.error.clear(); return result;
    }
    if (!*opcode && sequence.secondary_list_active)
        return resume_millennium_dos_secondary_list_stream(game, sequence, memory);
    if (!*opcode && sequence.completed_draw_phase)
        return resume_millennium_dos_completed_draw_stream(game, sequence, memory);
    if (!*opcode && (sequence.map_function_four || (sequence.map_research_list
        && sequence.f4_draw.call != MillenniumDosF4DrawCall::complete))) {
        const auto& cursor = sequence.f4_draw;
        const auto drawing = sequence.map_research_list
            ? advance_millennium_dos_research_list_drawing(game, memory, cursor, cursor.target, cursor.return_instruction)
            : cursor.return_instruction == 0x9e30
            ? begin_millennium_dos_f4_list_drawing(game, memory, sequence.game_segment, 0x05f7, 0x9e30)
            : advance_millennium_dos_f4_list_drawing(
                game, memory, cursor, cursor.target, cursor.return_instruction);
        if (!drawing.accepted) { result.error = drawing.error; return result; }
        result.effects = {"millennium-f4-stream-return-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        put(0x05ca, MemoryTransferElementWidth::word, static_cast<std::uint16_t>(sequence.helper_offset + 1U));
        put(0x05cc, MemoryTransferElementWidth::word, sequence.helper_segment);
        for (auto effect : drawing.effects.effects) {
            effect.order = result.effects.effects.size() + 1U;
            result.effects.effects.push_back(effect);
        }
        result.checkpoint = sequence;
        auto& next = result.checkpoint;
        next.f4_draw = drawing.cursor;
        next.helper_segment = next.helper_offset = 0;
        next.remaining = 0;
        if (drawing.cursor.call == MillenniumDosF4DrawCall::wait) {
            next.next_instruction = 0x9ea6;
            next.next_target = 0x0b76;
        } else {
            const auto word = [&](std::uint16_t seg, std::uint16_t at) -> std::optional<std::uint16_t> {
                if (at == 0xffffU) return std::nullopt;
                const auto lo = memory.read_dos_owned_byte(seg, at);
                const auto hi = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at + 1U));
                if (!lo || !hi) return std::nullopt;
                return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            };
            const auto& call = drawing.cursor;
            if (call.call == MillenniumDosF4DrawCall::template_stream) {
                next.helper_segment = sequence.game_segment;
                next.helper_offset = call.argument;
            } else if (call.call == MillenniumDosF4DrawCall::graphics) {
                const auto table_segment = word(sequence.game_segment, 0x0116);
                if (!table_segment || !*table_segment || call.argument > 0x7fffU) return MillenniumDosPostGxSequenceResult{};
                const auto offset = word(*table_segment, static_cast<std::uint16_t>(call.argument * 2U));
                if (!offset) return MillenniumDosPostGxSequenceResult{};
                next.helper_segment = *table_segment;
                next.helper_offset = *offset;
                put(0x05c8, MemoryTransferElementWidth::byte, 0);
            } else return MillenniumDosPostGxSequenceResult{};
            if (!memory.read_dos_owned_byte(next.helper_segment, next.helper_offset))
                return MillenniumDosPostGxSequenceResult{};
            next.ax = call.argument;
            next.next_instruction = 0x067b; next.next_target = 0x05f7; next.remaining = 1;
        }
        result.accepted = true; result.error.clear();
        return result;
    }
    if (!*opcode && sequence.status_panel_init_phase) {
        if (sequence.status_panel_init_phase > 4) return result;
        const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
            if (offset == 0xffffU) return std::nullopt;
            const auto lo = memory.read_dos_owned_byte(sequence.game_segment, offset);
            const auto hi = memory.read_dos_owned_byte(sequence.game_segment, offset + 1U);
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        NativeRuntimeEffectBatch returns{"millennium-panel-stream-return-"
            + std::to_string(sequence.generation) + "-" + std::to_string(sequence.status_panel_init_phase)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto store = [&](std::uint16_t offset, std::uint16_t value) {
            returns.effects.push_back({returns.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, offset},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
        };
        store(0x05ca, static_cast<std::uint16_t>(sequence.helper_offset + 1U));
        store(0x05cc, sequence.helper_segment);
        result.checkpoint = sequence;
        result.checkpoint.helper_segment = result.checkpoint.helper_offset = 0;
        if (sequence.status_panel_init_phase == 4) {
            result.checkpoint.status_panel_init_phase = 0;
            result.checkpoint.next_instruction = 0x7728;
            result.checkpoint.next_target = 0;
            result.checkpoint.remaining = 0;
        } else if (sequence.status_panel_init_phase == 1) {
            const auto index = memory.read_dos_owned_byte(sequence.game_segment, 0xda1f);
            const auto count = memory.read_dos_owned_byte(sequence.game_segment, 0x6e95);
            if (!index || (*index > 1 && (!count || sequence.cx != 0x71ca
                || !sequence.map_navigation || *index > *count || *count > 27))) return result;
            for (unsigned i = 0; i < 29; ++i)
                if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x7d69U + i))
                    != game[0x7c69U + i]) return result;
            const auto record = word(static_cast<std::uint16_t>(0x27c4U + *index * 2U));
            if (!record || *record > 0xffdbU) return result;
            const auto ax = word(static_cast<std::uint16_t>(*record + 2U));
            const auto segment = word(0x0116);
            if (!ax || !segment) return result;
            auto next = begin_status_panel_stream(game, sequence, memory, *ax, 2);
            if (!next.accepted) return result;
            store(0xda20, *record);
            store(0xda2e, *ax);
            returns.effects.push_back({returns.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05c8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
            result.checkpoint = next.checkpoint;
        } else if (sequence.status_panel_init_phase == 3) {
            for (unsigned i = 0; i < 5; ++i)
                if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x777aU + i))
                    != game[0x767aU + i]) return result;
            returns.effects.push_back({returns.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0xda13},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
            result.checkpoint.status_panel_init_phase = 0;
            result.checkpoint.next_instruction = 0x777f;
            result.checkpoint.next_target = 0x0b0c;
        } else {
            result.checkpoint.status_panel_init_phase = 0;
            result.checkpoint.next_instruction = 0x7d86;
            result.checkpoint.next_target = 0;
        }
        result.effects = std::move(returns);
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (!*opcode && sequence.map_hover_phase) {
        const auto action = memory.read_dos_owned_byte(sequence.game_segment, 0x75a9);
        if (!action || *action == 0xff || sequence.map_hover_phase > 2) return result;
        result.effects = {"millennium-map-hover-return-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(sequence.helper_offset + 1U)},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05cc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, sequence.helper_segment}}};
        result.checkpoint = sequence;
        result.checkpoint.helper_segment = result.checkpoint.helper_offset = 0;
        if (sequence.map_hover_phase == 1 && *action) {
            result.checkpoint.map_hover_phase = 2;
            result.checkpoint.ax = *action;
            result.checkpoint.remaining = 1;
            result.checkpoint.next_instruction = 0x76c9;
            result.checkpoint.next_target = 0x0666;
        } else {
            result.checkpoint.map_hover_phase = 0;
            result.checkpoint.remaining = 0;
            result.checkpoint.next_instruction = 0xd3d8;
            result.checkpoint.next_target = 0x7bcb;
        }
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (!*opcode && sequence.status_input_stream) {
        for (unsigned i = 0; i < 8; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0x11baU + i))
                != game[0x11baU - 0x100U + i]) return result;
        result.effects = {"millennium-status-input-return-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(sequence.helper_offset + 1U)},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05cc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, sequence.helper_segment}}};
        result.checkpoint = sequence;
        result.checkpoint.next_instruction = sequence.console_toggle_stream ? 0xd3d2 : 0xd3c9;
        result.checkpoint.next_target = sequence.console_toggle_stream ? 0x0ebb : 0x0b0c;
        result.checkpoint.ax = 0;
        result.checkpoint.remaining = 0;
        result.checkpoint.status_input_stream = false;
        result.checkpoint.console_toggle_stream = false;
        result.checkpoint.helper_segment = result.checkpoint.helper_offset = 0;
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (!*opcode && sequence.special_text_phase) {
        if (sequence.special_text_phase > 2 || !sequence.special_text_remaining) return result;
        result.effects = {"millennium-special-text-return-" + std::to_string(sequence.generation)
            + "-" + std::to_string(sequence.special_text_index) + "-" + std::to_string(sequence.special_text_phase)
            + "-" + std::to_string(memory.revision()),
            true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(sequence.helper_offset + 1U)},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05cc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, sequence.helper_segment}}};
        result.checkpoint = sequence;
        auto& next = result.checkpoint;
        next.next_target = 0;
        if (sequence.special_text_phase == 1) {
            next.special_text_phase = 2;
            next.next_instruction = 0x5dc7;
            next.next_target = 0x05f1;
            next.helper_segment = sequence.special_text_segment;
            next.helper_offset = sequence.special_text_offset;
        } else {
            ++next.special_text_index;
            --next.special_text_remaining;
            next.next_instruction = next.special_text_remaining ? 0x5d94 : 0x5dd1;
            next.special_text_phase = 0;
            next.helper_segment = 0;
            next.helper_offset = 0;
        }
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (*opcode == 0x10 || *opcode == 0x11 || *opcode == 0x16 || *opcode == 7 || *opcode == 8) {
        const bool page = *opcode == 7 || *opcode == 8;
        const auto function = static_cast<std::uint8_t>(page ? *opcode : *opcode == 0x10 ? 4 : *opcode == 0x11 ? 5 : 3);
        const std::uint16_t helper_address = *opcode == 0x10 ? 0x06c3 : 0x06cf;
        const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
            return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
        };
        const auto colour = page ? std::optional<std::uint8_t>{0} : stream_byte(1);
        const bool vga_text = driver.size() == 1024;
        if (!colour || !driver_segment || (!vga_text && driver.size() != 2040)) return result;
        if (vga_text && (!vga || vga->generation != sequence.generation
            || !vga->function_zero_complete || vga->original_bios_observed || vga->current_mode != 0x13))
            return result;
        const auto matches = [&](std::uint16_t segment, std::uint16_t address,
                                 std::span<const std::uint8_t> bytes) {
            for (std::size_t i = 0; i < bytes.size(); ++i) {
                const auto value = read(segment, static_cast<std::uint16_t>(address + i));
                if (!value || *value != bytes[i]) return false;
            }
            return true;
        };
        const auto vector_lo = read(0, 0x024c), vector_hi = read(0, 0x024d);
        const auto segment_lo = read(0, 0x024e), segment_hi = read(0, 0x024f);
        if (!vector_lo || !vector_hi || !segment_lo || !segment_hi
            || *vector_lo || *vector_hi
            || (*segment_lo | (static_cast<unsigned>(*segment_hi) << 8U)) != driver_segment
            || !matches(sequence.game_segment, 0x0131, game.subspan(0x31, 13))
            || !matches(driver_segment, 0, driver.first(31))
            || !matches(driver_segment, 0x27, driver.subspan(0x27, 20)))
            return result;
        std::uint16_t cursor = 0;
        std::uint16_t saved_page = 0;
        if (page) {
            const auto address = static_cast<std::uint16_t>(function == 7 ? 0x0638 : 0x0643);
            if (!matches(sequence.game_segment, address, game.subspan(address - 0x100U, 9))) return result;
            const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
                const auto lo = read(driver_segment, offset), hi = read(driver_segment, offset + 1U);
                if (!lo || !hi) return std::nullopt;
                return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            };
            const auto value = word(function == 7 ? 0x0020 : 0x0022);
            if (!value) return result;
            if (function == 7) cursor = *value;
            else saved_page = *value;
        } else if (function == 3) {
            const auto row = stream_byte(2);
            const auto mode = read(sequence.game_segment, 0xda05);
            if (!row || !mode || !matches(sequence.game_segment, 0x0741, game.subspan(0x641, 0x3d))
                || !matches(sequence.game_segment, 0x04ef, game.subspan(0x3ef, 0x4b))) return result;
            const unsigned y = 8U * std::min<unsigned>(*row, 24U);
            // $0741 scales the column before $04ef converts it to the
            // selected aperture's address. Mode 4 is planar EGA, 80 bytes
            // per scanline and two bytes per text column.
            const unsigned x = static_cast<unsigned>(*colour)
                * (*mode == 4 ? 2U : *mode == 3 ? 1U : 8U);
            if (*mode == 2)
                cursor = static_cast<std::uint16_t>(((y & 3U) << 13U) + (y >> 2U) * 160U + x / 2U);
            else cursor = static_cast<std::uint16_t>(y * (*mode == 1 ? 320U : *mode == 4 ? 80U : 40U) + x);
        } else if (!matches(sequence.game_segment, helper_address, game.subspan(helper_address - 0x100U, 12))) {
            return result;
        }
        try {
            MillenniumDosInt93TextSession session(driver, vga_text
                ? MillenniumDosTextDriverKind::vga : MillenniumDosTextDriverKind::ega6,
                {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
            const auto& profile = session.profile();
            const auto handler = profile.handler_offsets[function];
            if (handler >= driver.size() || !matches(driver_segment, handler,
                driver.subspan(handler, std::min<std::size_t>(17, driver.size() - handler)))) return result;
            const auto outcome = session.observe_call({1, driver_segment, handler, function, *colour, cursor,
                cursor, saved_page});
            result.effects = {"millennium-dos-post-gx-colour-"
                + std::to_string(sequence.si) + "-" + std::to_string(sequence.remaining) + "-"
                + std::to_string(sequence.helper_segment) + "-" + std::to_string(sequence.helper_offset)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto store = [&](std::uint16_t segment, std::uint16_t offset,
                                   MemoryTransferElementWidth width, std::uint16_t value) {
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, width,
                    NativeRuntimeByteOrder::little_endian, value});
            };
            if (function == 4 || function == 5)
                store(sequence.game_segment, static_cast<std::uint16_t>(0x011eU + function - 4U),
                    MemoryTransferElementWidth::byte, *colour);
            for (const auto& write : outcome.writes)
                store(write.segment, write.offset, write.width_bytes == 1
                    ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, write.value);
            result.checkpoint = sequence;
            result.checkpoint.helper_offset = static_cast<std::uint16_t>(sequence.helper_offset
                + (page ? 1U : function == 3 ? 3U : 2U));
            result.accepted = true;
            result.error.clear();
            return result;
        } catch (const std::exception&) {
            return result;
        }
    }
    if ((*opcode >= 0x20 || *opcode == 0x12) && vga && driver_segment && driver.size() == 1024) {
        if (vga->generation != sequence.generation || !vga->function_zero_complete
            || vga->original_bios_observed || vga->current_mode != 0x13) return result;
        try {
            const auto profile = parse_millennium_dos_text_driver(driver, MillenniumDosTextDriverKind::vga);
            const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
                return memory.read_dos_owned_byte(segment, offset);
            };
            const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
                if (offset == 0xffffU) return std::nullopt;
                const auto lo = read(segment, offset), hi = read(segment, offset + 1U);
                if (!lo || !hi) return std::nullopt;
                return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            };
            const auto matches = [&](std::uint16_t segment, unsigned start, std::span<const std::uint8_t> bytes) {
                for (unsigned i = 0; i < bytes.size(); ++i)
                    if (read(segment, static_cast<std::uint16_t>(start + i)) != bytes[i]) return false;
                return true;
            };
            if (word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment
                || !matches(sequence.game_segment, 0x0131, game.subspan(0x31, 13))
                || !matches(driver_segment, 0, driver.first(31))
                || !matches(driver_segment, 0x27, driver.subspan(0x27, 20))) return result;
            const auto text_mode = read(sequence.game_segment, 0x05c8);
            const auto cursor = word(driver_segment, 0x20);
            const auto foreground = read(driver_segment, 0x24), background = read(driver_segment, 0x25);
            if (!text_mode || (*text_mode != 0 && (*text_mode != 1 || !sequence.special_text_phase))
                || !cursor || !foreground || !background) return result;
            const unsigned function = *text_mode == 1 ? 2 : 1;
            const auto handler = profile.handler_offsets[function];
            const auto length = function == 1 ? 0x5fU : 0x5aU;
            if (handler + length > driver.size() || !matches(driver_segment, handler, driver.subspan(handler, length)))
                return result;
            std::uint8_t glyph = *opcode, count = 1, consumed = 1;
            if (*opcode == 0x12) {
                const auto repetitions = stream_byte(1), character = stream_byte(2);
                if (!repetitions || !*repetitions || *repetitions > 40 || !character || *character < 0x20
                    || !matches(sequence.game_segment, 0x0653, game.subspan(0x553, 0x13))) return result;
                count = *repetitions; glyph = *character; consumed = 3;
            }
            if (glyph < 0x20) return result;
            const unsigned glyph_index = glyph < 0x80 ? glyph - 0x20U : glyph - 0x25U;
            const unsigned glyph_offset = 0x58U + glyph_index * 8U;
            if (glyph_offset + 8U > driver.size() || !matches(driver_segment, glyph_offset, driver.subspan(glyph_offset, 8))
                || static_cast<unsigned>(*cursor) + (count - 1U) * 8U + 7U * 320U + 7U > 0xffffU)
                return result;
            result.effects = {"millennium-vga-text-" + std::to_string(sequence.generation)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto store = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
            };
            for (unsigned n = 0; n < count; ++n)
                for (unsigned row = 0; row < 8; ++row) {
                    const auto bits = driver[glyph_offset + row];
                    for (unsigned col = 0; col < 8; ++col) {
                        const bool set = (bits & (0x80U >> col)) != 0;
                        if (set || function == 1)
                            store(0xa000, static_cast<std::uint16_t>(*cursor + n * 8U + row * 320U + col),
                                set ? *foreground : *background);
                    }
                }
            const auto next_cursor = static_cast<std::uint16_t>(*cursor + count * 8U);
            store(driver_segment, 0x20, static_cast<std::uint8_t>(next_cursor));
            store(driver_segment, 0x21, static_cast<std::uint8_t>(next_cursor >> 8U));
            result.checkpoint = sequence;
            result.checkpoint.helper_offset = static_cast<std::uint16_t>(sequence.helper_offset + consumed);
            result.accepted = true;
            result.error.clear();
            return result;
        } catch (const std::exception&) { return result; }
    }
    if ((*opcode >= 0x20 || *opcode == 0x12) && vga && driver_segment && driver.size() == 2040) {
        constexpr unsigned required = (1U << 1U) | (1U << 5U) | (1U << 8U);
        if (vga->generation != sequence.generation || !vga->function_zero_complete
            || vga->original_bios_observed || vga->current_mode != 0x0e
            || vga->ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
            || (vga->ega_mode_graphics_controller_known_mask & required) != required
            || vga->ega_mode_graphics_controller_registers[1] != 0
            || (vga->ega_mode_graphics_controller_registers[5] & 3U) != 0
            || vga->ega_mode_graphics_controller_registers[8] != 0xff) {
            result.error = "EGA glyph requires owned VGA registers mode=" + std::to_string(vga->current_mode)
                + " mask=" + std::to_string(vga->ega_mode_graphics_controller_known_mask)
                + " gc=" + std::to_string(vga->ega_mode_graphics_controller_registers[1]) + "/"
                + std::to_string(vga->ega_mode_graphics_controller_registers[5]) + "/"
                + std::to_string(vga->ega_mode_graphics_controller_registers[8]);
            return result;
        }
        const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
            return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
        };
        const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
            if (offset == 0xffff) return std::nullopt;
            const auto lo = read(segment, offset), hi = read(segment, offset + 1U);
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        const auto matches = [&](std::uint16_t segment, std::uint16_t offset,
                                 std::span<const std::uint8_t> bytes) {
            for (std::size_t i = 0; i < bytes.size(); ++i)
                if (read(segment, static_cast<std::uint16_t>(offset + i)) != bytes[i]) return false;
            return true;
        };
        std::uint8_t glyph = *opcode, count = 1, consumed = 1;
        if (*opcode == 0x12) {
            const auto repetitions = stream_byte(1);
            const auto character = stream_byte(2);
            if (!repetitions || !*repetitions || *repetitions > 40 || !character || *character < 0x20
                || !matches(sequence.game_segment, 0x0653, game.subspan(0x553, 0x13))) return result;
            count = *repetitions;
            glyph = *character;
            consumed = 3;
        }
        const auto text_mode = read(sequence.game_segment, 0x05c8);
        const auto vector_offset = word(0, 0x024c), vector_segment = word(0, 0x024e);
        const auto cursor = word(driver_segment, 0x0020);
        const auto foreground = word(driver_segment, 0x0688), background = word(driver_segment, 0x068a);
        if (!text_mode || (*text_mode != 0 && (*text_mode != 1 || !sequence.special_text_phase))
            || !vector_offset || *vector_offset
            || !vector_segment || *vector_segment != driver_segment || !cursor || !foreground || !background
            || *foreground < 0x0608 || *foreground > 0x0680 || (*foreground - 0x0608U) % 8U
            || *background < 0x0608 || *background > 0x0680 || (*background - 0x0608U) % 8U
            || !matches(sequence.game_segment, 0x077e, game.subspan(0x67e, 0x3f))
            || !matches(sequence.game_segment, 0x0131, game.subspan(0x31, 13))
            || !matches(driver_segment, 0, driver.first(31))
            || !matches(driver_segment, 0x27, driver.subspan(0x27, 20))) {
            result.error = "EGA glyph state text=" + (text_mode ? std::to_string(*text_mode) : "missing")
                + " special=" + std::to_string(sequence.special_text_phase)
                + " vector=" + (vector_segment ? std::to_string(*vector_segment) : "missing")
                + " driver=" + std::to_string(driver_segment)
                + " cursor=" + (cursor ? std::to_string(*cursor) : "missing")
                + " fg=" + (foreground ? std::to_string(*foreground) : "missing")
                + " bg=" + (background ? std::to_string(*background) : "missing");
            return result;
        }
        try {
            MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
                {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
            const auto function = static_cast<std::uint8_t>(*text_mode == 1 ? 2 : 1);
            const auto handler = session.profile().handler_offsets[function];
            if (!matches(driver_segment, handler, driver.subspan(handler, 17))) {
                result.error = "EGA glyph handler code differs";
                return result;
            }
            MillenniumDosInt93EgaDrawObservation observation;
            observation.sequence = 1;
            observation.handler_segment = driver_segment;
            observation.handler_offset = handler;
            observation.ah = function;
            observation.al = glyph;
            observation.cursor_word = *cursor;
            const auto glyph_index = static_cast<std::uint16_t>(glyph < 0x80U
                ? glyph - 0x20U : glyph - 0x25U);
            const auto glyph_offset = static_cast<std::uint16_t>(0x58U + glyph_index * 16U);
            if (static_cast<std::size_t>(glyph_offset) + 16U > driver.size()) {
                std::array<std::uint16_t, 8> rows{};
                for (unsigned row = 0; row < rows.size(); ++row) {
                    const auto lo = memory.read_dos_owned_byte(driver_segment,
                        static_cast<std::uint16_t>(glyph_offset + row * 2U));
                    const auto hi = memory.read_dos_owned_byte(driver_segment,
                        static_cast<std::uint16_t>(glyph_offset + row * 2U + 1U));
                    if (!lo || !hi) {
                        result.error = "EGA glyph source is not owned offset=" + std::to_string(glyph_offset);
                        return result;
                    }
                    rows[row] = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
                }
                observation.owned_glyph_words = rows;
            }
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto fg = word(driver_segment, static_cast<std::uint16_t>(*foreground + plane * 2U));
                const auto bg = word(driver_segment, static_cast<std::uint16_t>(*background + plane * 2U));
                if (!fg || !bg) {
                    result.error = "EGA glyph palette source is not owned";
                    return result;
                }
                observation.foreground_plane_words[plane] = *fg;
                observation.background_plane_words[plane] = *bg;
            }
            result.effects = {"millennium-dos-post-gx-glyph-"
                + std::to_string(sequence.si) + "-" + std::to_string(sequence.remaining) + "-"
                + std::to_string(sequence.helper_segment) + "-" + std::to_string(sequence.helper_offset)
                + "-" + std::to_string(memory.revision()), true, {}};
            const auto store = [&](NativeRuntimeLocation location, MemoryTransferElementWidth width,
                                   std::uint16_t value) {
                result.effects.effects.push_back({result.effects.effects.size() + 1U, location, width,
                    NativeRuntimeByteOrder::little_endian, value});
            };
            for (unsigned i = 0; i < count; ++i) {
                observation.sequence = i + 1U;
                if (function == 2) {
                    for (unsigned row = 0; row < 8; ++row) {
                        const auto offset = static_cast<unsigned>(observation.cursor_word) + row * 0x50U;
                        if (offset >= 0x3fffU) {
                            result.error = "EGA glyph destination outside aperture";
                            return result;
                        }
                        const auto lo = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, offset});
                        const auto hi = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, offset + 1U});
                        if (!lo || !hi) {
                            result.error = "EGA glyph background is not owned";
                            return result;
                        }
                        observation.read_plane0_words[row] = static_cast<std::uint16_t>(
                            *lo | (static_cast<unsigned>(*hi) << 8U));
                    }
                }
                MillenniumDosInt93EgaDrawOutcome drawn;
                try { drawn = session.observe_ega_draw(observation); }
                catch (const std::exception& exception) {
                    result.error = "EGA glyph driver: " + std::string(exception.what())
                        + " cursor=" + std::to_string(observation.cursor_word)
                        + " glyph=" + std::to_string(glyph) + " function=" + std::to_string(function)
                        + " offset=" + std::to_string(glyph_offset)
                        + " owned=" + std::to_string(observation.owned_glyph_words.has_value());
                    return result;
                }
                if (i + 1U == count)
                    for (const auto& write : drawn.driver_writes)
                        store({NativeRuntimeAddressSpace::dos_segmented, write.segment, write.offset},
                            write.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, write.value);
                for (const auto& write : drawn.plane_writes) {
                    if (write.offset >= 0x3fff) return MillenniumDosPostGxSequenceResult{};
                    store({NativeRuntimeAddressSpace::ega_planar, write.plane, write.offset},
                        MemoryTransferElementWidth::word, write.value);
                }
                observation.cursor_word = drawn.cursor_after;
            }
            result.checkpoint = sequence;
            result.checkpoint.helper_offset = static_cast<std::uint16_t>(sequence.helper_offset + consumed);
            result.accepted = true;
            result.error.clear();
            return result;
        } catch (const std::exception& exception) {
            result.error = "EGA glyph driver: " + std::string(exception.what());
            return result;
        }
    }
    if (*opcode != 0 && *opcode < 0x20 && *opcode != 7 && *opcode != 8
        && *opcode != 0x10 && *opcode != 0x11 && *opcode != 0x12
        && *opcode != 0x16 && *opcode != 0x1a) {
        const auto mode = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            sequence.game_segment, 0x05c8});
        if (!mode || (*mode != 0 && (*mode != 1 || !sequence.special_text_phase))) return result;
        // The default $077e path skips control bytes below $20 when
        // $05c8 is zero. It changes no owned memory.
        for (unsigned i = 0; i < 0x3f; ++i) {
            const auto code = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                sequence.game_segment, 0x077eU + i});
            if (!code || *code != game[0x67eU + i]) return result;
        }
        result.checkpoint = sequence;
        result.checkpoint.helper_offset = static_cast<std::uint16_t>(sequence.helper_offset + 1U);
        result.accepted = true;
        result.error.clear();
        return result;
    }
    if (*opcode != 0) return result;

    if (sequence.f5_bulletin_heading || sequence.f5_bulletin_prompt) {
        if (!(sequence.map_function_five || (sequence.busy_bulletin_active
                && (sequence.map_function_nine != sequence.map_function_ten))) || !sequence.map_navigation
            || (sequence.f5_bulletin_heading ? sequence.ax != 0x15f : sequence.ax != 0x186)
            || sequence.remaining != 1 || sequence.stream_call_depth) return result;
        result.effects = {"millennium-f5-heading-return-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(sequence.helper_offset + 1U)},
            {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05cc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, sequence.helper_segment}}};
        result.checkpoint = sequence;
        result.checkpoint.f5_bulletin_heading = false;
        result.checkpoint.f5_bulletin_prompt = false;
        result.checkpoint.helper_segment = result.checkpoint.helper_offset = 0;
        result.checkpoint.remaining = 0;
        result.checkpoint.next_instruction = sequence.f5_bulletin_prompt ? 0xbeae : 0xbe3c;
        result.checkpoint.next_target = 0;
        result.accepted = true; result.error.clear(); return result;
    }

    // The zero command consumes the saved BX, stores the advanced SI and DS
    // in the caller's code segment, then returns through $0666. The wrapper
    // restores AX/SI/DS and the outer LOOP consumes one iteration.
    result.effects = {"millennium-dos-post-gx-empty-stream-"
        + std::to_string(sequence.si) + "-" + std::to_string(sequence.remaining)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05ca},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(sequence.helper_offset + 1U)},
        {2, {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05cc},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            sequence.helper_segment},
    }};
    result.checkpoint = sequence;
    --result.checkpoint.remaining;
    if (result.checkpoint.remaining) {
        if (sequence.si == 0xffffU) return MillenniumDosPostGxSequenceResult{};
        const auto lo = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            sequence.game_segment, sequence.si});
        const auto hi = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            sequence.game_segment, static_cast<std::uint16_t>(sequence.si + 1U)});
        if (!lo || !hi) return MillenniumDosPostGxSequenceResult{};
        // $7991 restores CX and LOOP returns to $798c. The next
        // iteration executes LODSW at $798d before calling $0666.
        result.checkpoint.ax = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        result.checkpoint.si = static_cast<std::uint16_t>(sequence.si + 2U);
    }
    result.checkpoint.next_instruction = result.checkpoint.remaining ? 0x798e : 0x7994;
    result.checkpoint.next_target = result.checkpoint.remaining ? 0x0666 : 0x6a76;
    result.checkpoint.helper_segment = 0;
    result.checkpoint.helper_offset = 0;
    result.accepted = true;
    result.error.clear();
    return result;
}

} // namespace eon

#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"
#include <algorithm>

namespace eon {

// $6faa is the F3 callback. An empty command queue waits for release.
// A nonempty queue installs $712a and calls the graphics service at
// $6fd4. That call remains a rendering boundary.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult enter_millennium_dos_command_queue(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue requires the owned F3 map callback";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.status_action_video || prior.cx != 0x6faa
        || prior.next_instruction != 0x76e8 || prior.next_target != 0x6faa
        || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x6faaU, 0x1eU}, {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0xa19e), hi = byte(0xa19f), count = byte(0xda27), count_hi = byte(0xda28);
    if (!lo || !hi || !count || !count_hi || byte(0x75aa) != 0xaa || byte(0x75ab) != 0x6f
        || byte(0x07d8) != 0) return out;
    out.checkpoint = prior;
    out.checkpoint.map_navigation = true;
    if (*lo || *hi) {
        out.checkpoint.next_instruction = 0x76e9; out.checkpoint.next_target = 0x0b76;
    } else if (!*count) {
        // The source tests AL, even when the high byte is nonzero.
        out.checkpoint.next_instruction = 0x6fbe; out.checkpoint.next_target = 0x09fa;
    } else {
        for (unsigned i = 0; i < 0x17; ++i)
            if (byte(0x6fc6U + i) != game[0x6ec6U + i]) return out;
        using W = MemoryTransferElementWidth;
        out.effects = {"millennium-command-queue-entry-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x6f98},
                W::word, NativeRuntimeByteOrder::little_endian, 0x712a},
            {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x6e98},
                W::byte, NativeRuntimeByteOrder::little_endian, 0}}};
        out.checkpoint.ax = 0x16;
        out.checkpoint.next_instruction = 0x6fd7; out.checkpoint.next_target = 0x4d2c;
    }
    out.accepted = true; out.error.clear(); return out;
}

// $6fbe calls $09fa and repeats while the low button bit is set.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult wait_millennium_dos_command_queue(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue release requires owned input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x6faa || prior.next_instruction != 0x6fbe
        || prior.next_target != 0x09fa || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x6fbeU, 8U}, {0x09faU, 0x51U}, {0x0a4bU, 0x98U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0x75aa) != 0xaa || byte(0x75ab) != 0x6f || byte(0x07d8) != 0) return out;
    const auto enabled = byte(0x07d9), keyboard = byte(0x07f9);
    if (!enabled || *enabled > 1 || !keyboard || *keyboard > 1) return out;
    bool held = false;
    out.effects = {"millennium-command-queue-poll-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    if (*enabled && !*keyboard) {
        if (!mouse || mouse->buttons > 3) return out;
        held = (mouse->buttons & 1U) != 0;
        put(0x07de, mouse->x); put(0x07e0, mouse->y);
    } else if (*enabled) {
        const auto repeat = word(0x09f0), x = word(0x07de), y = word(0x07e0);
        const auto first = byte(0x2f23), last = byte(0x2f36);
        if (!repeat || !x || !y || !first || !last) return out;
        if (*repeat) {
            held = *first || *last;
            put(0x09f0, static_cast<std::uint16_t>(*repeat - 1U));
        } else {
            const auto flags = byte(0x41aa);
            const auto xmin = word(0x07e2), xmax = word(0x07e4);
            const auto ymin = word(0x07e6), ymax = word(0x07e8);
            if (!flags || !xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax) return out;
            unsigned directions = *first ? 0x10U : 0U;
            for (unsigned i = 0; i < 13; ++i) {
                const auto key = byte(0x2f31U + i), mask = byte(0x07ecU + i);
                if (!key || !mask) return out;
                if (*key) directions |= *mask;
            }
            auto nx = *x, ny = *y;
            if (directions & 1U) --ny;
            if (directions & 2U) ++ny;
            if ((directions & 4U) && nx) --nx;
            if (directions & 8U) ++nx;
            held = (directions & 0x10U) != 0;
            put(0x09f0, (*flags & 3U) ? 0 : 4);
            put(0x07de, std::clamp(nx, *xmin, *xmax));
            put(0x07e0, std::clamp(ny, *ymin, *ymax));
        }
    }
    out.checkpoint = prior;
    if (!held) { out.checkpoint.next_instruction = 0x76e9; out.checkpoint.next_target = 0x0b76; }
    out.accepted = true; out.error.clear(); return out;
}

// $6fdd scans exactly CX slots, compacting nonempty offsets into the
// CS-relative list. The $7178 display call is a separate boundary.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult scan_millennium_dos_command_queue(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Command queue scan requires the owned panel return and bounded pool";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x6faa || prior.next_instruction != 0x6fdd
        || prior.next_target || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x43; ++i)
        if (byte(0x6fddU + i) != game[0x6eddU + i]) return out;
    const auto count = word(0xda27), offset = word(0x112), segment = word(0x114);
    if (!count || !*count || *count > 32 || !offset || !segment || !*segment) return out;
    const auto end = static_cast<std::uint32_t>(*offset) + 0x50U * (*count - 1U);
    const auto first_physical = static_cast<std::uint32_t>(*segment) * 16U + *offset;
    const auto last_physical = static_cast<std::uint32_t>(*segment) * 16U + end;
    const auto code = static_cast<std::uint32_t>(prior.game_segment) * 16U;
    if (end > 0xffffU || last_physical >= 0xa0000U
        || (first_physical < code + 0x10000U && last_physical >= code)) return out;
    using W = MemoryTransferElementWidth;
    out.effects = {"millennium-command-queue-scan-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x6e95, W::byte, *count & 255U);
    unsigned slot = 0;
    for (unsigned i = 0; i < *count; ++i) {
        const auto at = static_cast<std::uint16_t>(*offset + 0x50U * i);
        const auto active = memory.read_dos_owned_byte(*segment, at);
        if (!active) { out.effects = {}; return out; }
        if (*active) { put(0x6e99U + 2U * slot, W::word, at); ++slot; }
    }
    put(0x6e94, W::byte, 1); put(0x6e93, W::byte, 1); put(0x6e96, W::word, 1);
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x7020; out.checkpoint.next_target = 0x7178;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon

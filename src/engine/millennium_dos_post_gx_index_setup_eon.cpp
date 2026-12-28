#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_base_status_gx.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxIndexSetupResult MillenniumDosPostGxIndexSetupEon::execute(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxBufferReturnCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxIndexSetupResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_execution_observed || previous.next_call != 0xd3a3
        || previous.next_target != 0x5b1f || previous.ax != 0
        || previous.ds != previous.game_segment || previous.es != previous.game_segment
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX index setup is detached from the admitted caller");
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            previous.game_segment, offset});
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length) {
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(static_cast<std::uint16_t>(address + i));
            if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U + i])
                return false;
        }
        return true;
    };
    const auto lo = read(0x105c), hi = read(0x105d), mode = read(0xda05);
    if (!lo || !hi || !mode || (*mode != 1 && *mode != 4) || !matches(0xd3a0, 6) || !matches(0x5b1f, 27))
        return reject("Post-GX index setup code or directory count is not owned");
    const auto count = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    // The admitted directory has a positive signed count. AX=0 takes the
    // signed JNG branch and the local shifts produce a six-byte stride.
    if (count != 180)
        return reject("Post-GX index setup requires the admitted directory count");
    auto& out = result.checkpoint;
    out.generation = previous.generation;
    out.game_segment = previous.game_segment;
    out.index = previous.ax;
    out.count = count;
    out.scaled_offset = static_cast<std::uint16_t>(previous.ax * 6U);
    result.accepted = true;
    return result;
}

MillenniumDosPostGxIndexSetupResult MillenniumDosPostGxIndexSetupEon::execute_sequence(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxIndexSetupResult result;
    if (previous.base_occupied_phase == 1 && previous.map_navigation && (previous.cx == 0x8528 || previous.cx == 0x8cf9)
        && previous.next_instruction == 0x5b05 && previous.next_target == 0x44a6
        && previous.helper_segment == previous.game_segment && previous.generation && previous.game_segment
        && previous.eon_owned && !previous.original_execution_observed && previous.ax < 180
        && game.size() == 54391 && to_hex(sha256(game))
            == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        const auto read = [&](std::uint16_t at) { return memory.read_dos_owned_byte(previous.game_segment, at); };
        const bool probe = previous.cx == 0x8cf9;
        for (const auto& [start, count] : {std::pair{probe ? 0x5a7bU : 0x5a44U, probe ? 0x21U : 0x37U}, {0x5b04U, 0x0bU}})
            for (unsigned i = 0; i < count; ++i)
                if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                    result.error = "Base occupied sprite code is detached"; return result;
                }
        const bool descriptor = probe
            ? ((previous.ax == 0x7c && previous.si == 0x5902) || (previous.ax == 0x7d && previous.si == 0x5906))
            : (previous.si >= 0x594c && previous.si <= 0x5976 && (previous.si - 0x594cU) % 6U == 0
                && read(static_cast<std::uint16_t>(previous.si - 2U)) == static_cast<std::uint8_t>(previous.ax)
                && read(static_cast<std::uint16_t>(previous.si - 1U)) == static_cast<std::uint8_t>(previous.ax >> 8U));
        if (!descriptor || read(0x55ae) != (probe ? 0 : 1) || read(0x105c) != 180 || read(0x105d) != 0
            || read(0xda05) != 4) {
            result.error = "Base occupied sprite requires owned EGA state"; return result;
        }
        auto& out = result.checkpoint;
        out.generation = previous.generation; out.game_segment = previous.game_segment;
        out.index = previous.ax; out.count = 180; out.scaled_offset = previous.ax * 6U;
        out.next_call = 0x5b05; out.base_direct = true;
        result.accepted = true; return result;
    }
    if (previous.map_energy_panel && previous.map_navigation
        && (previous.energy_phase == 7 || previous.energy_phase == 8)
        && previous.next_instruction == 0x5b05 && previous.next_target == 0x44a6
        && previous.ax == (previous.energy_phase == 7 ? 0x89 : 0x8a)
        && previous.si == (previous.energy_phase == 7 ? 0x5ae9 : 0x5aed)
        && previous.generation && previous.game_segment && previous.eon_owned
        && !previous.original_execution_observed && game.size() == 54391 && to_hex(sha256(game))
            == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        const auto read = [&](std::uint16_t at) { return memory.read_dos_owned_byte(previous.game_segment, at); };
        for (const auto& [start, count] : {std::pair{0x5ae9U, 0x36U}, {0x5b3aU, 0x4bU}})
            for (unsigned i = 0; i < count; ++i)
                if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                    result.error = "Energy direct GX code is not owned"; return result;
                }
        if (read(0x4109) != 3 || read(0x410a) != 0 || read(0x105c) != 180 || read(0x105d) != 0) {
            result.error = "Energy direct GX state is detached"; return result;
        }
        auto& out = result.checkpoint;
        out.generation = previous.generation; out.game_segment = previous.game_segment;
        out.index = previous.ax; out.count = 180;
        out.scaled_offset = static_cast<std::uint16_t>(previous.ax * 6U);
        out.next_call = 0x5b05; out.energy_direct = true;
        result.accepted = true; return result;
    }
    if (previous.map_navigation && previous.cx == 0x85d4
        && (previous.next_instruction == 0xa1cb || previous.next_instruction == 0xa1bf)
        && previous.next_target == 0x5b1f && !previous.remaining && !previous.stream_call_depth
        && ((previous.next_instruction == 0xa1cb && previous.ax == 0x8b)
            || (previous.next_instruction == 0xa1bf && previous.ax == 0x6c))) {
        const auto geometry = millennium_dos_base_status_gx_geometry(previous.ax);
        const auto read = [&](std::uint16_t at) { return memory.read_dos_owned_byte(previous.game_segment, at); };
        if (!geometry || !previous.generation || !previous.game_segment || !previous.eon_owned
            || previous.original_execution_observed || game.size() != 54391 || to_hex(sha256(game))
                != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
            result.error = "Base status GX lacks its admitted caller"; return result;
        }
        for (const auto& [start, count] : {std::pair{0xa1a2U, 0x29U}, {0x5b1fU, 27U},
                {0x55b0U + previous.ax * 6U, 6U}})
            for (unsigned i = 0; i < count; ++i)
                if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                    result.error = "Base status GX caller or descriptor differs from the admitted image"; return result;
                }
        if (read(0x55ae) != 0 || read(0xda05) != 4 || read(0x105c) != 180 || read(0x105d) != 0) {
            result.error = "Base status GX requires the owned EGA descriptor and directory"; return result;
        }
        auto& out = result.checkpoint;
        out.generation = previous.generation; out.game_segment = previous.game_segment;
        out.index = previous.ax; out.count = 180; out.scaled_offset = previous.ax * 6U;
        result.accepted = true; return result;
    }
    const bool panel_geometry = ((previous.next_instruction == 0x7da8 && previous.ax == 0)
        || (previous.next_instruction == 0x7dca && previous.ax == 2)
        || (previous.next_instruction == 0x7df1 && previous.ax == 3)
        || (previous.next_instruction == 0x7e07 && previous.ax == 1)
        || (previous.next_instruction == 0x7e29 && previous.ax == 4)
        || (previous.next_instruction == 0x7e3e && previous.ax == 5))
        && previous.next_target == 0x5ac4 && previous.status_panel_init_level <= 2
        && previous.status_panel_init_bx;
    const bool first_panel = previous.next_instruction == 0x774d
        && previous.next_target == 0x5b1f && (previous.ax == 1 || previous.ax == 0x6d)
        && !previous.remaining;
    const bool map_high_tail = previous.map_navigation && previous.map_high_navigation
        && previous.next_instruction == 0x7a99 && previous.next_target == 0x5b1f
        && previous.ax >= 0x38 && previous.ax <= 0x47 && !previous.remaining;
    const bool analysis_background = previous.map_navigation && previous.map_analysis_panel
        && previous.next_instruction == 0x7e53 && previous.next_target == 0x5b1f
        && previous.ax == 0x0e && !previous.remaining;
    const bool research_list_background = previous.map_navigation && previous.map_research_list
        && previous.next_instruction == 0x4cb6 && previous.next_target == 0x5b1f
        && previous.ax == 0x68 && previous.remaining == 1;
    const bool energy_background = previous.map_navigation && previous.map_energy_panel
        && previous.next_instruction == 0x8366 && previous.next_target == 0x5b1f
        && previous.ax == 0x0b && !previous.remaining;
    const bool planet_life = previous.map_navigation && previous.map_planet_panel
        && previous.planet_decimal_field == 2 && previous.next_instruction == 0x5ab8
        && previous.next_target == 0x5b1f && previous.ax == 0x44;
    const bool resource = previous.map_navigation && previous.map_resource_panel && !previous.resource_phase
        && previous.next_target == 0x5b1f
        && ((previous.next_instruction == 0x819c && previous.ax == 0x0d)
            || (previous.next_instruction == 0x81a7 && previous.ax == 0x70));
    const bool object_icon = previous.map_navigation && previous.next_instruction == 0xae40
        && previous.next_target == 0x5b1f && previous.ax == 0x71 && !previous.remaining;
    const bool base_probe_icon = previous.map_navigation && previous.cx == 0x8cf9
        && previous.next_instruction == 0x8d55 && previous.next_target == 0x5b1f
        && previous.ax == 0x10 && !previous.remaining;
    const bool base_view = previous.map_navigation && previous.cx == 0x8528
        && previous.next_instruction == 0x852e && previous.next_target == 0x5b1f
        && previous.ax == 0x0f && !previous.remaining;
    const bool command_icon = previous.map_navigation && (previous.cx == 0xaf50 || previous.cx==0x6faa)
        && !previous.remaining && ((previous.command_icon_phase == 1
            && previous.next_instruction == 0xae75 && previous.next_target == 0x5b1f && previous.ax == 0x65)
            || (previous.command_icon_phase == 3 && previous.next_instruction == 0x5b15
                && previous.next_target == 0x5b1f && previous.ax >= 0x5a && previous.ax <= 0x63));
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_execution_observed
        || (previous.next_instruction != 0x7943
            && !first_panel && !map_high_tail && !analysis_background
            && !research_list_background && !energy_background && !planet_life && !resource && !panel_geometry && !object_icon && !command_icon && !base_view && !base_probe_icon)
        || (!panel_geometry && !first_panel && !map_high_tail && !analysis_background && !research_list_background && !energy_background && !planet_life && !resource && !object_icon && !command_icon && !base_view && !base_probe_icon
            && (previous.next_target != 0x5b1f || !previous.remaining || previous.ax >= 180))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        result.error = "Post-GX sequence index is detached from the admitted call";
        return result;
    }
    const auto read = [&](std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset});
    };
    for (unsigned i = 0; i < 27; ++i) {
        const auto value = read(static_cast<std::uint16_t>(0x5b1fU + i));
        if (!value || *value != game[0x5b1fU - 0x100U + i]) {
            result.error = "Post-GX sequence index code is not owned";
            return result;
        }
    }
    if (panel_geometry) {
        for (unsigned i = 0; i < 13; ++i)
            if (read(static_cast<std::uint16_t>(0x5ac4U + i)) != game[0x59c4U + i]) {
                result.error = "Status geometry selector code is not owned";
                return result;
            }
    }
    if (map_high_tail) {
        const auto saved = read(0x7886);
        const auto mode = read(0x6e2f);
        if (!saved || !mode || *mode || previous.ax != 0x38U + (*saved & 0x0fU)) {
            result.error = "Map high-tail index lacks its owned saved selector";
            return result;
        }
        for (unsigned i = 0; i < 0x14U; ++i)
            if (read(static_cast<std::uint16_t>(0x7a89U + i)) != game[0x7989U + i]) {
                result.error = "Map high-tail code is not owned";
                return result;
            }
    }
    if (analysis_background) {
        for (unsigned i = 0; i < 0x14U; ++i)
            if (read(static_cast<std::uint16_t>(0x7e42U + i)) != game[0x7d42U + i]) {
                result.error = "Analysis background caller is not owned";
                return result;
            }
    }
    if (planet_life) {
        if (read(0x12cd) != 0 || read(0x12d2) != 0 || read(0x105c) != 180 || read(0x105d) != 0) {
            result.error = "Planet life graphic requires the source-zero record"; return result;
        }
        for (const auto& [start, count] : {std::pair{0x8503U, 3U}, {0x5ab3U, 9U}})
            for (unsigned i = 0; i < count; ++i)
                if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                    result.error = "Planet life graphic caller code is not owned"; return result;
                }
    }
    if (resource) {
        for (const auto& [start, count] : {std::pair{0x8180U, 0x2aU}, {0x55b0U + previous.ax * 6U, 6U}})
            for (unsigned i = 0; i < count; ++i)
                if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                    result.error = "Resource graphic caller code is not owned"; return result;
                }
    }
    if (object_icon) {
        // $ae3a loads $71 immediately before the call. The descriptor at
        // $55b0 + $71 * 6 must still be the original one.
        for (const auto& [start, count] : {std::pair{0xae3aU, 6U}, {0x5856U, 6U}})
            for (unsigned i = 0; i < count; ++i)
                if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) {
                    result.error = "Research object icon descriptor or caller is not owned"; return result;
                }
    }
    if (base_probe_icon) {
        for (unsigned i = 0; i < 0x2d; ++i)
            if (read(static_cast<std::uint16_t>(0x8d4fU + i)) != game[0x8c4fU + i]) {
                result.error = "Base probe icon caller is not owned"; return result;
            }
        const auto lo = read(0xda2a), hi = read(0xda2b), pool_lo = read(0x0114), pool_hi = read(0x0115);
        if (!lo || !hi || !pool_lo || !pool_hi || (!*lo && !*hi)) {
            result.error = "Base probe icon object is detached"; return result;
        }
    }
    if (base_view) {
        for (unsigned i = 0; i < 0x86; ++i)
            if (read(static_cast<std::uint16_t>(0x8528U + i)) != game[0x8428U + i]) {
                result.error = "Base view icon caller is not owned"; return result;
            }
    }
    if (command_icon && (read(0x55ae) != (previous.command_icon_phase == 3 ? 1 : 0)
        || !previous.command_icon_object || previous.command_icon_selector > 0x37)) {
        result.error = "Command icon index lacks its owned conversion state"; return result;
    }
    const auto lo = read(0x105c), hi = read(0x105d);
    if (!lo || !hi || (*lo | (static_cast<unsigned>(*hi) << 8U)) != 180) {
        result.error = "Post-GX sequence directory count is not owned";
        return result;
    }
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.index = panel_geometry ? static_cast<std::uint16_t>(
        0x26U + 3U * previous.ax + previous.status_panel_init_level) : previous.ax;
    out.count = 180; out.scaled_offset = out.index * 6U;
    result.accepted = true;
    return result;
}

} // namespace eon

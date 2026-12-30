#pragma once

#include "engine/runtime_host.hpp"
#include "engine/deuteros_amiga_production_indexed_layout_graphics_eon.hpp"
#include "engine/deuteros_amiga_production_order_eon.hpp"
#include "engine/deuteros_amiga_planet_selector_eon.hpp"
#include "data/sha256.hpp"
#include <algorithm>
#include <map>
#include <stdexcept>

namespace eon::test {

// Start with the live Time wait after allocating both teams and selecting
// project 6 in Research. No game state is written by this test.
inline void check_deuteros_amiga_production_order_host(RuntimeHost& host, bool interrupt_active = false) {
    static_assert(deuteros_production_saved_progress(5, 0x23) == 2);
    static_assert(deuteros_production_saved_progress(6, 0x23) == 3);
    // Independently step the $41c98–$41cf0 destination pointer.
    for (std::uint32_t row = 0; row < 48; ++row) {
        std::uint32_t destination = 0x6e8U + row * 0x28U;
        for (std::uint32_t word = 0; word < 16; ++word) {
            if (deuteros_amiga_production_indexed_layout_word_offset(row * 16U + word) != destination)
                throw std::runtime_error("Production indexed graphics geometry differs");
            destination += 2U + 0x1f3eU;
            if (destination >= 0x7d00U) destination -= 0x7cfeU;
        }
    }
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    const auto initial = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!initial || !initial->native_callback_action_wait)
        throw std::runtime_error("Production order lacks Time wait");
    const auto generation = initial->native_callback_action_wait->generation;
    // The original ship selector uses nine source group sizes for values
    // below $a0, and a direct index for the remaining byte values. Check the
    // live title image without changing any game memory.
    {
        const auto snapshot = host.native_runtime_memory_checkpoint();
        if (!snapshot) throw std::runtime_error("Planet selector memory unavailable");
        const auto bytes = [&](std::uint32_t at, std::size_t count) {
            std::vector<std::uint8_t> result;
            const auto& cells = snapshot->initialized_bytes;
            for (std::size_t i = 0; i < count; ++i) {
                const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, at + i};
                const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                    [](const auto& cell, const auto& key) { return cell.location < key; });
                if (found == cells.end() || found->location != location)
                    throw std::runtime_error("Planet selector source is unowned");
                result.push_back(found->value);
            }
            return result;
        };
        const auto counts = bytes(0x1c3b8, 9);
        const auto first_ships = bytes(0x19646, 20);
        const auto site_counts = bytes(0x1963c, 10);
        if (to_hex(sha256(site_counts)) != "1cb726dcf215197bc6460b62cf2a13d49754d12a55f35bb64b54a4afa821709f"
            || to_hex(sha256(bytes(0x20f04, 0xa0))) != "5bf5c0c5c0b411231601daf29da5155ffc1ce9a10c4a4da3d418b080ef6fcc5f"
            || to_hex(sha256(bytes(0x3404a, 0x2c))) != "d34c7225b475cc3a19a2ac15c447ed2ef5d33bc21f4847862eda1775e128a660")
            throw std::runtime_error("Resource site selection source differs");
        unsigned record = 0;
        for (unsigned star = 0; star < site_counts.size(); ++star) {
            for (unsigned local = 0; local < site_counts[star]; ++local, ++record) {
                const auto address = 0x13810U + record * 0xf6U;
                const auto level = bytes(address + 0xeeU, 1)[0];
                const auto flags = bytes(address + 0xf1U, 1)[0];
                const auto selection = resolve_deuteros_amiga_site_selection(
                    star, local, first_ships, site_counts, level, flags);
                if (!selection || selection->record_index != record || selection->record_address != address
                    || selection->availability_word != 0x1305eU + record * 2U
                    || selection->panel_mode != (level < 8 ? 0 : level == 9 ? 2 : 1)
                    || selection->flagged != ((flags & 0x80U) != 0))
                    throw std::runtime_error("Resource site selection differs");
            }
            if (resolve_deuteros_amiga_site_selection(star, site_counts[star], first_ships, site_counts, 0, 0))
                throw std::runtime_error("Resource site selection exceeded its star");
        }
        if (record != 98 || resolve_deuteros_amiga_site_selection(10, 0, first_ships, site_counts, 0, 0))
            throw std::runtime_error("Resource site selection exceeded its source");
        if (to_hex(sha256(first_ships)) != "97e09ef5977b7166ab788a25db535572fc78e5b8972a57eeb8e28c797e0ce653")
            throw std::runtime_error("Star context source differs");
        for (std::uint16_t index = 0; index < 10; ++index) {
            const auto context = resolve_deuteros_amiga_star_context(index, first_ships);
            const auto expected = (static_cast<unsigned>(first_ships[index * 2U]) << 8U)
                | first_ships[index * 2U + 1U];
            if (!context || context->star_index != index || context->first_ship != expected
                || context->upper_mask != 0x13008U + index * 2U
                || context->lower_mask != 0x13024U + index * 2U
                || context->star_state != 0x1303aU + index * 2U)
                throw std::runtime_error("Star context projection differs");
        }
        if (resolve_deuteros_amiga_star_context(10, first_ships)
            || resolve_deuteros_amiga_star_context(0, std::span(first_ships).first(2)))
            throw std::runtime_error("Star context exceeded its source table");
        if (to_hex(sha256(counts)) != "894a89c4e264ae82aac4e706c202fd47891052fee7841f14409cf4986dc5d0d2"
            || to_hex(sha256(bytes(0x3161c, 0x3a))) != "4adf8ad3d8a5d2f881d21872dd5e00bfa6888e18ba42b70af8ce890f679a43e4"
            || to_hex(sha256(bytes(0x20e18, 0x52))) != "6de68afbef20846f036e9a3a886a275306820fa0c4081fdba060f7d1499a8992")
            throw std::runtime_error("Planet selector source differs");
        for (unsigned input = 0; input < 256; ++input) {
            unsigned expected = input - (input >= 0xa0U ? 0xa0U : input);
            if (input < 0xa0U) {
                unsigned end = 0;
                for (unsigned group = 0; group < counts.size(); ++group) {
                    end += counts[group];
                    if (input < end) { expected = group; break; }
                }
            }
            const auto resolved = resolve_deuteros_amiga_planet_selector(
                static_cast<std::uint8_t>(input), static_cast<std::uint16_t>(expected), counts);
            const auto changed = resolve_deuteros_amiga_planet_selector(
                static_cast<std::uint8_t>(input), static_cast<std::uint16_t>(expected + 1U), counts);
            if (!resolved || resolved->star_index != expected || resolved->changed
                || !changed || changed->star_index != expected || !changed->changed)
                throw std::runtime_error("Planet selector branch differs");
        }
    }
    const auto word = [&](std::uint32_t at) {
        const auto snapshot = host.native_runtime_memory_checkpoint();
        if (!snapshot) throw std::runtime_error("Production order memory unavailable");
        const auto byte = [&](std::uint32_t address) {
            const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address};
            const auto& cells = snapshot->initialized_bytes;
            const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                [](const auto& cell, const auto& key) { return cell.location < key; });
            if (found == cells.end() || found->location != location)
                throw std::runtime_error("Production order byte unavailable");
            return static_cast<unsigned>(found->value);
        };
        return (byte(at) << 8U) | byte(at + 1U);
    };
    const auto send = [&](Kind kind, std::uint16_t x, std::uint16_t y) {
        const auto result = host.observe_deuteros_amiga_sdl_input_event({kind, 0,
            static_cast<std::uint8_t>(kind == Kind::mouse_motion ? 0 : 1),
            static_cast<std::uint16_t>(kind == Kind::mouse_button_down ? 0x4000 : 0), x, y, false});
        if (!result.accepted || result.title_hit_selection_boundary)
            throw std::runtime_error("Production order input " + std::to_string(static_cast<unsigned>(kind))
                + " at " + std::to_string(x) + "," + std::to_string(y) + ": "
                + result.title_hit_selection_boundary.value_or(result.error));
    };
    unsigned turn = 0;
    for (; turn < 700 && (word(0x19f1e) >> 8U) < 100; ++turn) {
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Production prerequisite VBL: " + tick.error);
        }
    }
    if (turn == 700 || (word(0x19f1e) >> 8U) < 100)
        throw std::runtime_error("Production prerequisite did not complete");
    send(Kind::mouse_button_up, 32, 24);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    // The real Earth City action enters $20cfe with D0=0 and calls
    // $20e18. Observe its installed context before selecting Production.
    const auto longword = [&](std::uint32_t at) {
        return (word(at) << 16U) | word(at + 2U);
    };
    if (word(0x13006) != 0 || longword(0x1301a) != 0x13008
        || longword(0x13036) != 0x13024 || longword(0x1304c) != 0x1303a
        || word(0x13126) != word(0x19646))
        throw std::runtime_error("Earth City star context differs");
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    const auto production = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!production || !production->native_production_entry || !production->native_earth_city_input_gate
        || !production->native_production_status_layout_return
        || production->native_production_status_layout_return->status_word != 2)
        throw std::runtime_error("Production team 2 entry incomplete");
    send(Kind::mouse_button_up, 32, 96);
    unsigned slot = 0;
    while (slot < 32 && word(0x19e12U + slot * 2U) != 6) ++slot;
    if (slot == 32) throw std::runtime_error("Completed orbital project absent from Production");
    const auto x = static_cast<std::uint16_t>(266U + (slot / 16U) * 16U);
    const auto y = static_cast<std::uint16_t>(12U + (slot % 16U) * 8U);
    send(Kind::mouse_motion, x, y);
    send(Kind::mouse_button_down, x, y);
    send(Kind::mouse_button_up, x, y);
    if ((word(0x19dc8) & 0xffU) != 6 || (word(0x19dc6) != 2))
        throw std::runtime_error("Production order did not assign the completed project");
    const auto ordered = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!ordered || !ordered->native_production_status_known_text
        || !ordered->native_production_status_known_text->accepted
        || ordered->native_production_status_known_text->text_key
            != "deuteros.amiga.research.completed-orbital-factory-section-german"
        || !ordered->native_production_status_layout_return
        || ordered->native_production_status_layout_return->status_word != 2)
        throw std::runtime_error("Production order status receipt is incomplete");
    const auto localized = host.deuteros_amiga_localized_initializer_title_surface(
        "sv", Translator::from_language("sv"));
    const auto has_text = [&](std::string_view text) {
        return localized && std::ranges::any_of(localized->text_overlays,
            [text](const auto& cell) { return cell.utf8 == text; });
    };
    if (!has_text("Sektion till omloppsfabrik") || !has_text("Lärling")) {
        std::string observed;
        if (localized) for (const auto& cell : localized->text_overlays) observed += " [" + cell.utf8 + "]";
        throw std::runtime_error("Production order Swedish status is incomplete:" + observed);
    }
    const auto initial_progress = word(0x19dc8);
    const auto initial_fraction = word(0x19dca) & 0xffU;
    if ((initial_progress >> 8U) != 1 || (initial_progress & 0xffU) != 6
        || word(0x19dc6) != 2)
        throw std::runtime_error("Production progress test lacks its active orbital order");
    const auto initial_counter = word(0x19daa) & 0xffU;
    send(Kind::mouse_motion, 8, 64);
    send(Kind::mouse_button_down, 8, 64);
    send(Kind::mouse_button_up, 8, 64);
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    const auto time = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!time || !time->native_callback_action_wait || time->native_production_entry)
        throw std::runtime_error("Production order Time reentry unavailable");
    if (interrupt_active) {
        // Stop at the first saved progress level, before unit completion.
        for (unsigned turn = 0; turn < 300 && (word(0x19dc8) >> 8U) < 2; ++turn) {
            for (unsigned pulse = 0; pulse < 64; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(generation);
                if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Production interruption VBL: " + tick.error);
            }
            if ((word(0x19dc8) >> 8U) < 2) {
                send(Kind::mouse_button_up, 32, 24);
                send(Kind::mouse_motion, 32, 24);
                send(Kind::mouse_button_down, 32, 24);
                send(Kind::mouse_button_up, 32, 24);
                send(Kind::mouse_motion, 32, 24);
                send(Kind::mouse_button_down, 32, 24);
            }
        }
        const auto progress = word(0x19dc8) >> 8U;
        if (progress != 2 || (word(0x19dc8) & 0xffU) != 6)
            throw std::runtime_error("Production interruption did not reach level two");
        send(Kind::mouse_button_up, 32, 24);
        for (unsigned click = 0; click < 2; ++click) {
            send(Kind::mouse_motion, 8, 64);
            send(Kind::mouse_button_down, 8, 64);
            send(Kind::mouse_button_up, 8, 64);
        }
        send(Kind::mouse_motion, 32, 96);
        send(Kind::mouse_button_down, 32, 96);
        send(Kind::mouse_button_up, 32, 96);
        const auto bays = (word(0x19d2c) << 16U) | word(0x19d2e);
        unsigned bay = 0;
        while (bay < 4 && word(bays + 2U * bay)) ++bay;
        if (bay == 4) throw std::runtime_error("Production interruption has no free bay");
        send(Kind::mouse_motion, 160, 157);
        send(Kind::mouse_button_down, 160, 157);
        if (word(0x19dc6) || (word(0x19dc8) & 0xffU) || word(bays + 2U * bay) != 2
            || deuteros_production_saved_progress(6, word(0x19dee) >> 8U) != progress
            || (word(0x19daa) & 0xffU) != initial_counter)
            throw std::runtime_error("Production interruption did not save progress and return the team");
        send(Kind::mouse_button_up, 160, 157);
        // Re-enter the actual planetary personnel panel through Earth City.
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        send(Kind::mouse_button_up, 32, 24);
        for (unsigned click = 0; click < 2; ++click) {
            send(Kind::mouse_motion, 8, 64);
            send(Kind::mouse_button_down, 8, 64);
            send(Kind::mouse_button_up, 8, 64);
        }
        send(Kind::mouse_motion, 32, 152);
        send(Kind::mouse_button_down, 32, 152);
        const auto panel = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!panel || !panel->native_mode_six_panel || panel->native_mode_six_panel->stop_before_address != 0x326c6
            || word(0x19d1e) != 1 || word(0x19d20) != 0x9dc6)
            throw std::runtime_error("Paused Production panel lacks its previous active-team pointer");
        send(Kind::mouse_button_up, 32, 152);
        const auto y = static_cast<std::uint16_t>(54U + bay * 28U);
        send(Kind::mouse_motion, 72, y);
        const auto hovered = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!hovered || !hovered->native_mode_six_bay_hit || !hovered->native_mode_six_bay_highlight
            || hovered->native_mode_six_bay_hit->slot != bay + 1U)
            throw std::runtime_error("Paused Production bay hover unavailable");
        const auto localized = host.deuteros_amiga_localized_initializer_title_surface(
            "sv", Translator::from_language("sv"));
        if (!localized || !std::ranges::any_of(localized->text_overlays,
                [](const auto& cell) { return cell.utf8 == "Tilldela produktion"; }))
            throw std::runtime_error("Paused Production bay label lacks Swedish localization");
        send(Kind::mouse_button_down, 72, y);
        const auto selected = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!selected || !selected->native_mode_six_bay_selection
            || selected->native_mode_six_bay_selection->team != 2 || word(0x19dc6) != 2
            || word(bays + 2U * bay) != 0)
            throw std::runtime_error("Paused Production bay reselection did not transfer team 2");
        if (!selected->native_mode_six_panel || selected->native_mode_six_panel->stop_before_address != 0x326c6
            || selected->native_mode_six_panel->bay_labels != std::array<std::uint16_t, 4>{0x93, 0x93, 0x93, 0x93})
            throw std::runtime_error("Reselected Production team did not redraw vacant bays");
        const auto vacant = host.deuteros_amiga_localized_initializer_title_surface(
            "sv", Translator::from_language("sv"));
        if (!vacant || std::ranges::count_if(vacant->text_overlays,
                [](const auto& cell) { return cell.utf8 == "Ledig"; }) != 4)
            throw std::runtime_error("Reselected Production bays lack Swedish labels");
        send(Kind::mouse_button_up, 72, y);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        const auto resumed_time = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!resumed_time || !resumed_time->native_callback_action_wait || resumed_time->native_mode_six_panel)
            throw std::runtime_error("Time after bay reselection unavailable");
        send(Kind::mouse_button_up, 32, 24);
        for (unsigned click = 0; click < 2; ++click) {
            send(Kind::mouse_motion, 8, 64);
            send(Kind::mouse_button_down, 8, 64);
            send(Kind::mouse_button_up, 8, 64);
        }
        send(Kind::mouse_motion, 32, 96);
        send(Kind::mouse_button_down, 32, 96);
        const auto resumed_production = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!resumed_production || !resumed_production->native_production_entry || word(0x19dc6) != 2)
            throw std::runtime_error("Production after bay reselection unavailable");
        send(Kind::mouse_button_up, 32, 96);
        unsigned project_slot = 0;
        while (project_slot < 32 && word(0x19e12U + project_slot * 2U) != 6) ++project_slot;
        if (project_slot == 32) throw std::runtime_error("Resumed orbital project absent");
        const auto project_x = static_cast<std::uint16_t>(266U + (project_slot / 16U) * 16U);
        const auto project_y = static_cast<std::uint16_t>(12U + (project_slot % 16U) * 8U);
        send(Kind::mouse_motion, project_x, project_y);
        send(Kind::mouse_button_down, project_x, project_y);
        send(Kind::mouse_button_up, project_x, project_y);
        if (word(0x19dc8) != ((progress << 8U) | 6U) || word(0x19dc6) != 2)
            throw std::runtime_error("Production did not restore saved progress");
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        bool completed = false;
        for (unsigned turn = 0; turn < 300 && !completed; ++turn) {
            for (unsigned pulse = 0; pulse < 64; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(generation);
                if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Resumed Production VBL: " + tick.error);
            }
            completed = (word(0x19daa) & 0xffU) != initial_counter;
            if (!completed) {
                send(Kind::mouse_button_up, 32, 24);
                send(Kind::mouse_motion, 32, 24);
                send(Kind::mouse_button_down, 32, 24);
            }
        }
        if (!completed || word(0x19dc8) != 0 || word(0x19dc6) != 2)
            throw std::runtime_error("Resumed Production did not complete");
        const auto completed_count = word(0x19daa) & 0xffU;
        if (completed_count != initial_counter + 1U || (word(0x19dee) & 0x0fU))
            throw std::runtime_error("Resumed Production did not clear saved progress");
        send(Kind::mouse_button_up, 32, 24);
        for (unsigned click = 0; click < 2; ++click) {
            send(Kind::mouse_motion, 8, 64);
            send(Kind::mouse_button_down, 8, 64);
            send(Kind::mouse_button_up, 8, 64);
        }
        send(Kind::mouse_motion, 32, 96);
        send(Kind::mouse_button_down, 32, 96);
        const auto fresh = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!fresh || !fresh->native_production_entry || word(0x19dc6) != 2)
            throw std::runtime_error("Production after completion unavailable");
        send(Kind::mouse_button_up, 32, 96);

        // $24fa4 calls $25034, whose $25068 loop deducts sixteen words.
        // $24f9c bypasses that call when restoring saved progress.
        const auto resources_and_costs = [&]() {
            const auto snapshot = host.native_runtime_memory_checkpoint();
            if (!snapshot) throw std::runtime_error("Production resource snapshot unavailable");
            const auto byte = [&](std::uint32_t at) {
                const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, at};
                const auto& cells = snapshot->initialized_bytes;
                const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                    [](const auto& cell, const auto& key) { return cell.location < key; });
                if (found == cells.end() || found->location != location)
                    throw std::runtime_error("Production resource byte unavailable");
                return static_cast<unsigned>(found->value);
            };
            const auto read_word = [&](std::uint32_t at) { return (byte(at) << 8U) | byte(at + 1U); };
            std::array<unsigned, 16> available{}, costs{};
            for (unsigned i = 0; i < 16; ++i) {
                available[i] = read_word(0x19d86U + i * 2U);
                costs[i] = read_word(0x19e54U + 5U * 0x28U + 4U + i * 2U);
            }
            return std::pair{available, costs};
        };
        const auto [available, costs] = resources_and_costs();
        if (!std::ranges::any_of(costs, [](unsigned cost) { return cost != 0; }))
            throw std::runtime_error("Orbital project has no resource cost");
        send(Kind::mouse_motion, project_x, project_y);
        send(Kind::mouse_button_down, project_x, project_y);
        send(Kind::mouse_button_up, project_x, project_y);
        const auto [remaining, unchanged_costs] = resources_and_costs();
        if (word(0x19dc8) != 0x0106 || word(0x19dc6) != 2
            || (word(0x19daa) & 0xffU) != completed_count || unchanged_costs != costs)
            throw std::runtime_error("Fresh Production order did not start");
        for (unsigned i = 0; i < 16; ++i)
            if (available[i] < costs[i] || remaining[i] != available[i] - costs[i])
                throw std::runtime_error("Fresh Production resource deduction differs at " + std::to_string(i));
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        bool fresh_completed = false;
        for (unsigned turn = 0; turn < 300 && !fresh_completed; ++turn) {
            for (unsigned pulse = 0; pulse < 64; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(generation);
                if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Fresh Production VBL: " + tick.error);
            }
            fresh_completed = (word(0x19daa) & 0xffU) != completed_count;
            if (!fresh_completed) {
                send(Kind::mouse_button_up, 32, 24);
                send(Kind::mouse_motion, 32, 24);
                send(Kind::mouse_button_down, 32, 24);
            }
        }
        // Time also runs $36858 resource production. The deduction is
        // checked at order time, before those independent stock changes.
        if (!fresh_completed || word(0x19dc8) != 0 || word(0x19dc6) != 2
            || (word(0x19daa) & 0xffU) != completed_count + 1U) {
            throw std::runtime_error("Fresh Production completion=" + std::to_string(fresh_completed)
                + " progress=" + std::to_string(word(0x19dc8)) + " team=" + std::to_string(word(0x19dc6))
                + " count=" + std::to_string(word(0x19daa) & 0xffU) + "/" + std::to_string(completed_count + 1U));
        }
        return;
    }
    bool advanced = false, produced = false;
    bool fractional_advance = false, level_carry = false;
    std::map<std::uint32_t, unsigned> stops;
    unsigned clock_status = 0;
    for (unsigned turn = 0; turn < 300; ++turn) {
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.title_clock_status_applied) {
                ++clock_status;
                ++stops[tick.stop_before_address];
            }
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Production VBL: " + tick.error);
        }
        const auto progress = word(0x19dc8);
        fractional_advance |= (word(0x19dca) & 0xffU) != initial_fraction;
        level_carry |= (progress >> 8U) > (initial_progress >> 8U);
        advanced |= progress != initial_progress || (word(0x19dca) & 0xffU) != initial_fraction;
        if ((word(0x19daa) & 0xffU) != initial_counter) { produced = true; break; }
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
    }
    std::string observed_stops;
    for (const auto& [address, count] : stops)
        observed_stops += " " + std::to_string(address) + "=" + std::to_string(count);
    if (!advanced || !fractional_advance || !level_carry || !produced || word(0x19dc8) != 0 || word(0x19dc6) != 2
        || (word(0x19daa) & 0xffU) != initial_counter + 1U
        || (word(0x19dee) & 0x0fU) != 0)
        throw std::runtime_error("Production order did not complete its first unit: advanced="
            + std::to_string(advanced) + " produced=" + std::to_string(produced)
            + " fraction=" + std::to_string(fractional_advance) + " carry=" + std::to_string(level_carry)
            + " progress=" + std::to_string(word(0x19dc8))
            + " fraction=" + std::to_string(word(0x19dca) & 0xffU)
            + " counter=" + std::to_string(word(0x19daa) & 0xffU)
            + " team=" + std::to_string(word(0x19dc6))
            + " packed=" + std::to_string(word(0x19dee))
            + " clock-status=" + std::to_string(clock_status) + " stops=" + observed_stops
            + " mode=" + std::to_string(word(0x22d34))
            + " effort/fraction=" + std::to_string(word(0x19dca))
            + " countdown=" + std::to_string(word(0x1c396)));

    // Completion clears the active project, so a second unit needs a new
    // Production order through the same live controls.
    send(Kind::mouse_button_up, 32, 24);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    const auto reentered = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!reentered || !reentered->native_production_entry
        || !reentered->native_production_status_layout_return
        || reentered->native_production_status_layout_return->status_word != 2)
        throw std::runtime_error("Completed Production team reentry unavailable");
    send(Kind::mouse_button_up, 32, 96);
    const auto first_count = word(0x19daa) & 0xffU;
    unsigned next_slot = 0;
    while (next_slot < 32 && word(0x19e12U + next_slot * 2U) != 6) ++next_slot;
    if (next_slot == 32) throw std::runtime_error("Completed project absent from Production");
    const auto next_x = static_cast<std::uint16_t>(266U + (next_slot / 16U) * 16U);
    const auto next_y = static_cast<std::uint16_t>(12U + (next_slot % 16U) * 8U);
    send(Kind::mouse_motion, next_x, next_y);
    send(Kind::mouse_button_down, next_x, next_y);
    send(Kind::mouse_button_up, next_x, next_y);
    if (word(0x19dc8) != 0x0106 || word(0x19dc6) != 2
        || (word(0x19daa) & 0xffU) != first_count)
        throw std::runtime_error("Second Production order did not start: progress="
            + std::to_string(word(0x19dc8)) + " team=" + std::to_string(word(0x19dc6))
            + " count=" + std::to_string(word(0x19daa) & 0xffU)
            + " packed=" + std::to_string(word(0x19dee)));
    send(Kind::mouse_motion, 8, 64);
    send(Kind::mouse_button_down, 8, 64);
    send(Kind::mouse_button_up, 8, 64);
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    bool second_produced = false;
    for (unsigned turn = 0; turn < 300 && !second_produced; ++turn) {
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Second Production VBL: " + tick.error);
        }
        second_produced = (word(0x19daa) & 0xffU) != first_count;
        if (!second_produced) {
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
        }
    }
    if (!second_produced || word(0x19dc8) != 0 || (word(0x19daa) & 0xffU) != first_count + 1U
        || (word(0x19dee) & 0x0fU) != 0)
        throw std::runtime_error("Second Production unit did not complete");

    send(Kind::mouse_button_up, 32, 24);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    const auto production_again = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!production_again || !production_again->native_production_entry
        || !production_again->native_production_status_layout_return
        || production_again->native_production_status_layout_return->status_word != 2)
        throw std::runtime_error("Second completed Production reentry unavailable");
    send(Kind::mouse_button_up, 32, 96);
    const auto bays = (word(0x19d2c) << 16U) | word(0x19d2e);
    unsigned bay = 0;
    while (bay < 4 && word(bays + 2U * bay)) ++bay;
    if (bay == 4) throw std::runtime_error("No free planetary bay after Production");
    send(Kind::mouse_motion, 170, 165);
    send(Kind::mouse_button_down, 170, 165);
    if (word(0x19dc6) || word(bays + 2U * bay) != 2 || (word(0x19daa) & 0xffU) != first_count + 1U)
        throw std::runtime_error("Completed Production team did not return to its bay");
    send(Kind::mouse_button_up, 170, 165);
    send(Kind::mouse_motion, 64, 136);
    send(Kind::mouse_button_down, 64, 136);
    const auto research = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!research || !research->native_research_entry || !research->native_research_input_wait
        || research->native_production_entry)
        throw std::runtime_error("Research after Production team transfer unavailable");
    send(Kind::mouse_button_up, 64, 136);
    send(Kind::mouse_motion, 266, 68);
    const auto grid = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!grid || !grid->native_research_descriptor_motion || grid->native_research_descriptor_motion->hit.cell != 6)
        throw std::runtime_error("Research grid after Production team transfer unavailable");

    // Project 5 remains the admitted Hydrogen Methanol Fuel descriptor.
    // Select it using the live grid, then advance the original clock.
    send(Kind::mouse_motion, 266, 52);
    const auto target = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!target || !target->native_research_descriptor_motion || target->native_research_descriptor_motion->hit.cell != 4)
        throw std::runtime_error("Hydrogen Research grid target unavailable");
    const auto before_research = word(0x19ef6) >> 8U;
    if (!before_research || before_research >= 100U)
        throw std::runtime_error("Hydrogen Research is not an incomplete project");
    send(Kind::mouse_button_down, 266, 52);
    const auto selected = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!selected || !selected->native_research_descriptor_service
        || !selected->native_research_descriptor_service->accepted
        || (word(0x19dfe) & 0xffU) != 5)
        throw std::runtime_error("Hydrogen Research selection unavailable");
    send(Kind::mouse_button_up, 266, 52);
    send(Kind::mouse_motion, 8, 64);
    send(Kind::mouse_button_down, 8, 64);
    send(Kind::mouse_button_up, 8, 64);
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    const auto completed_fuel_projects = word(0x1a354);
    bool complete = false;
    for (unsigned turn = 0; turn < 700 && !complete; ++turn) {
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Hydrogen Research VBL: " + tick.error);
        }
        complete = (word(0x19ef6) >> 8U) >= 100U;
        if (!complete) {
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
        }
    }
    if (!complete || word(0x1a354) != completed_fuel_projects + 1U)
        throw std::runtime_error("Hydrogen Research did not complete or update its counter");

    send(Kind::mouse_button_up, 32, 24);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 64, 136);
    send(Kind::mouse_button_down, 64, 136);
    const auto reentry = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!reentry || !reentry->native_research_entry || !reentry->native_research_input_wait)
        throw std::runtime_error("Research after Hydrogen completion unavailable");
    send(Kind::mouse_button_up, 64, 136);
    constexpr unsigned orbital_slot = 5;
    const auto orbital_record = word(0x19e54U + orbital_slot * 0x28U);
    if ((orbital_record >> 8U) != 6 || (orbital_record & 0xffU) != 0
        || (word(0x19e56U + orbital_slot * 0x28U) >> 8U) < 100)
        throw std::runtime_error("Completed orbital Research record differs");
    const auto orbital_x = static_cast<std::uint16_t>(266U + (orbital_slot / 16U) * 16U);
    const auto orbital_y = static_cast<std::uint16_t>(20U + (orbital_slot % 16U) * 8U);
    send(Kind::mouse_motion, orbital_x, orbital_y);
    send(Kind::mouse_button_down, orbital_x, orbital_y);
    const auto detail = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!detail || !detail->native_research_descriptor_service
        || !detail->native_research_descriptor_service->accepted
        || detail->native_research_descriptor_service->localized.id
            != "deuteros.amiga.research.completed-orbital-factory-section-german"
        || !detail->native_research_named_team_status || !detail->native_research_named_team_status->accepted
        || word(0x1a354) != completed_fuel_projects + 1U)
        throw std::runtime_error("Completed orbital Research detail after Hydrogen unavailable");
    if (!detail->native_research_action_return || !detail->native_research_input_wait)
        throw std::runtime_error("Completed orbital input: action="
            + std::to_string(detail->native_research_action_return.has_value()) + " wait="
            + std::to_string(detail->native_research_input_wait.has_value()));
    if (detail->native_research_input_wait->stop_before_address != 0x223f0
        && !detail->native_research_input_wait->waiting_for_release)
        throw std::runtime_error("Completed orbital wait stopped at "
            + std::to_string(detail->native_research_input_wait->stop_before_address)
            + " action=" + std::to_string(detail->native_research_action_return->stop_before_address));
    send(Kind::mouse_button_up, orbital_x, orbital_y);
    // Leave the completed detail and advance the actual clock. The completed
    // project must remain available without completing Hydrogen a second time.
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 24);
    const auto time_hover = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!time_hover || !time_hover->native_earth_city_hover
        || time_hover->native_earth_city_hover->selection.selector_index != 1)
        throw std::runtime_error("Time hover after completed orbital: hover="
            + std::to_string(time_hover && time_hover->native_earth_city_hover
                ? time_hover->native_earth_city_hover->selection.selector_index : 999)
            + " click=" + std::to_string(time_hover && time_hover->native_earth_city_click
                ? time_hover->native_earth_city_click->dispatch.action_target : 0));
    const auto resource_phase = word(0x36848) >> 8U;
    send(Kind::mouse_button_down, 32, 24);
    const auto clock = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!clock || !clock->native_callback_action_wait
        || clock->native_callback_action_wait->phase != DeuterosAmigaActionButtonPhase::waiting_release
        || !clock->native_callback_action_entry || clock->native_callback_action_entry->target != 0x23f60)
        throw std::runtime_error("Time after completed orbital detail: action="
            + std::to_string(clock && clock->native_research_action_return.has_value()) + " wait="
            + std::to_string(clock && clock->native_research_input_wait.has_value()) + " stop="
            + std::to_string(clock && clock->native_research_input_wait
                ? clock->native_research_input_wait->stop_before_address : 0)
            + " installed=" + std::to_string(word(0x222b2)) + "," + std::to_string(word(0x222b4))
            + " earth=" + std::to_string(clock && clock->native_earth_city_input_gate.has_value())
            + " hover=" + std::to_string(clock && clock->native_earth_city_hover.has_value()));
    for (unsigned pulse = 0; pulse < 64; ++pulse) {
        const auto tick = host.tick_deuteros_amiga_vblank(generation);
        if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
            throw std::runtime_error("Time after completed orbital detail: " + tick.error);
    }
    if (word(0x1a354) != completed_fuel_projects + 1U
        || (word(0x19e56U + orbital_slot * 0x28U) >> 8U) < 100U)
        throw std::runtime_error("Completed Research changed after Time");
    // Completing Hydrogen raises the initial fuel-project count to 15.
    // $3684a then enters $36858 on a real Time turn and advances $36848.
    if (completed_fuel_projects != 14 || (word(0x36848) >> 8U) != ((resource_phase + 1U) & 0xffU))
        throw std::runtime_error("Hydrogen did not activate resource production: count="
            + std::to_string(completed_fuel_projects + 1U) + " phase="
            + std::to_string(resource_phase) + "/" + std::to_string(word(0x36848) >> 8U));
    send(Kind::mouse_button_up, 32, 24);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    const auto production_after_research = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!production_after_research || !production_after_research->native_production_entry
        || !production_after_research->native_production_status_layout_return)
        throw std::runtime_error("Production after completed orbital detail unavailable");
    send(Kind::mouse_button_up, 32, 96);
}

} // namespace eon::test

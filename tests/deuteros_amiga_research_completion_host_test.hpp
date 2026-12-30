#pragma once

#include "engine/runtime_host.hpp"
#include "i18n.hpp"
#include "deuteros_amiga_shuttle_time_shuttle_host_test.hpp"
#include "deuteros_amiga_new_shuttle_resources_host_test.hpp"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>

namespace eon::test {

// The chain contains hundreds of optional receipts. Keep long-lived test
// snapshots on the heap so the continuous route fits default thread stacks.
inline std::unique_ptr<DeuterosAmigaTitleDependencyChainCheckpoint>
heap_deuteros_amiga_checkpoint(const RuntimeHost& host) {
    auto snapshot = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!snapshot) return {};
    return std::make_unique<DeuterosAmigaTitleDependencyChainCheckpoint>(std::move(*snapshot));
}

// Continue the genuine Amiga session after the continuous Research test.
inline void check_deuteros_amiga_research_completion_host(RuntimeHost& host, bool research_reentry = false) {
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    const auto state = heap_deuteros_amiga_checkpoint(host);
    if (!state || !state->native_callback_action_wait)
        throw std::runtime_error("Deuteros completion lacks the Time input wait");
    const auto generation = state->native_callback_action_wait->generation;
    const auto word_at = [&host](std::uint32_t address) {
        const auto snapshot = host.native_runtime_memory_checkpoint();
        if (!snapshot) throw std::runtime_error("Deuteros completion memory unavailable");
        const auto byte = [&](std::uint32_t at) {
            const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, at};
            const auto& cells = snapshot->initialized_bytes;
            const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                [](const auto& cell, const auto& key) { return cell.location < key; });
            if (found == cells.end() || found->location != location)
                throw std::runtime_error("Deuteros completion memory word is unowned");
            return static_cast<unsigned>(found->value);
        };
        return (byte(address) << 8U) | byte(address + 1U);
    };
    const auto translator = Translator::from_language("sv");
    bool near_completion = false, localized_completion = false;
    const auto check_localization = [&] {
        if (!near_completion || localized_completion) return;
        const auto current = heap_deuteros_amiga_checkpoint(host);
        if (!current || !current->native_research_descriptor_service) return;
        const auto& descriptor = *current->native_research_descriptor_service;
        if (!descriptor.accepted || !descriptor.localized.id.starts_with(
                "deuteros.amiga.research.completed-hydrogen-methanol-fuel")) return;
        if ((descriptor.stop_before_address != 0x25410 && descriptor.stop_before_address != 0x25178
                && descriptor.stop_before_address != 0x252c6) || !current->native_research_named_team_status
            || !current->native_research_named_team_status->accepted)
            throw std::runtime_error("Deuteros completed Research receipts unavailable");
        const auto surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
        if (!surface) throw std::runtime_error("Deuteros completed Research surface unavailable");
        for (const auto label : {"Hydrogen Methanol Fuel", "Hydrogen", "Methane"}) {
            const auto translated = translator.translate(label);
            if (!std::ranges::any_of(surface->text_overlays, [&](const auto& overlay) {
                    return overlay.utf8 == translated;
                }))
                throw std::runtime_error(std::string("Deuteros completed Research translation missing: ") + label);
        }
        localized_completion = true;
    };
    const auto send = [&](Kind kind, std::uint16_t x, std::uint16_t y) {
        const auto result = host.observe_deuteros_amiga_sdl_input_event({kind, 0,
            static_cast<std::uint8_t>(kind == Kind::mouse_motion ? 0 : 1),
            static_cast<std::uint16_t>(kind == Kind::mouse_button_down ? 0x4000 : 0), x, y, false});
        if (!result.accepted || result.title_hit_selection_boundary)
            throw std::runtime_error("Deuteros completion input " + std::to_string(static_cast<unsigned>(kind))
                + " at " + std::to_string(x) + "," + std::to_string(y) + ": "
                + result.title_hit_selection_boundary.value_or(result.error));
        check_localization();
    };
    const auto initial_stock = word_at(0x19da2);
    if ((word_at(0x19dfe) & 0xffU) != 5U)
        throw std::runtime_error("Deuteros completion selected project is not Hydrogen/Methanol: "
            + std::to_string(word_at(0x19dfe) & 0xffU));
    unsigned turn = 0;
    for (; turn < 700; ++turn) {
        const auto progress = word_at(0x19ef6) >> 8U;
        if (progress >= 100U) break;
        near_completion |= progress >= 89U;
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Deuteros completion VBL: " + tick.error);
        }
        check_localization();
    }
    // Release Time, then open the completed project to check its displayed
    // detail and localized labels.
    send(Kind::mouse_button_up, 32, 24);
    check_localization();
    if (!localized_completion) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
        send(Kind::mouse_motion, 64, 136);
        send(Kind::mouse_button_down, 64, 136);
        send(Kind::mouse_button_up, 64, 136);
        send(Kind::mouse_motion, 266, 52);
        send(Kind::mouse_button_down, 266, 52);
        check_localization();
        send(Kind::mouse_button_up, 266, 52);
    }
    if (turn == 700 || (word_at(0x19ef6) >> 8U) < 100U || word_at(0x19da2) <= initial_stock
        || word_at(0x416ec) != 0x52 || !localized_completion)
        throw std::runtime_error("Deuteros Research completion unavailable: turns=" + std::to_string(turn)
            + " progress=" + std::to_string(word_at(0x19ef6) >> 8U)
            + " stock=" + std::to_string(initial_stock) + "/" + std::to_string(word_at(0x19da2))
            + " sprite=" + std::to_string(word_at(0x416ec))
            + " localized=" + std::to_string(localized_completion));
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    const auto production = heap_deuteros_amiga_checkpoint(host);
    if (!production || !production->native_production_entry)
        throw std::runtime_error("Deuteros Production after Research completion unavailable");
    send(Kind::mouse_button_up, 32, 96);
    const auto check_overlay = [&](const std::string& expected) {
        const auto surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
        if (!surface || !std::ranges::any_of(surface->text_overlays, [&](const auto& text) {
            return text.utf8 == expected;
        })) throw std::runtime_error("Deuteros Production translation missing: " + expected);
    };
    const auto production_team = word_at(0x19dc6);
    if (!research_reentry || production_team) {
    if (!research_reentry && production_team != 2)
        throw std::runtime_error("Deuteros Production team 2 unavailable");
    const auto bays = (word_at(0x19d2c) << 16U) | word_at(0x19d2e);
    unsigned free_bay = 0;
    while (free_bay < 4U && word_at(bays + 2U * free_bay)) ++free_bay;
    if (free_bay == 4U) throw std::runtime_error("Deuteros Production has no free bay");
    send(Kind::mouse_motion, 160, 157);
    check_overlay("Skicka team till dockan");
    send(Kind::mouse_button_down, 160, 157);
    if (word_at(0x19dc6) != 0 || word_at(bays + 2U * free_bay) != production_team
        || word_at(0x19e4a) != 0)
        throw std::runtime_error("Deuteros Production did not transfer its selected team to a free bay");
    const auto clicked = heap_deuteros_amiga_checkpoint(host);
    if (!clicked || !clicked->native_earth_city_input_gate
        || clicked->native_earth_city_input_gate->boundary != DeuterosAmigaEarthCityInputBoundary::waiting_for_release
        || word_at(0x1ffd8) >> 8U != 0)
        throw std::runtime_error("Deuteros Production click did not reach its release wait");
    send(Kind::mouse_button_up, 160, 157);
    }
    if (research_reentry) {
        for (unsigned click = 0; click < 2; ++click) {
            send(Kind::mouse_motion, 8, 64);
            send(Kind::mouse_button_down, 8, 64);
            send(Kind::mouse_button_up, 8, 64);
        }
    }
    if (!research_reentry) {
        send(Kind::mouse_motion, 32, 24);
        const auto motion = heap_deuteros_amiga_checkpoint(host);
        if (!motion || !motion->native_earth_city_dispatch || !motion->native_earth_city_hover
            || motion->native_earth_city_hover->selection.dispatch_target != 0x23f60)
            throw std::runtime_error("Deuteros Production navigation did not select Time");
        send(Kind::mouse_button_down, 32, 24);
        const auto time = heap_deuteros_amiga_checkpoint(host);
        if (!time || !time->native_callback_action_wait || time->native_production_entry)
            throw std::runtime_error("Deuteros Production to Time navigation unavailable");
        send(Kind::mouse_button_up, 32, 24);
        const auto tick = host.tick_deuteros_amiga_vblank(generation);
        if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
            throw std::runtime_error("Deuteros Production to Time VBL unavailable: " + tick.error);
        return;
    }
    send(Kind::mouse_motion, 64, 136);
    const auto motion = heap_deuteros_amiga_checkpoint(host);
    if (!motion || !motion->native_earth_city_dispatch || !motion->native_earth_city_hover)
        throw std::runtime_error(std::string("Production navigation motion: dispatch=")
            + (motion && motion->native_earth_city_dispatch ? "yes" : "no") + " hover="
            + (motion && motion->native_earth_city_hover ? "yes" : "no"));
    if (motion->native_earth_city_hover->selection.selector_index != 16)
        throw std::runtime_error("Deuteros Production navigation did not select Research");
    send(Kind::mouse_button_down, 64, 136);
    const auto research = heap_deuteros_amiga_checkpoint(host);
    if (!research || !research->native_research_entry || !research->native_research_input_wait
        || !research->native_research_action_return || !research->native_research_named_team_status
        || research->native_production_entry || word_at(0x1c5da) != 0x0d22)
        throw std::runtime_error(std::string("Deuteros completed Research reentry: entry=")
            + (research && research->native_research_entry ? "yes" : "no") + " wait="
            + (research && research->native_research_input_wait ? "yes" : "no") + " action="
            + (research && research->native_research_action_return ? "yes" : "no") + " named="
            + (research && research->native_research_named_team_status ? "yes" : "no") + " production="
            + (research && research->native_production_entry ? "yes" : "no"));
    check_overlay(std::string(translator.translate("Hydrogen")));
    check_overlay(std::string(translator.translate("Methane")));
    send(Kind::mouse_button_up, 64, 136);
    send(Kind::mouse_motion, 266, 68);
    const auto grid = heap_deuteros_amiga_checkpoint(host);
    if (!grid || !grid->native_research_descriptor_motion || grid->native_research_descriptor_motion->hit.cell != 6)
        throw std::runtime_error("Deuteros completed Research reentry grid unavailable");
    // Both shuttle components are initially available. Select and advance
    // them through the same live controls used by the player.
    for (unsigned item : {3U, 4U}) {
        const auto y = static_cast<std::uint16_t>(20U + (item - 1U) * 8U);
        send(Kind::mouse_motion, 266, y);
        auto selection = heap_deuteros_amiga_checkpoint(host);
        if (!selection || !selection->native_research_descriptor_motion
            || selection->native_research_descriptor_motion->hit.cell != item - 1U)
            throw std::runtime_error("Deuteros shuttle Research grid differs");
        send(Kind::mouse_button_down, 266, y);
        selection = heap_deuteros_amiga_checkpoint(host);
        if (!selection || !selection->native_research_descriptor_service
            || !selection->native_research_descriptor_service->accepted)
            throw std::runtime_error("Deuteros shuttle Research selection unavailable: "
                + (selection && selection->native_research_descriptor_service
                    ? selection->native_research_descriptor_service->error : std::string("no receipt")));
        send(Kind::mouse_button_up, 266, y);
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        selection = heap_deuteros_amiga_checkpoint(host);
        if (!selection || !selection->native_callback_action_wait)
            throw std::runtime_error("Deuteros shuttle Research Time unavailable");
        unsigned turns = 0;
        const auto progress_address = 0x19e56U + (item - 1U) * 0x28U;
        for (; turns < 700 && (word_at(progress_address) >> 8U) < 100U; ++turns) {
            for (unsigned pulse = 0; pulse < 64; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(generation);
                if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Deuteros shuttle Research VBL: " + tick.error);
            }
            if ((word_at(progress_address) >> 8U) >= 100U) break;
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
        }
        if ((word_at(progress_address) >> 8U) < 100U)
            throw std::runtime_error("Deuteros shuttle Research did not complete: " + std::to_string(item));
        send(Kind::mouse_button_up, 32, 24);
        for (unsigned click = 0; click < 2; ++click) {
            send(Kind::mouse_motion, 8, 64);
            send(Kind::mouse_button_down, 8, 64);
            send(Kind::mouse_button_up, 8, 64);
        }
        send(Kind::mouse_motion, 64, 136);
        send(Kind::mouse_button_down, 64, 136);
        selection = heap_deuteros_amiga_checkpoint(host);
        if (!selection || !selection->native_research_entry)
            throw std::runtime_error("Deuteros shuttle Research reentry unavailable");
        send(Kind::mouse_button_up, 64, 136);
    }
    // Both completed shuttle components must be available on the actual
    // Production grid. Hover each cell and verify the localized label.
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    // Research has returned team 2 to its planetary bay. Select it through
    // the personnel panel before placing the Production order.
    if (word_at(0x19dc6) == 0) {
    send(Kind::mouse_motion, 32, 152);
    send(Kind::mouse_button_down, 32, 152);
    const auto panel = heap_deuteros_amiga_checkpoint(host);
    if (!panel || !panel->native_mode_six_panel)
        throw std::runtime_error("Deuteros shuttle personnel panel unavailable");
    send(Kind::mouse_button_up, 32, 152);
    const auto bays = (word_at(0x19d2c) << 16U) | word_at(0x19d2e);
    unsigned bay = 0;
    while (bay < 4U && word_at(bays + 2U * bay) != 2) ++bay;
    if (bay == 4U) throw std::runtime_error("Deuteros shuttle team 2 not in a bay");
    const auto bay_y = static_cast<std::uint16_t>(54U + bay * 28U);
    send(Kind::mouse_motion, 72, bay_y);
    send(Kind::mouse_button_down, 72, bay_y);
    const auto selected = heap_deuteros_amiga_checkpoint(host);
    if (!selected || !selected->native_mode_six_bay_selection
        || selected->native_mode_six_bay_selection->team != 2 || word_at(0x19dc6) != 2)
        throw std::runtime_error("Deuteros shuttle team 2 selection unavailable");
    send(Kind::mouse_button_up, 72, bay_y);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    auto production_entry = heap_deuteros_amiga_checkpoint(host);
    if (!production_entry || !production_entry->native_production_entry)
        throw std::runtime_error("Deuteros shuttle Production entry unavailable");
    if (word_at(0x19dc6) != 2) throw std::runtime_error("Deuteros shuttle Production lost team 2");
    send(Kind::mouse_button_up, 32, 96);
    // Entering Production can retain the same selector as the first grid
    // cell. Move through Deselect to force the original changed-selector draw.
    send(Kind::mouse_motion, 160, 157);
    for (unsigned item : {3U, 4U}) {
        unsigned cell = 0;
        for (; cell < 32U && word_at(0x19e12U + cell * 2U) != item; ++cell) {}
        if (cell == 32U) throw std::runtime_error("Deuteros shuttle Production cell unavailable");
        const auto x = static_cast<std::uint16_t>(266U + (cell / 16U) * 16U);
        const auto y = static_cast<std::uint16_t>(12U + (cell % 16U) * 8U);
        send(Kind::mouse_motion, x, y);
        const auto surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
        const auto expected = translator.translate(item == 3U ? "Shuttle Chassis" : "Shuttle Drive Unit");
        if (!surface || !std::ranges::any_of(surface->text_overlays, [&](const auto& overlay) {
                return overlay.utf8 == expected;
            }))
            throw std::runtime_error("Deuteros shuttle Production label unavailable: " + std::to_string(item));
    }
    unsigned chassis_cell = 0;
    for (; chassis_cell < 32U && word_at(0x19e12U + chassis_cell * 2U) != 3U; ++chassis_cell) {}
    if (chassis_cell == 32U) throw std::runtime_error("Deuteros chassis Production cell unavailable");
    const auto chassis_x = static_cast<std::uint16_t>(266U + (chassis_cell / 16U) * 16U);
    const auto chassis_y = static_cast<std::uint16_t>(12U + (chassis_cell % 16U) * 8U);
    send(Kind::mouse_motion, chassis_x, chassis_y);
    send(Kind::mouse_button_down, chassis_x, chassis_y);
    const auto ordered = heap_deuteros_amiga_checkpoint(host);
    if (!ordered || !ordered->native_production_status_known_text
        || !ordered->native_production_status_known_text->accepted
        || ordered->native_production_status_known_text->text_key
            != "deuteros.amiga.research.completed-shuttle-chassis-german"
        || word_at(0x19dc8) != 0x0103 || word_at(0x19dc6) != 2)
        throw std::runtime_error("Deuteros chassis Production order unavailable");
    send(Kind::mouse_button_up, chassis_x, chassis_y);
    const auto initial_chassis = word_at(0x19da8) >> 8U;
    send(Kind::mouse_motion, 8, 64);
    send(Kind::mouse_button_down, 8, 64);
    send(Kind::mouse_button_up, 8, 64);
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    const auto time = heap_deuteros_amiga_checkpoint(host);
    if (!time || !time->native_callback_action_wait)
        throw std::runtime_error("Deuteros chassis Production Time wait unavailable");
    bool completed_chassis = false;
    for (unsigned turn = 0; turn < 700U; ++turn) {
        for (unsigned pulse = 0; pulse < 64U; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Deuteros chassis Production VBL: " + tick.error);
        }
        if ((word_at(0x19da8) >> 8U) != initial_chassis) {
            completed_chassis = true;
            break;
        }
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
    }
    if (!completed_chassis || (word_at(0x19da8) >> 8U) != initial_chassis + 1U
        || word_at(0x19dc8) != 0 || word_at(0x19dc6) != 2)
        throw std::runtime_error("Deuteros chassis Production did not complete: initial="
            + std::to_string(initial_chassis) + " stock=" + std::to_string(word_at(0x19da8) >> 8U)
            + " progress=" + std::to_string(word_at(0x19dc8))
            + " effort/fraction=" + std::to_string(word_at(0x19dca))
            + " team=" + std::to_string(word_at(0x19dc6))
            + " team_record=" + std::to_string(word_at(0x197ca))
            + "/" + std::to_string(word_at(0x197cc)));
    send(Kind::mouse_button_up, 32, 24);
    // The Drive Unit uses the other nibble of the chassis/drive stock word.
    // Reopen Production through the title controls and place a new order.
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    const auto drive_entry = heap_deuteros_amiga_checkpoint(host);
    if (!drive_entry || !drive_entry->native_production_entry
        || !drive_entry->native_production_status_layout_return
        || drive_entry->native_production_status_layout_return->status_word != 2)
        throw std::runtime_error("Deuteros shuttle Drive Production reentry unavailable");
    send(Kind::mouse_button_up, 32, 96);
    unsigned drive_cell = 0;
    for (; drive_cell < 32U && word_at(0x19e12U + drive_cell * 2U) != 4U; ++drive_cell) {}
    if (drive_cell == 32U) throw std::runtime_error("Deuteros Drive Production cell unavailable");
    const auto drive_x = static_cast<std::uint16_t>(266U + (drive_cell / 16U) * 16U);
    const auto drive_y = static_cast<std::uint16_t>(12U + (drive_cell % 16U) * 8U);
    const auto initial_drive = word_at(0x19da8) & 0xffU;
    send(Kind::mouse_motion, drive_x, drive_y);
    send(Kind::mouse_button_down, drive_x, drive_y);
    const auto drive_order = heap_deuteros_amiga_checkpoint(host);
    if (!drive_order || !drive_order->native_production_status_known_text
        || !drive_order->native_production_status_known_text->accepted
        || drive_order->native_production_status_known_text->text_key
            != "deuteros.amiga.research.completed-shuttle-drive-unit-german"
        || word_at(0x19dc8) != 0x0104 || word_at(0x19dc6) != 2
        || (word_at(0x19da8) & 0xffU) != initial_drive)
        throw std::runtime_error("Deuteros shuttle Drive order unavailable");
    send(Kind::mouse_button_up, drive_x, drive_y);
    send(Kind::mouse_motion, 8, 64);
    send(Kind::mouse_button_down, 8, 64);
    send(Kind::mouse_button_up, 8, 64);
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    const auto drive_time = heap_deuteros_amiga_checkpoint(host);
    if (!drive_time || !drive_time->native_callback_action_wait)
        throw std::runtime_error("Deuteros shuttle Drive Time wait unavailable");
    bool completed_drive = false;
    for (unsigned turn = 0; turn < 700U && !completed_drive; ++turn) {
        for (unsigned pulse = 0; pulse < 64U; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Deuteros shuttle Drive VBL: " + tick.error);
        }
        completed_drive = (word_at(0x19da8) & 0xffU) != initial_drive;
        if (!completed_drive) {
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
        }
    }
    if (!completed_drive || word_at(0x19dc8) != 0 || word_at(0x19dc6) != 2
        || (word_at(0x19da8) & 0xffU) != initial_drive + 1U
        || (word_at(0x19da8) >> 8U) != initial_chassis + 1U)
        throw std::runtime_error("Deuteros shuttle Drive Production did not complete");
    send(Kind::mouse_button_up, 32, 24);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 64, 136);
    send(Kind::mouse_button_down, 64, 136);
    const auto orbital_research = heap_deuteros_amiga_checkpoint(host);
    if (!orbital_research || !orbital_research->native_research_entry)
        throw std::runtime_error("Deuteros orbital Research reentry unavailable");
    send(Kind::mouse_button_up, 64, 136);
    send(Kind::mouse_motion, 266, 60);
    send(Kind::mouse_button_down, 266, 60);
    const auto orbital_selection = heap_deuteros_amiga_checkpoint(host);
    if (!orbital_selection || !orbital_selection->native_research_descriptor_service
        || !orbital_selection->native_research_descriptor_service->accepted
        || !orbital_selection->native_research_descriptor_service->localized.id.starts_with(
            "deuteros.amiga.research.orbital-factory-section"))
        throw std::runtime_error("Deuteros orbital Research selection unavailable");
    send(Kind::mouse_button_up, 266, 60);
    send(Kind::mouse_motion, 8, 64);
    send(Kind::mouse_button_down, 8, 64);
    send(Kind::mouse_button_up, 8, 64);
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    const auto orbital_time = heap_deuteros_amiga_checkpoint(host);
    if (!orbital_time || !orbital_time->native_callback_action_wait)
        throw std::runtime_error("Deuteros orbital Research Time unavailable");
    bool researched_orbital = false;
    for (unsigned turn = 0; turn < 700U && !researched_orbital; ++turn) {
        for (unsigned pulse = 0; pulse < 64U; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Deuteros orbital Research VBL: " + tick.error);
        }
        researched_orbital = (word_at(0x19e56U + 5U * 0x28U) >> 8U) >= 100U;
        if (!researched_orbital) {
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
        }
    }
    if (!researched_orbital) throw std::runtime_error("Deuteros orbital Research did not complete");
    send(Kind::mouse_button_up, 32, 24);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    const auto orbital_entry = heap_deuteros_amiga_checkpoint(host);
    if (!orbital_entry || !orbital_entry->native_production_entry)
        throw std::runtime_error("Deuteros orbital Production reentry unavailable");
    send(Kind::mouse_button_up, 32, 96);
    unsigned orbital_cell = 0;
    for (; orbital_cell < 32U && word_at(0x19e12U + orbital_cell * 2U) != 6U; ++orbital_cell) {}
    if (orbital_cell == 32U) throw std::runtime_error("Deuteros orbital Production cell unavailable");
    const auto orbital_x = static_cast<std::uint16_t>(266U + (orbital_cell / 16U) * 16U);
    const auto orbital_y = static_cast<std::uint16_t>(12U + (orbital_cell % 16U) * 8U);
    const auto initial_orbital = word_at(0x19daa) & 0xffU;
    send(Kind::mouse_motion, orbital_x, orbital_y);
    send(Kind::mouse_button_down, orbital_x, orbital_y);
    if (word_at(0x19dc8) != 0x0106 || word_at(0x19dc6) != 2
        || (word_at(0x19daa) & 0xffU) != initial_orbital)
        throw std::runtime_error("Deuteros orbital Production order unavailable");
    send(Kind::mouse_button_up, orbital_x, orbital_y);
    send(Kind::mouse_motion, 8, 64);
    send(Kind::mouse_button_down, 8, 64);
    send(Kind::mouse_button_up, 8, 64);
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    const auto orbital_build_time = heap_deuteros_amiga_checkpoint(host);
    if (!orbital_build_time || !orbital_build_time->native_callback_action_wait)
        throw std::runtime_error("Deuteros orbital Production Time unavailable");
    bool built_orbital = false;
    for (unsigned turn = 0; turn < 700U && !built_orbital; ++turn) {
        for (unsigned pulse = 0; pulse < 64U; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Deuteros orbital Production VBL: " + tick.error);
        }
        built_orbital = (word_at(0x19daa) & 0xffU) != initial_orbital;
        if (!built_orbital) {
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
        }
    }
    if (!built_orbital || word_at(0x19dc8) != 0 || word_at(0x19dc6) != 2
        || (word_at(0x19daa) & 0xffU) != initial_orbital + 1U)
        throw std::runtime_error("Deuteros orbital Production did not complete");
    send(Kind::mouse_button_up, 32, 24);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    send(Kind::mouse_button_up, 32, 96);
    send(Kind::mouse_motion, 160, 157);
    send(Kind::mouse_button_down, 160, 157);
    if (word_at(0x19dc6) != 0)
        throw std::runtime_error("Deuteros New Shuttle requires returned Production team");
    send(Kind::mouse_button_up, 160, 157);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 152);
    send(Kind::mouse_button_down, 32, 152);
    const auto shuttle_panel = heap_deuteros_amiga_checkpoint(host);
    if (!shuttle_panel || !shuttle_panel->native_mode_six_panel)
        throw std::runtime_error("Deuteros New Shuttle panel unavailable");
    const auto panel_surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
    if (!panel_surface) throw std::runtime_error("Deuteros New Shuttle panel surface unavailable");
    for (unsigned slot = 0; slot < 4; ++slot) {
        const bool occupied = word_at(0x19e0aU + slot * 2U) != 0;
        const unsigned y = 68U + slot * 24U - (occupied ? 8U : 0U);
        const auto label = occupied ? "Hantverkare" : "Ledig";
        if (!std::ranges::any_of(panel_surface->text_overlays, [&](const auto& cell) {
                return cell.utf8 == label && cell.x == 80 && cell.y == y;
            }))
            throw std::runtime_error("Deuteros New Shuttle panel bay localization differs");
    }
    send(Kind::mouse_button_up, 32, 152);
    const auto chassis_before = word_at(0x19da8) >> 8U;
    const DeuterosNewShuttleStocks stocks_before{
        static_cast<std::uint16_t>(word_at(0x19da8)),static_cast<std::uint16_t>(word_at(0x19db4))};
    const auto lower_before = word_at(0x1301e);
    send(Kind::mouse_motion, 80, 16);
    check_overlay(std::string(translator.translate("New Shuttle")));
    send(Kind::mouse_button_down, 80, 16);
    check_deuteros_new_shuttle_stocks(stocks_before, {
        static_cast<std::uint16_t>(word_at(0x19da8)),static_cast<std::uint16_t>(word_at(0x19db4))});
    if (!chassis_before || (word_at(0x19da8) >> 8U) != chassis_before - 1U
        || word_at(0x19e04) != 1 || (word_at(0x1a378) & 0xffU) != 1
        || word_at(0x1301e) != (lower_before | 0x10U))
        throw std::runtime_error("Deuteros New Shuttle did not consume chassis and unlock selection");
    const auto earth = heap_deuteros_amiga_checkpoint(host);
    if (!earth || !earth->native_earth_city_callback_return
        || !earth->native_earth_city_input_gate
        || earth->native_earth_city_input_gate->generation != generation
        || word_at(0x222b2) != 2 || word_at(0x222b4) != 0x16ec)
        throw std::runtime_error("Deuteros New Shuttle did not return to Earth City");
    const auto earth_surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
    unsigned occupied_bays = 0;
    for (unsigned slot = 0; slot < 4; ++slot) occupied_bays += word_at(0x19e0aU + slot * 2U) != 0;
    if (!earth_surface || std::ranges::count_if(earth_surface->text_overlays,
            [](const auto& cell) { return cell.utf8 == "Ledig"; }) != 4 - occupied_bays)
        throw std::runtime_error("Deuteros New Shuttle Earth bays lack localized labels");
    if (std::ranges::count_if(earth_surface->text_overlays,
            [](const auto& cell) { return cell.utf8 == "Hantverkare"; }) != occupied_bays)
        throw std::runtime_error("Deuteros New Shuttle occupied bays lack localized labels");
    send(Kind::mouse_button_up, 80, 16);
    if (std::getenv("EON_TEST_SHUTTLE_SELECTION")) {
        send(Kind::mouse_motion, 24, 128);
        send(Kind::mouse_motion, 25, 128);
        const auto hover = heap_deuteros_amiga_checkpoint(host);
        if (!hover || !hover->native_earth_city_hover
            || hover->native_earth_city_hover->selection.selector_identity != 0x13
            || hover->native_earth_city_hover->selection.dispatch_target != 0x30118)
            throw std::runtime_error("Deuteros shuttle selection hover unavailable");
        if (!hover->native_graphics_compatibility)
            throw std::runtime_error("Deuteros shuttle hover lacks display");
        const auto second_rect = hover->native_graphics_compatibility->display_base + 171U * 40U + 16U;
        const auto second_before = word_at(second_rect);
        const auto second_plane_before = word_at(second_rect + 0x1f40U);
        send(Kind::mouse_button_down, 24, 128);
        const auto selected = heap_deuteros_amiga_checkpoint(host);
        if (!selected || !selected->native_earth_city_click
            || (selected->native_earth_city_click->dispatch.stop_before_address != 0x2d4aa
                && selected->native_earth_city_click->dispatch.stop_before_address != 0x30870
                && selected->native_earth_city_click->dispatch.stop_before_address != 0x3083a
                && selected->native_earth_city_click->dispatch.stop_before_address != 0x307fa
                && selected->native_earth_city_click->dispatch.stop_before_address != 0x30720
                && selected->native_earth_city_click->dispatch.stop_before_address != 0x306ee
                && selected->native_earth_city_click->dispatch.stop_before_address != 0x306be
                && selected->native_earth_city_click->dispatch.stop_before_address != 0x306b8
                && selected->native_earth_city_click->dispatch.stop_before_address != 0x30694
                && selected->native_earth_city_click->dispatch.stop_before_address != 0x3027a)
            || (word_at(0x1a378) & 0xffU) != 1
            || !selected->native_graphics_compatibility
            || (word_at(0x1be86) >> 8U) != 2 || word_at(0x19d32) != 0xa376
            || word_at(0x3f77e) != 2 || (word_at(0x3f7be) & 3U) != 3U)
            throw std::runtime_error("Deuteros shuttle selection did not enter its owned panel prefix");
        for (unsigned i = 0; i < 7; ++i)
            if (word_at(0x3f7c2U + 2U * i) != word_at(0x3fb7aU + 2U * i)
                || word_at(0x3f7d0U + 2U * i) != word_at(0x3fb7aU + 2U * i))
                throw std::runtime_error("Deuteros shuttle panel descriptor differs");
        const auto display = selected->native_graphics_compatibility->display_base;
        if (word_at(display + 154U * 40U + 20U) != 0x5fe0
            || word_at(display + 154U * 40U + 20U + 0x1f40U) != 0x3f80
            || word_at(second_rect) != second_before
            || word_at(second_rect + 0x1f40U) != second_plane_before
            || word_at(0x410c8) != 4 || word_at(0x410ca) != 0x8008
            || word_at(0x410cc) != 1 || word_at(0x410ce) != 8)
            throw std::runtime_error("Deuteros shuttle panel source graphics differ");
        const auto translated = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
        const auto localized = host.deuteros_amiga_title_planar_surface();
        if (!localized || !translated || !std::ranges::any_of(translated->text_overlays, [](const auto& text) {
                return text.utf8 == "Jorden";
            }))
            throw std::runtime_error("Deuteros shuttle Earth localization is unavailable");
        // The new shuttle's owned fuel byte is zero. Its numeric field
        // begins immediately after the source stream's second position.
        if (selected->native_earth_city_click->dispatch.stop_before_address == 0x2d4aa
            || selected->native_earth_city_click->dispatch.stop_before_address == 0x30870
            || selected->native_earth_city_click->dispatch.stop_before_address == 0x3083a
            || selected->native_earth_city_click->dispatch.stop_before_address == 0x30720
            || selected->native_earth_city_click->dispatch.stop_before_address == 0x307fa) {
            const auto fuel = word_at(0x1a37c) >> 8U;
            const auto final_stop=selected->native_earth_city_click->dispatch.stop_before_address == 0x2d4aa
                ? 0x30870U : selected->native_earth_city_click->dispatch.stop_before_address;
            if (fuel != 0 || (final_stop != 0x30870
                && (word_at(0x1f96c) != 0x0001 || word_at(0x1f96e) != 0xf95c)))
                throw std::runtime_error("Deuteros shuttle fuel value lacks its selected colour");
            const unsigned start = 9U * 160U + ((word_at(0x1c5da) == 0x0d22) ? 11U :
                (word_at(0x1c5da) == 0x0d0c) ? 8U : 7U);
            // Check the digit's planar pixels in the actual published frame.
            const auto snapshot = host.native_runtime_memory_checkpoint();
            if (!snapshot) throw std::runtime_error("Deuteros shuttle fuel memory unavailable");
            const auto byte_at = [&](unsigned at) {
                const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, at};
                const auto& cells = snapshot->initialized_bytes;
                const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                    [](const auto& cell, const auto& key) { return cell.location < key; });
                if (found == cells.end() || found->location != location)
                    throw std::runtime_error("Deuteros shuttle fuel digit is unowned");
                return found->value;
            };
            const unsigned digit = start;
            for (unsigned y = 0; y < 8; ++y) for (unsigned bit = 0; bit < 8; ++bit) {
                unsigned index = 0;
                for (unsigned plane = 0; plane < 4; ++plane)
                    index |= ((byte_at(display + digit + y * 40U + plane * 0x1f40U) >> (7U-bit)) & 1U) << plane;
                const auto pixel = (36U + y) * 320U + (digit % 40U) * 8U + bit;
                if (!localized->valid_pixels[pixel] || localized->color_indices[pixel] != index)
                    throw std::runtime_error("Deuteros shuttle fuel digit is not published");
            }
            const unsigned crew = 16U * 160U + 2U;
            const unsigned crew_width = word_at(0x1c5da) == 0x0d0c ? 10U : 6U;
            for (unsigned x = 0; x < crew_width + 2U; ++x)
                for (unsigned y = 0; y < 8; ++y) for (unsigned bit = 0; bit < 8; ++bit) {
                    unsigned index = 0;
                    for (unsigned plane = 0; plane < 4; ++plane)
                        index |= ((byte_at(display + crew + x + y * 40U + plane * 0x1f40U)
                            >> (7U-bit)) & 1U) << plane;
                    const auto pixel = (64U+y)*320U + (16U+x*8U+bit);
                    if (!localized->valid_pixels[pixel] || localized->color_indices[pixel] != index)
                        throw std::runtime_error("Deuteros shuttle crew is not published");
                }
            const unsigned lang = word_at(0x1c5da);
            if (final_stop == 0x3083a || final_stop == 0x30870) {
                if (word_at(0x1f96c) != 1 || word_at(0x1f96e) != 0xf904)
                    throw std::runtime_error("Deuteros shuttle ETA color is not owned");
                for (unsigned x=0;x<4;++x) for (unsigned y=0;y<8;++y) for (unsigned bit=0;bit<8;++bit) {
                    unsigned index=0;
                    for (unsigned plane=0;plane<4;++plane)
                        index |= ((byte_at(display+22U*160U+16U+x+y*40U+plane*0x1f40U) >> (7U-bit)) & 1U) << plane;
                    const auto pixel=(22U*4U+y)*320U+128U+x*8U+bit;
                    if (!localized->valid_pixels[pixel] || localized->color_indices[pixel] != index)
                        throw std::runtime_error("Deuteros shuttle ETA is not published");
                }
            }
            if (final_stop == 0x30870) {
                if ((word_at(0x1f98c) >> 8U) != 0 || (word_at(0x1fe54) >> 8U) != 0)
                    throw std::runtime_error("Deuteros shuttle duration flags differ");
                for (unsigned x=0;x<11;++x) for (unsigned y=0;y<8;++y) for (unsigned bit=0;bit<8;++bit) {
                    unsigned index=0;
                    for (unsigned plane=0;plane<4;++plane)
                        index |= ((byte_at(display+24U*160U+16U+x+y*40U+plane*0x1f40U) >> (7U-bit)) & 1U) << plane;
                    const auto pixel=(24U*4U+y)*320U+128U+x*8U+bit;
                    if (!localized->valid_pixels[pixel] || localized->color_indices[pixel] != index)
                        throw std::runtime_error("Deuteros shuttle duration is not published");
                }
            }
            for (auto [row, width] : {std::pair{19U, lang == 0xd0c ? 12U : lang == 0xd22 ? 11U : 10U},
                                     {21U, lang == 0xd0c ? 12U : lang == 0xd22 ? 14U : 13U}})
                for (unsigned x=0;x<width;++x) for (unsigned y=0;y<8;++y) for (unsigned bit=0;bit<8;++bit) {
                    unsigned index=0;
                    for (unsigned plane=0;plane<4;++plane)
                        index |= ((byte_at(display+row*160U+2U+x+y*40U+plane*0x1f40U) >> (7U-bit)) & 1U) << plane;
                    const auto pixel=(row*4U+y)*320U+16U+x*8U+bit;
                    if (!localized->valid_pixels[pixel] || localized->color_indices[pixel] != index)
                        throw std::runtime_error("Deuteros shuttle engine status is not published");
                }
        }
        if (selected->native_earth_city_click->dispatch.stop_before_address == 0x2d4aa) {
            const auto snapshot = host.native_runtime_memory_checkpoint();
            if (!snapshot) throw std::runtime_error("Shuttle view source unavailable");
            const auto byte_at = [&](const auto& state, unsigned at) {
                const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, at};
                const auto& cells = state.initialized_bytes;
                const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                    [](const auto& cell, const auto& key) { return cell.location < key; });
                if (found == cells.end() || found->location != location)
                    throw std::runtime_error("Shuttle view byte unowned");
                return unsigned(found->value);
            };
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            const auto after = heap_deuteros_amiga_checkpoint(host);
            const auto memory = host.native_runtime_memory_checkpoint();
            const auto surface = host.deuteros_amiga_title_planar_surface();
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied || !after
                || !after->native_earth_city_click || after->native_earth_city_click->dispatch.stop_before_address != 0x223de
                || !memory || !surface)
                throw std::runtime_error("Shuttle view blit did not publish: " + tick.error);
            for (unsigned p=0;p<4;++p) for (unsigned y=0;y<120;++y) for (unsigned x=0;x<30;++x) {
                // The descriptor conversion and cursor replace parts of the blit.
                const auto offset=(y+23U)*40U+x+8U;
                bool overwritten=false;
                for(unsigned r=0;r<30;++r)
                    overwritten |= offset>=0x1817U+r*40U && offset<0x1817U+r*40U+8U;
                for(unsigned r=0;r<4;++r)
                    overwritten |= offset>=16U*40U+20U+r*40U && offset<16U*40U+23U+r*40U;
                if(overwritten) continue;
                const auto expected = byte_at(*snapshot, 0x256c0U + p*7680U + y*64U + x);
                if (byte_at(*memory, display + p*8000U + (y+23U)*40U + x+8U) != expected)
                    throw std::runtime_error("Shuttle view blit differs from owned source");
            }
            for (unsigned y=0;y<120;++y) for (unsigned x=0;x<30;++x) for (unsigned bit=0;bit<8;++bit) {
                unsigned index=0;
                for (unsigned p=0;p<4;++p)
                    index |= ((byte_at(*memory, display+p*8000U+(y+23U)*40U+x+8U) >> (7U-bit)) & 1U) << p;
                const auto pixel=(y+23U)*320U+(x+8U)*8U+bit;
                if (!surface->valid_pixels[pixel] || surface->color_indices[pixel] != index)
                    throw std::runtime_error("Shuttle view blit is not visible pixel="+std::to_string(pixel)
                        +" valid="+std::to_string(surface->valid_pixels[pixel])+" actual="
                        +std::to_string(surface->color_indices[pixel])+" expected="+std::to_string(index));
            }
            const auto mode_tick=host.tick_deuteros_amiga_vblank(generation);
            const auto mode_state=heap_deuteros_amiga_checkpoint(host);
            const auto mode_memory=host.native_runtime_memory_checkpoint();
            if (mode_tick.status!=DeuterosAmigaVblankTickStatus::tick_applied || !mode_state
                || !mode_state->native_earth_city_click || !mode_memory)
                throw std::runtime_error("Shuttle mode return failed: "+mode_tick.error);
            const auto stop=mode_state->native_earth_city_click->dispatch.stop_before_address;
            if ((stop!=0x1f3ea && stop!=0x20238 && stop!=0x4057a && stop!=0x40574
                    && stop!=0x405d0 && stop!=0x40638 && stop!=0x405b6
                    && stop!=0x22bbc && stop!=0x23e60)
                || byte_at(*mode_memory,0x1be88)!=0x80
                || byte_at(*mode_memory,0x1be8b)!=byte_at(*mode_memory,0x19d48)
                || byte_at(*mode_memory,0x1be8f)!=0x13)
                throw std::runtime_error("Shuttle mode cache or return differs");
            const auto long_at=[&](unsigned at) {
                unsigned value=0;
                for(unsigned i=0;i<4;++i) value=(value<<8U)|byte_at(*mode_memory,at+i);
                return value;
            };
            const auto end=long_at(0x1f974);
            unsigned old_value=0, old_detail=0;
            for(unsigned i=0;i<4;++i) {
                old_value=(old_value<<8U)|byte_at(*memory,0x1be88+i);
                old_detail=(old_detail<<8U)|byte_at(*memory,0x1be8c+i);
            }
            const bool changed=old_value!=(0x80000000U|byte_at(*mode_memory,0x19d48)) || old_detail!=0x13;
            if (changed && (end<display+9U || end>display+0x1f40U))
                throw std::runtime_error("Shuttle mode label did not return");
            constexpr std::string_view label=" Shuttle ";
            for(unsigned x=0;changed && x<label.size();++x) for(unsigned y=0;y<8;++y) {
                const auto glyph=byte_at(*mode_memory,0x1f46eU+(unsigned(label[x])-0x20U)*8U+y);
                for(unsigned p=0;p<4;++p) {
                    const auto bg=byte_at(*mode_memory,0x1f8edU+p*2U);
                    const auto fg=byte_at(*mode_memory,0x1f965U+p*2U);
                    const auto expected=(bg&~glyph)|(fg&glyph);
                    if (byte_at(*mode_memory,end-9U+x+y*40U+p*0x1f40U)!=expected)
                        throw std::runtime_error("Shuttle mode label pixels differ");
                }
            }
            if (stop!=0x1f3ea)
                throw std::runtime_error("Shuttle display did not reach the input wait");
            {
                send(Kind::mouse_button_up, 80, 16);
                const auto released=heap_deuteros_amiga_checkpoint(host);
                if (!released || (!released->native_earth_city_released_selector
                    && (!released->native_earth_city_click
                        || released->native_earth_city_click->dispatch.stop_before_address==0x1f3ea
                        || released->native_earth_city_click->dispatch.stop_before_address==0x40574)))
                    throw std::runtime_error("Shuttle host release did not resume the title loop");
                if (!released->native_earth_city_released_selector)
                    throw std::runtime_error("Shuttle release did not restore title selection");
                {
                    if (std::getenv("EON_TEST_EARTH_SHUTTLE_REENTRY_CLICK")) {
                        send(Kind::mouse_motion, 32, 24);
                        send(Kind::mouse_button_down, 32, 24);
                        const auto time=heap_deuteros_amiga_checkpoint(host);
                        if (!time || !time->native_callback_action_wait
                            || time->native_callback_action_wait->phase!=DeuterosAmigaActionButtonPhase::waiting_release)
                            throw std::runtime_error("Shuttle return did not start Time after title motion");
                        send(Kind::mouse_button_up, 32, 24);
                        send(Kind::mouse_button_down, 32, 24);
                        send(Kind::mouse_button_up, 32, 24);
                        const auto returned=heap_deuteros_amiga_checkpoint(host);
                        if (!returned || !returned->native_callback_action_resume
                            || !returned->native_callback_action_input_return
                            || !returned->native_callback_action_input_return->selector_resumed)
                            throw std::runtime_error("Shuttle to Time did not resume the title selector");
                        check_deuteros_shuttle_after_time(host, generation);
                        return;
                    }
                    send(Kind::mouse_motion, 32, 24);
                    const auto moved=heap_deuteros_amiga_checkpoint(host);
                    if (!moved || !moved->native_earth_city_released_selector
                        || moved->native_earth_city_released_selector->selection.mouse_x!=32
                        || moved->native_earth_city_released_selector->selection.mouse_y!=24)
                        throw std::runtime_error("Shuttle return did not accept the next title motion");
                    send(Kind::mouse_button_down, 32, 24);
                    const auto clicked=heap_deuteros_amiga_checkpoint(host);
                    if (!clicked || !clicked->native_research_entry)
                        throw std::runtime_error("Shuttle return did not enter Research after title motion");
                    send(Kind::mouse_button_up, 32, 24);
                }
            }
        }
        return;
    }
    if (std::getenv("EON_TEST_EARTH_SHUTTLE_ACTION")) {
        send(Kind::mouse_button_down, 80, 16);
        const auto shuttle = heap_deuteros_amiga_checkpoint(host);
        if (!shuttle || !shuttle->native_earth_city_click
            || shuttle->native_earth_city_click->dispatch.action_target != 0x332f4
            || shuttle->native_earth_city_click->dispatch.stop_before_address != 0x33386)
            throw std::runtime_error("Deuteros Earth shuttle action prefix unavailable");
        if (std::getenv("EON_TEST_EARTH_SHUTTLE_DISPLAY")) {
            const auto initial = host.native_runtime_memory_checkpoint();
            if (!initial || !shuttle->native_graphics_compatibility)
                throw std::runtime_error("Earth display lacks owned graphics or memory");
            const auto get_byte = [](const auto& snapshot, std::uint32_t at) {
                const NativeRuntimeLocation loc{NativeRuntimeAddressSpace::linear, std::nullopt, at};
                const auto& cells = snapshot.initialized_bytes;
                const auto it = std::lower_bound(cells.begin(), cells.end(), loc,
                    [](const auto& cell, const auto& key) { return cell.location < key; });
                if (it == cells.end() || it->location != loc) throw std::runtime_error("unowned byte");
                return std::uint32_t{it->value};
            };
            const auto clock = [&](const auto& snapshot) {
                std::uint32_t v = 0;
                for (unsigned i = 0; i < 4; ++i) v = (v << 8U) | get_byte(snapshot, 0x20284U + i);
                return v;
            };
            const auto before_clock = clock(*initial);
            const auto& graphics = *shuttle->native_graphics_compatibility;
            std::vector<std::uint8_t> before;
            for (unsigned i = 0; i < 0x7d00; ++i)
                before.push_back(static_cast<std::uint8_t>(get_byte(*initial, graphics.display_base + i)));
            for (unsigned i = 0; i < 10; ++i) {
                const auto tick = host.tick_deuteros_amiga_vblank(generation);
                if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Earth display VBL failed: " + tick.error);
            }
            const auto waiting = heap_deuteros_amiga_checkpoint(host);
            if (!waiting || !waiting->native_earth_city_click
                || waiting->native_earth_city_click->dispatch.stop_before_address != 0x33386)
                throw std::runtime_error("Earth display before final pulse: stop="
                    + std::to_string(waiting && waiting->native_earth_city_click
                        ? waiting->native_earth_city_click->dispatch.stop_before_address : 0)
                    + " elapsed=" + std::to_string(static_cast<std::uint16_t>(
                        clock(*host.native_runtime_memory_checkpoint()) - before_clock)));
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            const auto rendered = heap_deuteros_amiga_checkpoint(host);
            const auto snapshot = host.native_runtime_memory_checkpoint();
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied || !rendered
                || !rendered->native_earth_city_click
                || rendered->native_earth_city_click->dispatch.stop_before_address != 0x2f872
                || !snapshot || static_cast<std::uint16_t>(clock(*snapshot) - before_clock) <= 0x28)
                throw std::runtime_error("Earth display did not reach its live boundary: " + tick.error);
            bool changed = false;
            for (unsigned i = 0; i < 0x7d00; ++i)
                changed |= get_byte(*snapshot, graphics.display_base + i) != before[i];
            if (!changed) throw std::runtime_error("Earth display produced no visible change");
            const auto returned_tick = host.tick_deuteros_amiga_vblank(generation);
            const auto returned = heap_deuteros_amiga_checkpoint(host);
            if (returned_tick.status != DeuterosAmigaVblankTickStatus::tick_applied || !returned
                || !returned->native_earth_city_click
                || returned->native_earth_city_click->dispatch.stop_before_address != 0x324f6)
                throw std::runtime_error("Earth shuttle return: " + returned_tick.error);
            const auto viewport_tick = host.tick_deuteros_amiga_vblank(generation);
            const auto viewport = heap_deuteros_amiga_checkpoint(host);
            if (viewport_tick.status != DeuterosAmigaVblankTickStatus::tick_applied || !viewport
                || !viewport->native_earth_city_input_gate
                || viewport->native_earth_city_input_gate->boundary
                    != DeuterosAmigaEarthCityInputBoundary::waiting_for_release)
                throw std::runtime_error("Earth shuttle viewport: " + viewport_tick.error);
            const auto viewport_surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
            if (!viewport_surface) throw std::runtime_error("Earth shuttle viewport surface unavailable");
            for (unsigned slot = 0; slot < 4; ++slot) {
                const bool occupied = word_at(0x19e0aU + slot * 2U) != 0;
                const unsigned y = 68U + slot * 28U - (occupied ? 8U : 0U);
                const auto label = occupied ? "Hantverkare" : "Ledig";
                if (!std::ranges::any_of(viewport_surface->text_overlays, [&](const auto& cell) {
                        return cell.utf8 == label && cell.x == 80 && cell.y == y;
                    }))
                    throw std::runtime_error("Earth shuttle viewport bay localization differs");
            }
            send(Kind::mouse_button_up, 80, 16);
            send(Kind::mouse_motion, 32, 24);
            const auto time = heap_deuteros_amiga_checkpoint(host);
            if (!time || !time->native_earth_city_hover
                || time->native_earth_city_hover->selection.selector_index != 1)
                throw std::runtime_error("Earth shuttle viewport did not accept host motion");
            send(Kind::mouse_button_down, 32, 24);
            const auto time_click = heap_deuteros_amiga_checkpoint(host);
            if (!time_click || !time_click->native_callback_action_wait
                || time_click->native_callback_action_wait->phase != DeuterosAmigaActionButtonPhase::waiting_release)
                throw std::runtime_error("Earth shuttle viewport did not start Time");
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
            const auto time_return = heap_deuteros_amiga_checkpoint(host);
            if (!time_return || !time_return->native_callback_action_resume
                || !time_return->native_callback_action_input_return
                || !time_return->native_callback_action_input_return->selector_resumed)
                throw std::runtime_error("Earth shuttle viewport Time did not resume the selector");
            for (unsigned pulse = 0; pulse < 64; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(generation);
                if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Earth shuttle viewport Time VBL: " + tick.error);
            }
            send(Kind::mouse_motion, 80, 16);
            const auto shuttle_hover = heap_deuteros_amiga_checkpoint(host);
            if (!shuttle_hover || !shuttle_hover->native_mode_six_panel)
                throw std::runtime_error("Earth shuttle viewport Time lost its panel");
            const auto stock_before = word_at(0x19da8) >> 8U;
            send(Kind::mouse_button_down, 80, 16);
            const auto shuttle_again = heap_deuteros_amiga_checkpoint(host);
            if (!shuttle_again || !shuttle_again->native_earth_city_callback_return
                || !shuttle_again->native_earth_city_input_gate || !stock_before
                || (word_at(0x19da8) >> 8U) != stock_before - 1U)
                throw std::runtime_error("Earth shuttle viewport Time did not consume the next chassis");
            send(Kind::mouse_button_up, 80, 16);
            send(Kind::mouse_motion, 160, 24);
            const auto flight_hover = heap_deuteros_amiga_checkpoint(host);
            if (!flight_hover || !flight_hover->native_earth_city_hover
                || flight_hover->native_earth_city_hover->selection.dispatch_target != 0x332f4)
                throw std::runtime_error("Second Earth shuttle flight hover unavailable");
            send(Kind::mouse_button_down, 160, 24);
            const auto flight = heap_deuteros_amiga_checkpoint(host);
            if (!flight || !flight->native_earth_city_click
                || flight->native_earth_city_click->dispatch.stop_before_address != 0x33386)
                throw std::runtime_error("Second Earth shuttle flight did not start");
            std::string flight_errors;
            for (unsigned pulse = 0; pulse < 11; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(generation);
                flight_errors += tick.error;
                if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Second Earth shuttle flight VBL: " + tick.error);
            }
            const auto zoom = heap_deuteros_amiga_checkpoint(host);
            if (!zoom || !zoom->native_earth_city_click
                || zoom->native_earth_city_click->dispatch.stop_before_address != 0x2f872)
                throw std::runtime_error("Second Earth shuttle flight did not reach zoom: " + flight_errors
                    + " stop=" + std::to_string(zoom && zoom->native_earth_city_click
                        ? zoom->native_earth_city_click->dispatch.stop_before_address : 0));
            std::string return_errors;
            for (unsigned pulse = 0; pulse < 2; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(generation);
                return_errors += tick.error;
                if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Second Earth shuttle return VBL: " + tick.error);
            }
            const auto back = heap_deuteros_amiga_checkpoint(host);
            if (!back || !back->native_mode_six_panel || !back->native_mode_six_panel->shuttle_viewport
                || !back->native_earth_city_input_gate || (word_at(0x19da8) >> 8U) != stock_before)
                throw std::runtime_error("Second Earth shuttle return did not restore the viewport or chassis: "
                    + return_errors + " stop=" + std::to_string(back && back->native_earth_city_click
                        ? back->native_earth_city_click->dispatch.stop_before_address : 0)
                    + " stock=" + std::to_string(word_at(0x19da8) >> 8U) + "/" + std::to_string(stock_before));
            send(Kind::mouse_button_up, 160, 24);
            send(Kind::mouse_motion, 32, 24);
            const auto time_again = heap_deuteros_amiga_checkpoint(host);
            if (!time_again || !time_again->native_earth_city_hover
                || time_again->native_earth_city_hover->selection.selector_index != 1)
                throw std::runtime_error("Second Earth shuttle return did not accept Time hover");
        }
        return;
    }
    send(Kind::mouse_motion, 32, 24);
    const auto hovered_time = heap_deuteros_amiga_checkpoint(host);
    if (!hovered_time || !hovered_time->native_earth_city_hover
        || hovered_time->native_earth_city_hover->selection.selector_index != 1)
        throw std::runtime_error("Deuteros New Shuttle Earth City Time hover unavailable");
    send(Kind::mouse_button_down, 32, 24);
    const auto earth_time = heap_deuteros_amiga_checkpoint(host);
    if (!earth_time || !earth_time->native_callback_action_wait
        || earth_time->native_callback_action_wait->generation != generation
        || earth_time->native_callback_action_wait->phase != DeuterosAmigaActionButtonPhase::waiting_release)
        throw std::runtime_error("Deuteros New Shuttle Earth City Time did not start");
    send(Kind::mouse_button_up, 32, 24);
    for (unsigned pulse = 0; pulse < 64; ++pulse) {
        const auto tick = host.tick_deuteros_amiga_vblank(generation);
        if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
            throw std::runtime_error("Deuteros New Shuttle Earth City Time VBL: " + tick.error);
    }
}

} // namespace eon::test
